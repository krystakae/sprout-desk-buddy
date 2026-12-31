#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <Update.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <time.h>
#include <sys/time.h>
#include "config.h"

class SproutNet {
public:
    using CommandHandler = std::function<String(const String& jsonBody, const String& authToken, int& httpStatus)>;
    using StatusProvider = std::function<String()>;
    using PublicInfoProvider = std::function<String()>;
    using TokenVerifier = std::function<bool(const String& authToken)>;
    using PairHandler = std::function<String(const String& action, const String& jsonBody, int& httpStatus)>;
    using VisitHandler = std::function<String(const String& action, const String& jsonBody, const String& remoteIp, int& httpStatus)>;
    using BusyCheck = std::function<bool()>;

    void begin(
        SproutConfig* cfg,
        SproutRuntime* rt,
        CommandHandler cmdHandler,
        StatusProvider statusProvider,
        PublicInfoProvider publicInfoProvider,
        TokenVerifier tokenVerifier,
        PairHandler pairHandler,
        VisitHandler visitHandler,
        BusyCheck busyCheck
    ) {
        _cfg = cfg;
        _rt = rt;
        _cmdHandler = cmdHandler;
        _statusProvider = statusProvider;
        _publicInfoProvider = publicInfoProvider;
        _tokenVerifier = tokenVerifier;
        _pairHandler = pairHandler;
        _visitHandler = visitHandler;
        _busyCheck = busyCheck;

        const char* host = (_rt && _rt->hostname[0] != '\0') ? _rt->hostname : DEVICE_HOSTNAME;
        WiFi.persistent(false);
        WiFi.mode(WIFI_STA);
        WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
        WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
        WiFi.setHostname(host);
        WiFi.setAutoReconnect(true);
        applyRadioTuning();

        if (!_wifiEventRegistered) {
            _wifiEventRegistered = true;
            WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t) {
                if (event == ARDUINO_EVENT_WIFI_STA_CONNECTED || event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
                    _radioRetunePending = true;
                }
            });
        }

        if (!_bgMutex) {
            _bgMutex = xSemaphoreCreateMutex();
        }
        if (!_bgTaskHandle && _bgMutex) {
            xTaskCreatePinnedToCore(bgTaskEntry, "sprout_net_bg", 8192, this, 1, &_bgTaskHandle, 0);
        }

        if (strlen(_cfg->wifiSsid) > 0) {
            connectWifi(_cfg->wifiSsid, _cfg->wifiPass, false);
        }
    }

    void applyRadioTuning() {
        WifiTxPower preset = _cfg ? _cfg->wifiTxPower : WifiTxPower::Max;
        wifi_power_t pwr = WIFI_POWER_19_5dBm;
        if (preset == WifiTxPower::LowNoise) {
            pwr = WIFI_POWER_15dBm;
        } else if (preset == WifiTxPower::Balanced) {
            pwr = WIFI_POWER_17dBm;
        }
        WiFi.setSleep(false);
        esp_wifi_set_ps(WIFI_PS_NONE);
#if defined(WIFI_BW20)
        esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW20);
#elif defined(WIFI_BW_HT20)
        esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20);
