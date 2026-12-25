#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "config.h"
#include "themes.h"
#include "touch.h"
#include "renderer.h"
#include "net_weather.h"

TFT_eSPI tft;
Preferences prefs;
SproutConfig cfg;
SproutRuntime rt;
TouchButton touchBtn;
SproutRenderer renderer(&tft);
SproutNet net;

String serialLineBuf;
bool serialOverflow = false;
unsigned long lastFrameMs = 0;
unsigned long lastScheduleCheckMs = 0;

// --- Backlight control (active LOW on NM-TV-1.54) ---
void applyBacklight() {
    uint8_t pct = rt.sleeping ? cfg.nightDim : cfg.brightness;
    pct = constrain(pct, 5, 100);
    // Active LOW: 255 = off, 0 = full bright
    uint8_t duty = (uint8_t)(255 - ((pct * 255) / 100));
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(TFT_BL, duty);
#else
    ledcWrite(BL_PWM_CHANNEL, duty);
#endif
}

// --- Persistent NVS load / save ---
void loadConfig() {
    prefs.begin("sprout", true);
    String name = prefs.getString("name", "Sprout");
    strncpy(cfg.name, name.c_str(), sizeof(cfg.name) - 1);
    cfg.name[sizeof(cfg.name) - 1] = '\0';
    cfg.mode = (ScreenMode)prefs.getUChar("mode", 0);
    cfg.theme = (ThemeId)prefs.getUChar("theme", 0);
    cfg.brightness = prefs.getUChar("bright", 80);
    cfg.nightDim = prefs.getUChar("ndim", 22);
    cfg.rotation = prefs.getUChar("rot", 0) % 4;
    cfg.use24h = prefs.getBool("u24h", false);
    cfg.useCelsius = prefs.getBool("ucel", false);
    cfg.wakeMin = prefs.getUShort("wake", 450);
    cfg.sleepMin = prefs.getUShort("sleep", 1350);
    cfg.autoSleep = prefs.getBool("asleep", true);
    String ssid = prefs.getString("ssid", "");
    String pass = prefs.getString("pass", "");
    String city = prefs.getString("city", "");
    strncpy(cfg.wifiSsid, ssid.c_str(), sizeof(cfg.wifiSsid) - 1);
    cfg.wifiSsid[sizeof(cfg.wifiSsid) - 1] = '\0';
    strncpy(cfg.wifiPass, pass.c_str(), sizeof(cfg.wifiPass) - 1);
    cfg.wifiPass[sizeof(cfg.wifiPass) - 1] = '\0';
    strncpy(cfg.city, city.c_str(), sizeof(cfg.city) - 1);
    cfg.city[sizeof(cfg.city) - 1] = '\0';
    cfg.lat = prefs.getFloat("lat", 0.0f);
    cfg.lon = prefs.getFloat("lon", 0.0f);
    cfg.hasLocation = prefs.getBool("hasloc", false);
    cfg.tzOffsetSec = prefs.getInt("tz", -21600);
    cfg.pats = prefs.getUInt("pats", 0);
    cfg.accessory = (AccessoryPref)prefs.getUChar("acc", (uint8_t)AccessoryPref::Seasonal);
    prefs.end();
}

void saveConfig() {
    prefs.begin("sprout", false);
    prefs.putString("name", cfg.name);
    prefs.putUChar("mode", (uint8_t)cfg.mode);
    prefs.putUChar("theme", (uint8_t)cfg.theme);
    prefs.putUChar("bright", cfg.brightness);
    prefs.putUChar("ndim", cfg.nightDim);
    prefs.putUChar("rot", cfg.rotation);
    prefs.putBool("u24h", cfg.use24h);
    prefs.putBool("ucel", cfg.useCelsius);
    prefs.putUShort("wake", cfg.wakeMin);
    prefs.putUShort("sleep", cfg.sleepMin);
    prefs.putBool("asleep", cfg.autoSleep);
    prefs.putString("ssid", cfg.wifiSsid);
    prefs.putString("pass", cfg.wifiPass);
    prefs.putString("city", cfg.city);
    prefs.putFloat("lat", cfg.lat);
    prefs.putFloat("lon", cfg.lon);
    prefs.putBool("hasloc", cfg.hasLocation);
    prefs.putInt("tz", cfg.tzOffsetSec);
    prefs.putUInt("pats", cfg.pats);
    prefs.putUChar("acc", (uint8_t)cfg.accessory);
    prefs.end();
}

