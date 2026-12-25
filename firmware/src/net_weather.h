#pragma once
#include <Arduino.h>
#include <WiFi.h>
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
    using CommandHandler = std::function<String(const String& jsonBody)>;
    using StatusProvider = std::function<String()>;

    void begin(SproutConfig* cfg, SproutRuntime* rt, CommandHandler cmdHandler, StatusProvider statusProvider) {
        _cfg = cfg;
        _rt = rt;
        _cmdHandler = cmdHandler;
        _statusProvider = statusProvider;

        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);
        WiFi.setHostname(DEVICE_HOSTNAME);
        WiFi.setAutoReconnect(true);

        if (strlen(_cfg->wifiSsid) > 0) {
            connectWifi(_cfg->wifiSsid, _cfg->wifiPass, false);
        }
    }

    // Attempt Wi-Fi connection; when blocking=true (e.g. from wifi_setup), waits up to 12s for an IP
    bool connectWifi(const char* ssid, const char* pass, bool blocking) {
        if (!ssid || strlen(ssid) == 0) return false;
        WiFi.disconnect(true, true);
        delay(80);
        WiFi.mode(WIFI_STA);
        WiFi.setSleep(false);
        WiFi.setHostname(DEVICE_HOSTNAME);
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
        wl_status_t st = WiFi.status();
        if (st == WL_CONNECTED) {
            if (!_rt->wifiConnected) {
                onWifiConnected();
            }
            if (_serverStarted) {
                _server.handleClient();
            }
            // Periodic Open-Meteo fallback refresh every 20 minutes (delayed 15s after boot so PC push goes first)
            unsigned long now = millis();
            if (_cfg->hasLocation && now > 15000UL && (_rt->lastWeatherFetchMs == 0 || now - _rt->lastWeatherFetchMs > 1200000UL)) {
                fetchOpenMeteo();
            }
        } else {
            if (_rt->wifiConnected) {
                _rt->wifiConnected = false;
                _rt->ipStr[0] = '\0';
            }
            // Retry Wi-Fi cleanly if disconnected without interrupting an active WPA2 handshake
            if (strlen(_cfg->wifiSsid) > 0 &&
                (st == WL_DISCONNECTED || st == WL_NO_SSID_AVAIL || st == WL_CONNECT_FAILED) &&
                (millis() - _lastRetryMs > 30000UL)) {
                _lastRetryMs = millis();
                WiFi.reconnect();
            }
        }

        updateLocalClock();
    }

    inline void pumpClient() {
        if (_serverStarted && _rt && _rt->wifiConnected) {
            _server.handleClient();
        }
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

        char url[220];
        snprintf(url, sizeof(url),
                 "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,weather_code,wind_speed_10m&timezone=auto",
                 _cfg->lat, _cfg->lon);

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
                    _rt->tempC = cur["temperature_2m"] | _rt->tempC;
                    _rt->weatherCode = cur["weather_code"] | -1;
                    _rt->windKmh = cur["wind_speed_10m"] | _rt->windKmh;
                    _rt->weatherKind = weatherKindFromWmo(_rt->weatherCode);
                    _rt->weatherValid = true;
                    // Also pick up utc_offset_seconds if available!
                    if (doc["utc_offset_seconds"].is<int>()) {
                        int32_t off = doc["utc_offset_seconds"].as<int32_t>();
                        if (off != _cfg->tzOffsetSec) {
                            _cfg->tzOffsetSec = off;
                            configTime(_cfg->tzOffsetSec, 0, "pool.ntp.org", "time.nist.gov");
                        }
                    }
                    return true;
                }
            }
            return false;
        }
        http.end();
        return false;
    }