#endif
        WiFi.setTxPower(pwr);
    }

    void setBgPaused(bool paused) {
        _pauseBg = paused;
    }

    // Attempt Wi-Fi connection; when blocking=true (e.g. from wifi_setup), waits up to 12s for an IP
    bool connectWifi(const char* ssid, const char* pass, bool blocking) {
        if (!ssid || strlen(ssid) == 0) return false;
        const char* host = (_rt && _rt->hostname[0] != '\0') ? _rt->hostname : DEVICE_HOSTNAME;
        WiFi.persistent(false);
        WiFi.disconnect(true, true);
        delay(80);
        WiFi.mode(WIFI_STA);
        WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
        WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
        WiFi.setHostname(host);
        WiFi.setAutoReconnect(true);
        applyRadioTuning();
        WiFi.begin(ssid, pass ? pass : "");

        if (!blocking) return false;

        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 12000) {
            delay(150);
        }
        if (WiFi.status() == WL_CONNECTED) {
            onWifiConnected();
            return true;
        }
        _rt->wifiConnected = false;
        _rt->ipStr[0] = '\0';
        return false;
    }

    void update() {
        unsigned long now = millis();
        wl_status_t st = WiFi.status();
        if (st == WL_CONNECTED) {
            if (!_rt->wifiConnected) {
                onWifiConnected();
            } else if (_radioRetunePending) {
                _radioRetunePending = false;
                applyRadioTuning();
            }
            if (_serverStarted) {
                _server.handleClient();
            }
            drainBgResults();
            // Periodic Open-Meteo fallback refresh every 20 minutes (delayed 15s after boot so PC push goes first)
            if (_cfg->hasLocation && now > 15000UL && (_rt->lastWeatherFetchMs == 0 || now - _rt->lastWeatherFetchMs > 1200000UL)) {
                requestWeatherFetch();
            }
        } else {
            if (_rt->wifiConnected) {
                _rt->wifiConnected = false;
                _rt->ipStr[0] = '\0';
            }
            if (_disconnectSinceMs == 0) {
                _disconnectSinceMs = now;
            }
            // Self-healing reconnect watchdog: fast retry every 12s, full clean STA reset every 3rd attempt
            bool retryableState = (st == WL_DISCONNECTED || st == WL_NO_SSID_AVAIL ||
                                   st == WL_CONNECT_FAILED || st == WL_CONNECTION_LOST ||
                                   (st == WL_IDLE_STATUS && (now - _disconnectSinceMs > 15000UL)));
            if (strlen(_cfg->wifiSsid) > 0 && retryableState && (now - _lastRetryMs > 12000UL)) {
                _lastRetryMs = now;
                _reconnectAttempts++;
                if (_reconnectAttempts % 3 != 0) {
                    WiFi.reconnect();
                } else {
                    const char* host = (_rt && _rt->hostname[0] != '\0') ? _rt->hostname : DEVICE_HOSTNAME;
                    WiFi.disconnect(false, false);
                    delay(60);
                    WiFi.mode(WIFI_STA);
                    WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
                    WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
                    WiFi.setHostname(host);
                    WiFi.setAutoReconnect(true);
                    applyRadioTuning();
                    WiFi.begin(_cfg->wifiSsid, _cfg->wifiPass);
                }
            }
        }

        updateLocalClock();
    }

    inline void pumpClient() {
        if (_serverStarted && _rt && _rt->wifiConnected) {
            _server.handleClient();
        }
    }

    void updateMdnsTxt() {
        if (!_mdnsStarted || !_cfg || !_rt) return;
        MDNS.addServiceTxt("sprout", "tcp", "id", (const char*)_rt->deviceId);
        MDNS.addServiceTxt("sprout", "tcp", "name", (const char*)_cfg->name);
        MDNS.addServiceTxt("sprout", "tcp", "fw", FW_VERSION);
        MDNS.addServiceTxt("sprout", "tcp", "theme", themeToName(_cfg->theme));
        MDNS.addServiceTxt("sprout", "tcp", "char", characterToName(_cfg->character));
        MDNS.addServiceTxt("sprout", "tcp", "acc", accessoryToName(_cfg->accessory));
        MDNS.addServiceTxt("sprout", "tcp", "paired", _cfg->pairToken[0] != '\0' ? "1" : "0");
        MDNS.addServiceTxt("sprout", "tcp", "visits", _cfg->visitsEnabled ? "1" : "0");
        bool busy = _busyCheck ? _busyCheck() : false;
        MDNS.addServiceTxt("sprout", "tcp", "busy", busy ? "1" : "0");
    }

    void requestPeerDiscovery() {
        if (!_mdnsStarted || !_rt || !_rt->wifiConnected || !_bgMutex) return;
        if (xSemaphoreTake(_bgMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
            strncpy(_bgSelfId, _rt->deviceId, sizeof(_bgSelfId) - 1);
            _bgSelfId[sizeof(_bgSelfId) - 1] = '\0';
            _peerReqPending = true;
            xSemaphoreGive(_bgMutex);
        }
    }

    void requestWeatherFetch() {
        if (!_cfg || !_cfg->hasLocation || !_rt || !_rt->wifiConnected || !_bgMutex) return;
        _rt->lastWeatherFetchMs = millis();
        if (xSemaphoreTake(_bgMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
            _bgReqLat = _cfg->lat;
            _bgReqLon = _cfg->lon;
            _weatherReqPending = true;
            xSemaphoreGive(_bgMutex);
        }
    }

    int discoverPeers() {
        if (!_mdnsStarted || !_rt || !_rt->wifiConnected) return 0;
        uint8_t count = runPeerDiscoveryInto(_rt->deviceId, _rt->peers, SproutRuntime::MAX_PEERS);
        _rt->peerCount = count;
        return count;
    }

    bool refreshPeerInfo(PeerInfo& p) {
        if (WiFi.status() != WL_CONNECTED || p.ip[0] == '\0') return false;
        char url[64];
        snprintf(url, sizeof(url), "http://%s/api/info", p.ip);
        HTTPClient http;
        http.setConnectTimeout(450);
        http.setTimeout(600);
        if (!http.begin(url)) return false;
        http.addHeader("Connection", "close");
        int code = http.GET();
        if (code != HTTP_CODE_OK) {
            http.end();
            return false;
        }
        String payload = http.getString();
        http.end();
        JsonDocument doc;
        if (deserializeJson(doc, payload) != DeserializationError::Ok) return false;
        const char* nm = doc["name"] | "";
        if (nm[0] != '\0') {
            strncpy(p.name, nm, sizeof(p.name) - 1);
            p.name[sizeof(p.name) - 1] = '\0';
        }
        const char* fw = doc["fw"] | "";
        if (fw[0] != '\0') {
            strncpy(p.fw, fw, sizeof(p.fw) - 1);
            p.fw[sizeof(p.fw) - 1] = '\0';
        }
        const char* th = doc["theme"] | "";
        if (th[0] != '\0') p.theme = themeFromName(th);
        const char* ch = doc["character"] | "";
        if (ch[0] != '\0') p.character = characterFromName(ch);
        const char* ac = doc["accessory"] | "";
        if (ac[0] != '\0') p.acc = accessoryFromName(ac);
        if (doc["visits_enabled"].is<bool>()) p.visitsEnabled = doc["visits_enabled"].as<bool>();
        if (doc["busy"].is<bool>()) p.busy = doc["busy"].as<bool>();
        const char* br = doc["busy_reason"] | "";
        if (p.busy && br[0] != '\0') {
            strncpy(p.busyReason, br, sizeof(p.busyReason) - 1);
            p.busyReason[sizeof(p.busyReason) - 1] = '\0';
        } else {
            p.busyReason[0] = '\0';
        }
        if (doc["paired"].is<bool>()) p.paired = doc["paired"].as<bool>();
        p.lastSeenMs = millis();
        return true;
    }

    bool postPeerJson(const char* peerIp, const char* path, const String& jsonBody, String* replyOut = nullptr) {
        if (WiFi.status() != WL_CONNECTED || !peerIp || peerIp[0] == '\0' || !path) return false;
        char url[96];
        snprintf(url, sizeof(url), "http://%s%s", peerIp, path);

        HTTPClient http;
        http.setConnectTimeout(1200);
        http.setTimeout(1800);
        if (!http.begin(url)) return false;
        http.addHeader("Content-Type", "application/json");
        http.addHeader("Connection", "close");
        int code = http.POST(jsonBody);
        if (replyOut && code > 0) {
            *replyOut = http.getString();
        }
        http.end();
        return (code == HTTP_CODE_OK);
    }

    void syncTimeFromEpoch(int64_t epochSec, int32_t tzOffsetSec) {
        _cfg->tzOffsetSec = tzOffsetSec;
        struct timeval tv;
        tv.tv_sec = (time_t)epochSec;
        tv.tv_usec = 0;
        settimeofday(&tv, nullptr);
        _rt->timeValid = true;
        updateLocalClock();
    }

    bool fetchOpenMeteo() {
        if (WiFi.status() != WL_CONNECTED || !_cfg->hasLocation) return false;
        _rt->lastWeatherFetchMs = millis();

        float tempC = _rt->tempC;
        int16_t code = -1;
        float windKmh = _rt->windKmh;
        bool hasTz = false;
        int32_t tzOff = _cfg->tzOffsetSec;
        if (!runWeatherFetchInto(_cfg->lat, _cfg->lon, tempC, code, windKmh, hasTz, tzOff)) {
            return false;
        }
        _rt->tempC = tempC;
        _rt->weatherCode = code;
        _rt->windKmh = windKmh;
        _rt->weatherKind = weatherKindFromWmo(_rt->weatherCode);
        _rt->weatherValid = true;
        if (hasTz && tzOff != _cfg->tzOffsetSec) {
            _cfg->tzOffsetSec = tzOff;
            configTime(_cfg->tzOffsetSec, 0, "pool.ntp.org", "time.nist.gov");
        }
        return true;
    }

private:
    static void bgTaskEntry(void* arg) {
        static_cast<SproutNet*>(arg)->bgTaskLoop();
    }

    uint8_t runPeerDiscoveryInto(const char* selfId, PeerInfo* outPeers, uint8_t maxPeers) {
        if (!_mdnsStarted || _otaStarted || _pauseBg || WiFi.status() != WL_CONNECTED) return 0;
        int found = MDNS.queryService("sprout", "tcp");
        if (found <= 0) return 0;

        unsigned long now = millis();
        uint8_t count = 0;
        for (int i = 0; i < found && count < maxPeers; i++) {
            String id = MDNS.txt(i, "id");
            if (id.length() == 0) continue;
            if (selfId && selfId[0] != '\0' && strcasecmp(id.c_str(), selfId) == 0) continue;
            IPAddress ip = MDNS.address(i);
            if ((uint32_t)ip == 0) continue;

            // Deduplicate by device id
            bool dup = false;
            for (uint8_t k = 0; k < count; k++) {
                if (strcasecmp(outPeers[k].id, id.c_str()) == 0) {
                    dup = true;
                    break;
                }
            }
            if (dup) continue;

            PeerInfo& p = outPeers[count++];
            strncpy(p.id, id.c_str(), sizeof(p.id) - 1);
            p.id[sizeof(p.id) - 1] = '\0';

            String nm = MDNS.txt(i, "name");
            strncpy(p.name, nm.length() > 0 ? nm.c_str() : "Sprout", sizeof(p.name) - 1);
            p.name[sizeof(p.name) - 1] = '\0';

            String ipStr = ip.toString();
            strncpy(p.ip, ipStr.c_str(), sizeof(p.ip) - 1);
            p.ip[sizeof(p.ip) - 1] = '\0';

            String fw = MDNS.txt(i, "fw");
            strncpy(p.fw, fw.c_str(), sizeof(p.fw) - 1);
            p.fw[sizeof(p.fw) - 1] = '\0';

            p.theme = themeFromName(MDNS.txt(i, "theme").c_str());
            p.character = characterFromName(MDNS.txt(i, "char").c_str());
            p.acc = accessoryFromName(MDNS.txt(i, "acc").c_str());
            p.visitsEnabled = (MDNS.txt(i, "visits") != "0");
            p.busy = (MDNS.txt(i, "busy") == "1");
            p.busyReason[0] = '\0';
            p.paired = (MDNS.txt(i, "paired") == "1");
            p.lastSeenMs = now;
        }
        // Refresh live /api/info for each discovered peer so custom nicknames never go stale in mDNS cache
        for (uint8_t i = 0; i < count; i++) {
            if (_otaStarted || _pauseBg || WiFi.status() != WL_CONNECTED) break;
            refreshPeerInfo(outPeers[i]);
        }
        return count;
    }

    bool runWeatherFetchInto(
        float lat,
        float lon,
        float& tempCOut,
        int16_t& codeOut,
        float& windKmhOut,
        bool& hasTzOut,
        int32_t& tzOut
    ) {
        if (_otaStarted || _pauseBg || WiFi.status() != WL_CONNECTED) return false;
        char url[220];
        snprintf(url, sizeof(url),
                 "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,weather_code,wind_speed_10m&timezone=auto",
                 lat, lon);

        HTTPClient http;
        http.setConnectTimeout(1500);
        http.setTimeout(2500);
        http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        if (!http.begin(url)) {
            return false;
        }

        int code = http.GET();
        if (code == HTTP_CODE_OK) {
            String payload = http.getString();
            http.end();
            JsonDocument doc;
            if (deserializeJson(doc, payload) == DeserializationError::Ok) {
                JsonObject cur = doc["current"];
                if (!cur.isNull()) {
                    tempCOut = cur["temperature_2m"] | tempCOut;
                    codeOut = cur["weather_code"] | -1;
                    windKmhOut = cur["wind_speed_10m"] | windKmhOut;
                    hasTzOut = doc["utc_offset_seconds"].is<int>();
                    if (hasTzOut) {
                        tzOut = doc["utc_offset_seconds"].as<int32_t>();
                    }
                    return true;
                }
            }
            return false;
        }
        http.end();
        return false;
    }

    void bgTaskLoop() {
        for (;;) {
            if (_otaStarted || _pauseBg || !_rt || !_rt->wifiConnected || WiFi.status() != WL_CONNECTED) {
                vTaskDelay(pdMS_TO_TICKS(200));
                continue;
            }

            bool doPeers = false;
            bool doWeather = false;
            char selfId[13] = "";
            float lat = 0.0f;
            float lon = 0.0f;

            if (xSemaphoreTake(_bgMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
                if (_peerReqPending && _mdnsStarted) {
                    _peerReqPending = false;
                    doPeers = true;
                    strncpy(selfId, _bgSelfId, sizeof(selfId) - 1);
                    selfId[sizeof(selfId) - 1] = '\0';
                } else if (_weatherReqPending) {
                    _weatherReqPending = false;
                    doWeather = true;
                    lat = _bgReqLat;
                    lon = _bgReqLon;
                }
                xSemaphoreGive(_bgMutex);
            }

            if (doPeers) {
                PeerInfo localPeers[SproutRuntime::MAX_PEERS];
                uint8_t count = runPeerDiscoveryInto(selfId, localPeers, SproutRuntime::MAX_PEERS);
                if (!_otaStarted && !_pauseBg && WiFi.status() == WL_CONNECTED) {
                    if (xSemaphoreTake(_bgMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
                        for (uint8_t i = 0; i < count; i++) {
                            _bgPeers[i] = localPeers[i];
                        }
                        _bgPeerCount = count;
                        _peerResultReady = true;
                        xSemaphoreGive(_bgMutex);
                    }
                }
                vTaskDelay(pdMS_TO_TICKS(20));
                continue;
            }

            if (doWeather) {
                float tempC = 20.0f;
                int16_t wCode = -1;
                float windKmh = 0.0f;
                bool hasTz = false;
                int32_t tzOff = 0;
                bool ok = runWeatherFetchInto(lat, lon, tempC, wCode, windKmh, hasTz, tzOff);
                if (ok && !_otaStarted && !_pauseBg && WiFi.status() == WL_CONNECTED) {
                    if (xSemaphoreTake(_bgMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
                        _bgTempC = tempC;
                        _bgWeatherCode = wCode;
                        _bgWindKmh = windKmh;
                        _bgHasTz = hasTz;
                        _bgTzOffset = tzOff;
                        _weatherResultReady = true;
                        xSemaphoreGive(_bgMutex);
                    }
                }
                vTaskDelay(pdMS_TO_TICKS(20));
                continue;
            }

            vTaskDelay(pdMS_TO_TICKS(150));
        }
    }

    void drainBgResults() {
        if (!_bgMutex || !_rt || !_cfg) return;
        if (!_peerResultReady && !_weatherResultReady) return;
        if (xSemaphoreTake(_bgMutex, pdMS_TO_TICKS(5)) != pdTRUE) return;

        if (_peerResultReady) {
            for (uint8_t i = 0; i < _bgPeerCount && i < SproutRuntime::MAX_PEERS; i++) {
                _rt->peers[i] = _bgPeers[i];
            }
            _rt->peerCount = _bgPeerCount;
            _peerResultReady = false;
        }
        if (_weatherResultReady) {
            _rt->tempC = _bgTempC;
            _rt->weatherCode = _bgWeatherCode;
            _rt->windKmh = _bgWindKmh;
            _rt->weatherKind = weatherKindFromWmo(_rt->weatherCode);
            _rt->weatherValid = true;
            if (_bgHasTz && _bgTzOffset != _cfg->tzOffsetSec) {
                _cfg->tzOffsetSec = _bgTzOffset;
                configTime(_cfg->tzOffsetSec, 0, "pool.ntp.org", "time.nist.gov");
            }
            _weatherResultReady = false;
        }
        xSemaphoreGive(_bgMutex);
    }

    void onWifiConnected() {
        applyRadioTuning();
        _radioRetunePending = false;
        _reconnectAttempts = 0;
        _disconnectSinceMs = 0;
        _rt->wifiConnected = true;
        String ip = WiFi.localIP().toString();
        strncpy(_rt->ipStr, ip.c_str(), sizeof(_rt->ipStr) - 1);
        _rt->ipStr[sizeof(_rt->ipStr) - 1] = '\0';

        if (_mdnsStarted) {
            MDNS.end();
            _mdnsStarted = false;
        }
        const char* host = (_rt && _rt->hostname[0] != '\0') ? _rt->hostname : DEVICE_HOSTNAME;
        if (MDNS.begin(host)) {
            MDNS.addService("http", "tcp", 80);
            MDNS.addService("sprout", "tcp", 80);
            _mdnsStarted = true;
            updateMdnsTxt();
        }

        // Sync NTP time with stored timezone offset
        configTime(_cfg->tzOffsetSec, 0, "pool.ntp.org", "time.nist.gov");

        if (!_serverStarted) {
            static const char* kAuthHeaders[] = { "X-Sprout-Token" };
            _server.collectHeaders(kAuthHeaders, 1);
            setupRoutes();
            _server.enableDelay(false);
            _server.begin();
            _serverStarted = true;
        }
    }

    String extractAuthToken() {
        String tok = _server.header("X-Sprout-Token");
        tok.trim();
        if (tok.length() == 0 && _server.hasArg("token")) {
            tok = _server.arg("token");
            tok.trim();
        }
        return tok;
    }

    void setupRoutes() {
        _server.on("/", HTTP_GET, [this]() {
            String pairedLabel = (_cfg->pairToken[0] != '\0') ? "Paired" : "Unpaired";
            String html = "<!doctype html><html><head><meta charset='utf-8'><title>Sprout Desk Buddy</title>"
                          "<style>body{font-family:system-ui;background:#1b221e;color:#f6efe2;display:grid;place-items:center;height:100vh;margin:0}"
                          ".card{background:#252f29;padding:24px 32px;border-radius:18px;border:1px solid #3c4d42;text-align:center;max-width:360px}"
                          "h1{margin:0 0 8px;color:#ea7b6e}p{margin:6px 0;color:#c2d1be}</style></head>"
                          "<body><div class='card'><h1>" + String(_cfg->name) + " is Online!</h1>"
                          "<p>NM-TV-1.54 Desk Buddy (v" FW_VERSION ")</p>"
                          "<p>ID: " + String(_rt->deviceId) + " | " + pairedLabel + "</p>"
                          "<p>Host: " + String(_rt->hostname) + ".local</p>"
                          "<p>IP: " + String(_rt->ipStr) + "</p>"
                          "<p>Use the Sprout Windows Companion App to pair and customize me.</p></div></body></html>";
            _server.send(200, "text/html", html);
        });

        _server.on("/api/info", HTTP_OPTIONS, [this]() {
            addCors();
            _server.send(204, "text/plain", "");
        });

        _server.on("/api/info", HTTP_GET, [this]() {
            addCors();
            _server.send(200, "application/json", _publicInfoProvider ? _publicInfoProvider() : "{}");
        });

        _server.on("/api/status", HTTP_OPTIONS, [this]() {
            addCors();
            _server.send(204, "text/plain", "");
        });

        _server.on("/api/status", HTTP_GET, [this]() {
            addCors();
            String tok = extractAuthToken();
            if (!_tokenVerifier || !_tokenVerifier(tok)) {
                const char* code = (_cfg->pairToken[0] == '\0') ? "unpaired" : "unauthorized";
                String body = String("{\"event\":\"error\",\"code\":\"") + code +
                              "\",\"device_id\":\"" + _rt->deviceId +
                              "\",\"paired\":" + (_cfg->pairToken[0] != '\0' ? "true" : "false") + "}";
                _server.send(401, "application/json", body);
                return;
            }
            if (_rt) _rt->lastPcActivityMs = millis();
            _server.send(200, "application/json", _statusProvider());
        });

        _server.on("/api/cmd", HTTP_OPTIONS, [this]() {
            addCors();
            _server.send(204, "text/plain", "");
        });

        _server.on("/api/cmd", HTTP_POST, [this]() {
            addCors();
            String tok = extractAuthToken();
            String body = _server.arg("plain");
            int httpStatus = 200;
            String reply = _cmdHandler(body, tok, httpStatus);
            _server.send(httpStatus, "application/json", reply);
        });

        // 6-digit PIN Pairing routes
        auto bindPairRoute = [this](const char* path, const char* action) {
            _server.on(path, HTTP_OPTIONS, [this]() {
                addCors();
                _server.send(204, "text/plain", "");
            });
            _server.on(path, HTTP_POST, [this, action]() {
                addCors();
                int httpStatus = 200;
                String body = _server.arg("plain");
                String reply = _pairHandler ? _pairHandler(action, body, httpStatus)
                                            : "{\"ok\":false,\"error\":\"unsupported\"}";
                _server.send(httpStatus, "application/json", reply);
            });
        };
        bindPairRoute("/api/pair/start", "start");
        bindPairRoute("/api/pair/confirm", "confirm");
        bindPairRoute("/api/pair/cancel", "cancel");

        // Cube-to-cube Visit & Social routes (visual only, never alters settings/Wi-Fi/OTA)
        auto bindVisitRoute = [this](const char* path, const char* action) {
            _server.on(path, HTTP_OPTIONS, [this]() {
                addCors();
                _server.send(204, "text/plain", "");
            });
            _server.on(path, HTTP_POST, [this, action]() {
                addCors();
                int httpStatus = 200;
                String body = _server.arg("plain");
                String remoteIp = _server.client().remoteIP().toString();
                String reply = _visitHandler ? _visitHandler(action, body, remoteIp, httpStatus)
                                             : "{\"ok\":false,\"error\":\"unsupported\"}";
                _server.send(httpStatus, "application/json", reply);
            });
        };
        bindVisitRoute("/api/visit/arrive", "arrive");
        bindVisitRoute("/api/visit/leave", "leave");
        bindVisitRoute("/api/visit/pat", "pat");
        bindVisitRoute("/api/visit/social", "social");
        bindVisitRoute("/api/visit/rename", "rename");

        // Built-in Wireless OTA Update page & auth-gated endpoint
        _server.on("/ota", HTTP_GET, [this]() {
            String html = "<!doctype html><html><head><meta charset='utf-8'><title>Sprout Wireless Update</title>"
                          "<style>body{font-family:system-ui;background:#1b221e;color:#f6efe2;display:grid;place-items:center;height:100vh;margin:0}"
                          ".card{background:#252f29;padding:24px 28px;border-radius:16px;border:1px solid #3c4d42;max-width:380px}</style></head>"
                          "<body><div class='card'><h2>Sprout Wireless OTA Update</h2><p>Current firmware: v" FW_VERSION "</p>"
                          "<p>Device ID: " + String(_rt->deviceId) + "</p>"
                          "<p>Use your paired Sprout Windows Companion App to update this cube securely over Wi-Fi.</p></div></body></html>";
            _server.send(200, "text/html", html);
        });

        _server.on("/api/ota", HTTP_OPTIONS, [this]() {
            addCors();
            _server.send(204, "text/plain", "");
        });

        _server.on(
            "/api/ota",
            HTTP_POST,
            [this]() {
                addCors();
                if (_otaUnauthorized) {
                    _otaUnauthorized = false;
                    _otaStarted = false;
                    _otaFinished = false;
                    _server.send(401, "application/json",
                                 "{\"ok\":false,\"code\":\"unauthorized\",\"message\":\"Pairing token required for OTA\"}");
                    return;
                }
                bool ok = _otaFinished && !Update.hasError();
                _otaStarted = false;
                _otaFinished = false;
                _server.send(ok ? 200 : 500, "application/json",
                             ok ? "{\"ok\":true,\"message\":\"Updated! Rebooting Sprout...\"}"
                                : "{\"ok\":false,\"message\":\"OTA update failed\"}");
                if (ok) {
                    delay(400);
                    ESP.restart();
                }
            },
            [this]() {
                HTTPUpload& upload = _server.upload();
                if (upload.status == UPLOAD_FILE_START) {
                    String tok = extractAuthToken();
                    if (!_tokenVerifier || !_tokenVerifier(tok)) {
                        _otaUnauthorized = true;
                        _otaStarted = false;
                        _otaFinished = false;
                        return;
                    }
                    _otaUnauthorized = false;
                    _otaStarted = Update.begin(UPDATE_SIZE_UNKNOWN);
                    _otaFinished = false;
                } else if (upload.status == UPLOAD_FILE_WRITE) {
                    if (_otaUnauthorized) return;
                    if (_otaStarted && Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
                        Update.printError(Serial);
                    }
                } else if (upload.status == UPLOAD_FILE_END) {
                    if (_otaUnauthorized) return;
                    _otaFinished = _otaStarted && Update.end(true);
                    if (!_otaFinished) {
                        Update.printError(Serial);
                    }
                } else if (upload.status == UPLOAD_FILE_ABORTED) {
                    if (_otaStarted) Update.abort();
                    _otaStarted = false;
                    _otaFinished = false;
                    _otaUnauthorized = false;
                }
            }
        );
    }

    void addCors() {
        _server.client().setNoDelay(true);
        _server.sendHeader("Access-Control-Allow-Origin", "*");
        _server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        _server.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-Sprout-Token");
    }

    void updateLocalClock() {
        unsigned long now = millis();
        if (now - _lastClockCheckMs < 500) return;
        _lastClockCheckMs = now;

        time_t raw = time(nullptr);
        if (raw > 1700000000L) {
            time_t local = raw + _cfg->tzOffsetSec;
            struct tm t;
            gmtime_r(&local, &t);
            _rt->timeValid = true;
            _rt->hour = t.tm_hour;
            _rt->minute = t.tm_min;
            _rt->second = t.tm_sec;
            _rt->weekday = t.tm_wday;
            _rt->month = t.tm_mon + 1;
            _rt->day = t.tm_mday;
            _rt->year = t.tm_year + 1900;
        }
    }

    SproutConfig* _cfg = nullptr;
    SproutRuntime* _rt = nullptr;
    CommandHandler _cmdHandler;
    StatusProvider _statusProvider;
    PublicInfoProvider _publicInfoProvider;
    TokenVerifier _tokenVerifier;
    PairHandler _pairHandler;
    VisitHandler _visitHandler;
    BusyCheck _busyCheck;
    WebServer _server{80};
    bool _mdnsStarted = false;
    bool _serverStarted = false;
    bool _otaStarted = false;
    bool _otaFinished = false;
    bool _otaUnauthorized = false;
    bool _wifiEventRegistered = false;
    volatile bool _radioRetunePending = false;
    volatile bool _pauseBg = false;
    unsigned long _lastRetryMs = 0;
    unsigned long _disconnectSinceMs = 0;
    uint16_t _reconnectAttempts = 0;
    unsigned long _lastClockCheckMs = 0;

    // Core 0 non-blocking background worker state
    TaskHandle_t _bgTaskHandle = nullptr;
    SemaphoreHandle_t _bgMutex = nullptr;
    bool _peerReqPending = false;
    volatile bool _peerResultReady = false;
    char _bgSelfId[13] = "";
    PeerInfo _bgPeers[SproutRuntime::MAX_PEERS];
    uint8_t _bgPeerCount = 0;
    bool _weatherReqPending = false;
    volatile bool _weatherResultReady = false;
    float _bgReqLat = 0.0f;
    float _bgReqLon = 0.0f;
    float _bgTempC = 20.0f;
    float _bgWindKmh = 0.0f;
    int16_t _bgWeatherCode = -1;
    bool _bgHasTz = false;
    int32_t _bgTzOffset = 0;
};