void recordEvent(const char* evName) {
    rt.eventSeq++;
    strncpy(rt.lastEvent, evName, sizeof(rt.lastEvent) - 1);
    rt.lastEvent[sizeof(rt.lastEvent) - 1] = '\0';

    JsonDocument doc;
    doc["event"] = evName;
    doc["seq"] = rt.eventSeq;
    doc["mode"] = (cfg.mode == ScreenMode::Clock) ? "clock" : "pet";
    doc["sleeping"] = rt.sleeping;
    doc["pats"] = cfg.pats;
    String out;
    serializeJson(doc, out);
    Serial.println(out);
}

String buildStatusJson() {
    JsonDocument doc;
    doc["event"] = "status";
    doc["name"] = cfg.name;
    doc["fw"] = FW_VERSION;
    doc["mode"] = (cfg.mode == ScreenMode::Clock) ? "clock" : "pet";
    doc["theme"] = themeToName(cfg.theme);
    doc["mood"] = moodToName(rt.moodOverride);
    doc["time_preview"] = timeOverrideToName(rt.timeOverride);
    doc["accessory"] = accessoryToName(cfg.accessory);
    doc["active_accessory"] = accessoryToName(resolveActiveAccessory(cfg.accessory, rt.year, rt.month, rt.day));
    doc["sleeping"] = rt.sleeping;
    doc["auto_sleep"] = cfg.autoSleep;
    doc["wake_min"] = cfg.wakeMin;
    doc["sleep_min"] = cfg.sleepMin;
    doc["brightness"] = cfg.brightness;
    doc["night_dim"] = cfg.nightDim;
    doc["rotation"] = cfg.rotation;
    doc["use_24h"] = cfg.use24h;
    doc["use_celsius"] = cfg.useCelsius;
    doc["pats"] = cfg.pats;
    doc["wifi"] = rt.wifiConnected;
    doc["wifi_rssi"] = rt.wifiConnected ? WiFi.RSSI() : 0;
    doc["uptime_sec"] = (uint32_t)(millis() / 1000UL);
    doc["ssid"] = cfg.wifiSsid;
    doc["ip"] = rt.ipStr;
    doc["hostname"] = DEVICE_HOSTNAME ".local";
    doc["city"] = cfg.city;
    doc["weather_valid"] = rt.weatherValid;
    doc["weather_code"] = rt.weatherCode;
    doc["weather_label"] = weatherKindLabel(rt.weatherKind);
    doc["temp_c"] = rt.tempC;
    doc["wind_kmh"] = rt.windKmh;
    doc["alert"] = alertToName(rt.alertKind);
    doc["alert_title"] = rt.alertTitle;
    doc["time_valid"] = rt.timeValid;
    doc["hour"] = rt.hour;
    doc["minute"] = rt.minute;
    doc["weekday"] = rt.weekday;
    doc["month"] = rt.month;
    doc["day"] = rt.day;
    unsigned long now = millis();
    bool bubbleActive = (rt.bubbleText[0] != '\0') && isSpanActive(now, rt.bubbleStartMs, rt.bubbleDurMs);
    doc["bubble_active"] = bubbleActive;
    doc["bubble_kind"] = bubbleKindToName(rt.bubbleKind);
    doc["bubble_text"] = bubbleActive ? rt.bubbleText : "";
    doc["happy"] = isSpanActive(now, rt.happyStartMs, rt.happyDurMs);
    doc["confetti"] = isSpanActive(now, rt.confettiStartMs, rt.confettiDurMs);
    doc["timer_running"] = rt.timerRunning;
    doc["timer_paused"] = rt.timerPaused;
    doc["timer_rem"] = rt.timerRemSec;
    doc["timer_total"] = rt.timerTotalSec;
    doc["timer_label"] = rt.timerLabel;
    doc["media_playing"] = rt.mediaPlaying;
    doc["media_title"] = rt.mediaTitle;
    doc["media_artist"] = rt.mediaArtist;
    doc["event_seq"] = rt.eventSeq;
    doc["last_event"] = rt.lastEvent;
    doc["frame_us"] = rt.lastFrameUs;
    doc["free_heap"] = ESP.getFreeHeap();

    String out;
    serializeJson(doc, out);
    return out;
}