private:
    void onWifiConnected() {
        WiFi.setSleep(false);
        _rt->wifiConnected = true;
        String ip = WiFi.localIP().toString();
        strncpy(_rt->ipStr, ip.c_str(), sizeof(_rt->ipStr) - 1);
        _rt->ipStr[sizeof(_rt->ipStr) - 1] = '\0';

        if (_mdnsStarted) {
            MDNS.end();
            _mdnsStarted = false;
        }
        if (MDNS.begin(DEVICE_HOSTNAME)) {
            MDNS.addService("http", "tcp", 80);
            _mdnsStarted = true;
        }

        // Sync NTP time with stored timezone offset
        configTime(_cfg->tzOffsetSec, 0, "pool.ntp.org", "time.nist.gov");

        if (!_serverStarted) {
            setupRoutes();
            _server.enableDelay(false);
            _server.begin();
            _serverStarted = true;
        }
    }

    void setupRoutes() {
        _server.on("/", HTTP_GET, [this]() {
            String html = "<!doctype html><html><head><meta charset='utf-8'><title>Sprout Desk Buddy</title>"
                          "<style>body{font-family:system-ui;background:#1b221e;color:#f6efe2;display:grid;place-items:center;height:100vh;margin:0}"
                          ".card{background:#252f29;padding:24px 32px;border-radius:18px;border:1px solid #3c4d42;text-align:center;max-width:360px}"
                          "h1{margin:0 0 8px;color:#ea7b6e}p{margin:6px 0;color:#c2d1be}</style></head>"
                          "<body><div class='card'><h1>Sprout is Online!</h1>"
                          "<p>NM-TV-1.54 Desk Buddy (v" FW_VERSION ")</p>"
                          "<p>IP: " + String(_rt->ipStr) + "</p>"
                          "<p>Use the Sprout Windows Companion App to customize me.</p></div></body></html>";
            _server.send(200, "text/html", html);
        });

        _server.on("/api/status", HTTP_GET, [this]() {
            addCors();
            _server.send(200, "application/json", _statusProvider());
        });

        _server.on("/api/cmd", HTTP_OPTIONS, [this]() {
            addCors();
            _server.send(204, "text/plain", "");
        });

        _server.on("/api/cmd", HTTP_POST, [this]() {
            addCors();
            String body = _server.arg("plain");
            String reply = _cmdHandler(body);
            _server.send(200, "application/json", reply);
        });

        // Built-in Wireless OTA Update page & endpoint (no need to open the cube ever again!)
        _server.on("/ota", HTTP_GET, [this]() {
            String html = "<!doctype html><html><head><meta charset='utf-8'><title>Sprout Wireless Update</title>"
                          "<style>body{font-family:system-ui;background:#1b221e;color:#f6efe2;display:grid;place-items:center;height:100vh;margin:0}"
                          ".card{background:#252f29;padding:24px 28px;border-radius:16px;border:1px solid #3c4d42;max-width:380px}"
                          "button{margin-top:12px;background:#e06b60;color:#fff;border:none;padding:10px 16px;border-radius:10px;font-weight:700;cursor:pointer}</style></head>"
                          "<body><div class='card'><h2>Sprout Wireless OTA Update</h2><p>Current firmware: v" FW_VERSION "</p>"
                          "<form method='POST' action='/api/ota' enctype='multipart/form-data'>"
                          "<input type='file' name='firmware' accept='.bin' required><br>"
                          "<button type='submit'>Upload &amp; Reboot Sprout</button></form></div></body></html>";
            _server.send(200, "text/html", html);
        });

        _server.on(
            "/api/ota",
            HTTP_POST,
            [this]() {
                addCors();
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
                    _otaStarted = Update.begin(UPDATE_SIZE_UNKNOWN);
                    _otaFinished = false;
                } else if (upload.status == UPLOAD_FILE_WRITE) {
                    if (_otaStarted && Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
                        Update.printError(Serial);
                    }
                } else if (upload.status == UPLOAD_FILE_END) {
                    _otaFinished = _otaStarted && Update.end(true);
                    if (!_otaFinished) {
                        Update.printError(Serial);
                    }
                } else if (upload.status == UPLOAD_FILE_ABORTED) {
                    Update.abort();
                    _otaStarted = false;
                    _otaFinished = false;
                }
            }
        );
    }

    void addCors() {
        _server.client().setNoDelay(true);
        _server.sendHeader("Access-Control-Allow-Origin", "*");
        _server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        _server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
    }

    void updateLocalClock() {
        unsigned long now = millis();
        if (now - _lastClockCheckMs < 500) return;
        _lastClockCheckMs = now;

        time_t raw = time(nullptr);
        if (raw > 1700000000L) { // Valid epoch (> Nov 2023)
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
    WebServer _server{80};
    bool _mdnsStarted = false;
    bool _serverStarted = false;
    bool _otaStarted = false;
    bool _otaFinished = false;
    unsigned long _lastRetryMs = 0;
    unsigned long _lastClockCheckMs = 0;
};