void triggerPetReaction(bool fromTouch) {
    unsigned long now = millis();
    rt.happyStartMs = now;
    rt.happyDurMs = 3200UL;
    rt.lastPetMs = now;
    cfg.pats++;
    if (cfg.pats % 5 == 0) {
        prefs.begin("sprout", false);
        prefs.putUInt("pats", cfg.pats);
        prefs.end();
    }

    bool visuallySleeping = (rt.moodOverride == MoodOverride::Sleepy) ||
                            (rt.moodOverride == MoodOverride::Auto && rt.sleeping);
    if (cfg.mode == ScreenMode::Clock) {
        renderer.triggerHearts(120, 188, visuallySleeping ? 2 : 5);
    } else if (visuallySleeping) {
        // Gentle sleepy heart above log home doorway!
        renderer.triggerHearts(178, 152, 2);
    } else {
        renderer.triggerHearts(78, 134, 5);
    }

    if (fromTouch) {
        recordEvent("touch_tap");
    }
}

bool isScheduledSleepTime() {
    if (!rt.timeValid) return false;
    uint16_t curMin = rt.hour * 60 + rt.minute;
    if (cfg.sleepMin > cfg.wakeMin) {
        // Normal schedule e.g. wake 7:30 (450), sleep 22:30 (1350)
        return (curMin >= cfg.sleepMin || curMin < cfg.wakeMin);
    } else {
        // Overnight shift schedule e.g. wake 10:00 (600), sleep 01:00 (60)
        return (curMin >= cfg.sleepMin && curMin < cfg.wakeMin);
    }
}

void updateSleepSchedule() {
    unsigned long now = millis();
    if (now - lastScheduleCheckMs < 5000UL) return;
    lastScheduleCheckMs = now;

    if (!cfg.autoSleep || !rt.timeValid) return;

    bool schedSleep = isScheduledSleepTime();
    if (schedSleep != rt.lastScheduledSleep) {
        // Crossing a schedule boundary clears manual override
        rt.lastScheduledSleep = schedSleep;
        rt.manualSleepOverride = false;
        rt.sleeping = schedSleep;
        applyBacklight();
    } else if (!rt.manualSleepOverride && rt.sleeping != schedSleep) {
        rt.sleeping = schedSleep;
        applyBacklight();
    }
}

// --- Unified JSON Command Processor (USB Serial & Wi-Fi HTTP) ---
String handleCommandJson(const String& raw, const char* transportName) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, raw);
    if (err) {
        return "{\"event\":\"error\",\"message\":\"invalid_json\"}";
    }

    const char* cmd = doc["cmd"] | "";
    if (strcmp(cmd, "ping") == 0) {
        JsonDocument rep;
        rep["event"] = "pong";
        rep["name"] = cfg.name;
        rep["fw"] = FW_VERSION;
        rep["wifi"] = rt.wifiConnected;
        rep["ip"] = rt.ipStr;
        rep["hostname"] = DEVICE_HOSTNAME ".local";
        rep["transport"] = transportName;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "get_status") == 0) {
        return buildStatusJson();
    }

    if (strcmp(cmd, "touch_info") == 0) {
        JsonDocument rep;
        rep["event"] = "touch_info";
        rep["mode"] = touchBtn.isDigitalMode() ? "digital" : "capacitive";
        rep["idle"] = touchBtn.idleLevel();
        rep["raw"] = touchBtn.rawValue();
        rep["baseline"] = touchBtn.baseline();
        rep["pressed"] = touchBtn.isPressed();
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "pet") == 0) {
        triggerPetReaction(false);
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_mode") == 0) {
        const char* m = doc["mode"] | "pet";
        cfg.mode = (strcasecmp(m, "clock") == 0) ? ScreenMode::Clock : ScreenMode::Pet;
        saveConfig();
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_theme") == 0) {
        cfg.theme = themeFromName(doc["theme"] | "classic");
        saveConfig();
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_mood") == 0) {
        rt.moodOverride = moodFromName(doc["mood"] | "auto");
        if (rt.moodOverride == MoodOverride::Happy) {
            rt.happyStartMs = millis();
            rt.happyDurMs = 4000UL;
            renderer.triggerHearts(cfg.mode == ScreenMode::Clock ? 120 : 78, 140, 4);
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_time_preview") == 0) {
        rt.timeOverride = timeOverrideFromName(doc["time_preview"] | "auto");
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_accessory") == 0) {
        cfg.accessory = accessoryFromName(doc["accessory"] | "seasonal");
        saveConfig();
        return buildStatusJson();
    }

    if (strcmp(cmd, "timer") == 0) {
        const char* act = doc["action"] | "stop";
        if (strcasecmp(act, "start") == 0) {
            uint32_t secs = constrain(doc["seconds"] | 1500, 10, 7200);
            const char* lbl = doc["label"] | "Focus";
            strncpy(rt.timerLabel, lbl, sizeof(rt.timerLabel) - 1);
            rt.timerLabel[sizeof(rt.timerLabel) - 1] = '\0';
            rt.timerTotalSec = secs;
            rt.timerRemSec = secs;
            rt.timerRunning = true;
            rt.timerPaused = false;
            rt.timerLastTickMs = millis();
            // Wake Sprout gently to focus with you
            rt.sleeping = false;
            rt.manualSleepOverride = true;
            applyBacklight();
        } else if (strcasecmp(act, "pause") == 0) {
            if (rt.timerRunning) {
                rt.timerPaused = !rt.timerPaused;
                rt.timerLastTickMs = millis();
            }
        } else {
            rt.timerRunning = false;
            rt.timerPaused = false;
            rt.timerRemSec = 0;
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "now_playing") == 0) {
        rt.mediaPlaying = doc["playing"] | false;
        const char* t = doc["title"] | "";
        const char* a = doc["artist"] | "";
        strncpy(rt.mediaTitle, t, sizeof(rt.mediaTitle) - 1);
        rt.mediaTitle[sizeof(rt.mediaTitle) - 1] = '\0';
        strncpy(rt.mediaArtist, a, sizeof(rt.mediaArtist) - 1);
        rt.mediaArtist[sizeof(rt.mediaArtist) - 1] = '\0';
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_sleep") == 0) {
        bool target = doc["sleeping"] | (!rt.sleeping);
        rt.sleeping = target;
        if (target) {
            rt.moodOverride = MoodOverride::Auto;
        }
        rt.manualSleepOverride = true;
        applyBacklight();
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_brightness") == 0) {
        if (doc["value"].is<int>()) {
            cfg.brightness = constrain(doc["value"].as<int>(), 10, 100);
        }
        if (doc["night_dim"].is<int>()) {
            cfg.nightDim = constrain(doc["night_dim"].as<int>(), 5, 60);
        }
        applyBacklight();
        saveConfig();
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_rotation") == 0) {
        int r = doc["rotation"] | 0;
        if (r == 90) r = 1;
        else if (r == 180) r = 2;
        else if (r == 270) r = 3;
        cfg.rotation = ((r % 4) + 4) % 4;
        tft.setRotation(cfg.rotation);
        saveConfig();
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_units") == 0) {
        if (doc["use_24h"].is<bool>()) cfg.use24h = doc["use_24h"].as<bool>();
        if (doc["use_celsius"].is<bool>()) cfg.useCelsius = doc["use_celsius"].as<bool>();
        saveConfig();
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_schedule") == 0) {
        if (doc["wake_min"].is<int>()) cfg.wakeMin = constrain(doc["wake_min"].as<int>(), 0, 1439);
        if (doc["sleep_min"].is<int>()) cfg.sleepMin = constrain(doc["sleep_min"].as<int>(), 0, 1439);
        if (doc["auto_sleep"].is<bool>()) cfg.autoSleep = doc["auto_sleep"].as<bool>();
        rt.manualSleepOverride = false;
        if (cfg.autoSleep && rt.timeValid) {
            rt.sleeping = isScheduledSleepTime();
            rt.lastScheduledSleep = rt.sleeping;
            applyBacklight();
        }
        saveConfig();
        return buildStatusJson();
    }

    if (strcmp(cmd, "say") == 0) {
        const char* txt = doc["text"] | "";
        int secs = constrain(doc["seconds"] | 12, 0, 120);
        const char* kind = doc["kind"] | "note";
        strncpy(rt.bubbleText, txt, sizeof(rt.bubbleText) - 1);
        rt.bubbleText[sizeof(rt.bubbleText) - 1] = '\0';
        if (strcasecmp(kind, "hydrate") == 0) rt.bubbleKind = BubbleKind::Hydrate;
        else if (strcasecmp(kind, "stretch") == 0) rt.bubbleKind = BubbleKind::Stretch;
        else if (strcasecmp(kind, "love") == 0) rt.bubbleKind = BubbleKind::Love;
        else rt.bubbleKind = BubbleKind::Note;
        if (secs > 0 && strlen(txt) > 0) {
            rt.bubbleStartMs = millis();
            rt.bubbleDurMs = (unsigned long)secs * 1000UL;
        } else {
            rt.bubbleDurMs = 0;
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_time") == 0) {
        int64_t epoch = doc["epoch"] | 0LL;
        int32_t tz = doc["tz_offset"] | cfg.tzOffsetSec;
        if (epoch > 1700000000LL) {
            bool tzChanged = (tz != cfg.tzOffsetSec);
            net.syncTimeFromEpoch(epoch, tz);
            if (tzChanged) saveConfig();
            if (cfg.autoSleep && !rt.manualSleepOverride) {
                rt.sleeping = isScheduledSleepTime();
                rt.lastScheduledSleep = rt.sleeping;
                applyBacklight();
            }
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_weather") == 0) {
        bool locChanged = false;
        if (doc["city"].is<const char*>()) {
            const char* newCity = doc["city"].as<const char*>();
            if (strncmp(cfg.city, newCity, sizeof(cfg.city) - 1) != 0) {
                strncpy(cfg.city, newCity, sizeof(cfg.city) - 1);
                cfg.city[sizeof(cfg.city) - 1] = '\0';
                locChanged = true;
            }
        }
        if (doc["lat"].is<float>() && doc["lon"].is<float>()) {
            float newLat = doc["lat"].as<float>();
            float newLon = doc["lon"].as<float>();
            if (!cfg.hasLocation || fabsf(cfg.lat - newLat) > 0.0005f || fabsf(cfg.lon - newLon) > 0.0005f) {
                cfg.lat = newLat;
                cfg.lon = newLon;
                cfg.hasLocation = true;
                locChanged = true;
            }
        }
        if (doc["temp_c"].is<float>() && doc["weather_code"].is<int>()) {
            rt.tempC = doc["temp_c"].as<float>();
            rt.weatherCode = doc["weather_code"].as<int>();
            rt.weatherKind = weatherKindFromWmo(rt.weatherCode);
            rt.weatherValid = true;
            rt.lastWeatherFetchMs = millis();
        }
        if (doc["wind_kmh"].is<float>()) {
            rt.windKmh = doc["wind_kmh"].as<float>();
        }
        if (doc["alert"].is<const char*>()) {
            rt.alertKind = alertFromName(doc["alert"].as<const char*>());
        }
        if (doc["alert_title"].is<const char*>()) {
            strncpy(rt.alertTitle, doc["alert_title"].as<const char*>(), sizeof(rt.alertTitle) - 1);
            rt.alertTitle[sizeof(rt.alertTitle) - 1] = '\0';
        }
        if (locChanged) {
            saveConfig();
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "wifi_setup") == 0) {
        const char* ssid = doc["ssid"] | "";
        const char* pass = doc["password"] | "";
        strncpy(cfg.wifiSsid, ssid, sizeof(cfg.wifiSsid) - 1);
        cfg.wifiSsid[sizeof(cfg.wifiSsid) - 1] = '\0';
        strncpy(cfg.wifiPass, pass, sizeof(cfg.wifiPass) - 1);
        cfg.wifiPass[sizeof(cfg.wifiPass) - 1] = '\0';
        saveConfig();

        bool ok = net.connectWifi(cfg.wifiSsid, cfg.wifiPass, true);
        if (ok && cfg.hasLocation) {
            net.fetchOpenMeteo();
        }
        JsonDocument rep;
        rep["event"] = "wifi_result";
        rep["connected"] = ok;
        rep["ip"] = rt.ipStr;
        rep["hostname"] = DEVICE_HOSTNAME ".local";
        rep["ssid"] = cfg.wifiSsid;
        String out;
        serializeJson(rep, out);
        return out;
    }

    return "{\"event\":\"error\",\"message\":\"unknown_cmd\"}";
}

void processSerial() {
    int budget = 256;
    while (Serial.available() > 0 && budget-- > 0) {
        char ch = (char)Serial.read();
        if (ch == '\r') continue;
        if (ch == '\n') {
            if (!serialOverflow) {
                serialLineBuf.trim();
                if (serialLineBuf.length() > 0) {
                    String reply = handleCommandJson(serialLineBuf, "usb");
                    Serial.println(reply);
                }
            }
            serialLineBuf = "";
            serialOverflow = false;
        } else if (!serialOverflow) {
            if (serialLineBuf.length() < 512) {
                serialLineBuf += ch;
            } else {
                serialOverflow = true;
                serialLineBuf = "";
            }
        }
    }
}

void handleTouch() {
    TouchEvent ev = touchBtn.update();
    if (ev == TouchEvent::SingleTap) {
        triggerPetReaction(true);
    } else if (ev == TouchEvent::DoubleTap) {
        cfg.mode = (cfg.mode == ScreenMode::Pet) ? ScreenMode::Clock : ScreenMode::Pet;
        saveConfig();
        recordEvent("touch_double");
    } else if (ev == TouchEvent::LongPress) {
        rt.sleeping = !rt.sleeping;
        if (rt.sleeping) {
            rt.moodOverride = MoodOverride::Auto;
        }
        rt.manualSleepOverride = true;
        applyBacklight();
        recordEvent("touch_hold");
    }
}

void setup() {
    Serial.begin(115200);
    serialLineBuf.reserve(256);
    delay(120);

    // 1. Power on the NM-TV-1.54 LCD power rail (active LOW)
    pinMode(TFT_PWER_PIN, OUTPUT);
    digitalWrite(TFT_PWER_PIN, LOW);
    delay(40);

    // 2. Configure smooth PWM backlight (active LOW)
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(TFT_BL, BL_PWM_FREQ, BL_PWM_RES);
    ledcWrite(TFT_BL, 255); // Start dark until first frame renders
#else
    ledcSetup(BL_PWM_CHANNEL, BL_PWM_FREQ, BL_PWM_RES);
    ledcAttachPin(TFT_BL, BL_PWM_CHANNEL);
    ledcWrite(BL_PWM_CHANNEL, 255); // Start dark until first frame renders
#endif

    loadConfig();

    // 3. Init 240x240 ST7789 display
    tft.init();
    tft.setRotation(cfg.rotation);
    tft.fillScreen(TFT_BLACK);

    renderer.begin();

    // 4. Calibrate top capacitive touch button (GPIO 32)
    touchBtn.begin(TOUCH_PIN);

    // 5. Render initial cozy frame & fade in backlight
    renderer.renderFrame(cfg, rt);
    applyBacklight();

    // 6. Start async Wi-Fi / mDNS / HTTP server
    net.begin(
        &cfg,
        &rt,
        [](const String& body) { return handleCommandJson(body, "wifi"); },
        []() { return buildStatusJson(); }
    );

    // Announce ready over USB Serial
    Serial.println("{\"event\":\"ready\",\"name\":\"Sprout\",\"fw\":\"" FW_VERSION "\"}");
}

void updateFocusTimer() {
    if (!rt.timerRunning || rt.timerPaused) return;
    unsigned long now = millis();
    if (now - rt.timerLastTickMs >= 1000UL) {
        uint32_t elapsed = (now - rt.timerLastTickMs) / 1000UL;
        rt.timerLastTickMs += elapsed * 1000UL;
        if (elapsed >= rt.timerRemSec) {
            rt.timerRemSec = 0;
            rt.timerRunning = false;
            rt.timerPaused = false;
            rt.happyStartMs = now;
            rt.happyDurMs = 7000UL;
            rt.confettiStartMs = now;
            rt.confettiDurMs = 7000UL;
            renderer.triggerHearts(78, 128, 7);
            strncpy(rt.bubbleText, "Focus complete! Great job!", sizeof(rt.bubbleText) - 1);
            rt.bubbleText[sizeof(rt.bubbleText) - 1] = '\0';
            rt.bubbleKind = BubbleKind::Love;
            rt.bubbleStartMs = now;
            rt.bubbleDurMs = 9000UL;
            recordEvent("timer_done");
        } else {
            rt.timerRemSec -= elapsed;
        }
    }
}

void midFrameService() {
    handleTouch();
    net.pumpClient();
}

void loop() {
    processSerial();
    handleTouch();
    net.update();
    updateSleepSchedule();
    updateFocusTimer();

    unsigned long now = millis();
    if (now - lastFrameMs >= 55) { // ~18 FPS buttery cottagecore animation
        lastFrameMs = now;
        renderer.renderFrame(cfg, rt, midFrameService);
    }
}
