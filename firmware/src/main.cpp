#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_mac.h>
#include <esp_random.h>
#include "config.h"
#include "themes.h"
#include "touch.h"
#if SPROUT_ENABLE_SENSORS
#include "buzzer.h"
#include "imu.h"
#endif
#include "renderer.h"
#include "net_weather.h"

TFT_eSPI tft;
Preferences prefs;
SproutConfig cfg;
SproutRuntime rt;
TouchButton touchBtn;
#if SPROUT_ENABLE_SENSORS
SproutBuzzer buzzer;
SproutImu imu;
AlertKind lastChirpAlert = AlertKind::None;
#endif
SproutRenderer renderer(&tft);
SproutNet net;

enum class SoundCue : uint8_t {
    Boot, Pat, Tick, Treat, Bubble, Visit, TimerStart, TimerDone, Dizzy, Sleep, Wake, Alert,
    Knock, Tumble, ToyCatch, Sing, Hourly
};

inline void playSoundCue(SoundCue cue) {
#if SPROUT_ENABLE_SENSORS
    switch (cue) {
        case SoundCue::Boot:       buzzer.play(SoundId::Boot, cfg, rt); break;
        case SoundCue::Pat:        buzzer.play(SoundId::Pat, cfg, rt); break;
        case SoundCue::Tick:       buzzer.play(SoundId::Tick, cfg, rt); break;
        case SoundCue::Treat:      buzzer.play(SoundId::Treat, cfg, rt); break;
        case SoundCue::Bubble:     buzzer.play(SoundId::Bubble, cfg, rt); break;
        case SoundCue::Visit:      buzzer.play(SoundId::Visit, cfg, rt); break;
        case SoundCue::TimerStart: buzzer.play(SoundId::TimerStart, cfg, rt); break;
        case SoundCue::TimerDone:  buzzer.play(SoundId::TimerDone, cfg, rt); break;
        case SoundCue::Dizzy:      buzzer.play(SoundId::Dizzy, cfg, rt); break;
        case SoundCue::Sleep:      buzzer.play(SoundId::Sleep, cfg, rt); break;
        case SoundCue::Wake:       buzzer.play(SoundId::Wake, cfg, rt); break;
        case SoundCue::Alert:      buzzer.play(SoundId::Alert, cfg, rt); break;
        case SoundCue::Knock:      buzzer.play(SoundId::Knock, cfg, rt); break;
        case SoundCue::Tumble:     buzzer.play(SoundId::Tumble, cfg, rt); break;
        case SoundCue::ToyCatch:   buzzer.play(SoundId::ToyCatch, cfg, rt); break;
        case SoundCue::Sing:       buzzer.play(SoundId::Sing, cfg, rt); break;
        case SoundCue::Hourly:     buzzer.play(SoundId::Hourly, cfg, rt); break;
    }
#else
    (void)cue;
#endif
}

String serialLineBuf;
bool serialOverflow = false;
unsigned long lastFrameMs = 0;
unsigned long lastScheduleCheckMs = 0;
unsigned long lastPeerScanMs = 0;
unsigned long lastVisitPatRxMs = 0;
unsigned long lastSocialRxMs = 0;
unsigned long lastMdnsSyncMs = 0;
bool lastMdnsBusy = false;

static constexpr unsigned long PAIR_WINDOW_MS = 90000UL;
static constexpr unsigned long PAIR_LOCK_MS = 30000UL;
static constexpr unsigned long DEFAULT_VISIT_MS = 180000UL;
static constexpr unsigned long AUTO_VISIT_MIN_MS = 2700000UL; // 45 min
static constexpr unsigned long AUTO_VISIT_MAX_MS = 5400000UL; // 90 min
static constexpr unsigned long PEER_SCAN_INTERVAL_MS = 120000UL; // 2 min
static constexpr unsigned long PC_SYNC_STALE_MS = 180000UL; // 3 min PC heartbeat timeout for On Air / Game Quiet

// --- Constant-time string compare for pairing PIN & token ---
bool secureStrEq(const char* a, const char* b) {
    if (!a || !b) return false;
    size_t la = strlen(a);
    size_t lb = strlen(b);
    size_t maxLen = (la > lb) ? la : lb;
    uint8_t diff = (la == lb) ? 0 : 1;
    for (size_t i = 0; i < maxLen; i++) {
        uint8_t ca = (i < la) ? (uint8_t)a[i] : 0;
        uint8_t cb = (i < lb) ? (uint8_t)b[i] : 0;
        diff |= (ca ^ cb);
    }
    return diff == 0;
}

bool isPaired() {
    return cfg.pairToken[0] != '\0';
}

bool verifyToken(const String& token) {
    if (!isPaired()) return false;
    if (token.length() == 0) return false;
    return secureStrEq(cfg.pairToken, token.c_str());
}

void sanitizeText(const char* in, char* out, size_t outSize, const char* fallback = "") {
    size_t j = 0;
    if (in) {
        for (size_t i = 0; in[i] != '\0' && j + 1 < outSize; i++) {
            unsigned char ch = (unsigned char)in[i];
            if (ch >= 32 && ch <= 126) {
                out[j++] = (char)ch;
            }
        }
    }
    out[j] = '\0';
    while (j > 0 && out[j - 1] == ' ') out[--j] = '\0';
    if (j == 0 && fallback && fallback[0] != '\0') {
        strncpy(out, fallback, outSize - 1);
        out[outSize - 1] = '\0';
    }
}

void showBubble(const char* msg, BubbleKind kind, unsigned long durMs) {
    unsigned long now = millis();
    strncpy(rt.bubbleText, msg, sizeof(rt.bubbleText) - 1);
    rt.bubbleText[sizeof(rt.bubbleText) - 1] = '\0';
    rt.bubbleKind = kind;
    rt.bubbleStartMs = now;
    rt.bubbleDurMs = durMs;
}

// --- Backlight control (active LOW on NM-TV-1.54) ---
void applyBacklight() {
    uint8_t pct = (rt.sleeping && !rt.pairingActive && rt.imuCalStep == 0) ? cfg.nightDim : cfg.brightness;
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
    uint8_t charVal = prefs.getUChar("char", 0);
    cfg.character = (charVal < 5) ? (CharacterId)charVal : CharacterId::Sprout;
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
    cfg.treats = prefs.getUInt("treats", 0);
    cfg.accessory = (AccessoryPref)prefs.getUChar("acc", (uint8_t)AccessoryPref::Seasonal);
    cfg.bdayMonth = prefs.getUChar("bmo", 0);
    cfg.bdayDay = prefs.getUChar("bdy", 0);
    cfg.doubleTapAction = prefs.getUChar("dtact", 0);
    cfg.longPressAction = prefs.getUChar("lpact", 0);
    String ptok = prefs.getString("ptok", "");
    String phost = prefs.getString("phost", "");
    strncpy(cfg.pairToken, ptok.c_str(), sizeof(cfg.pairToken) - 1);
    cfg.pairToken[sizeof(cfg.pairToken) - 1] = '\0';
    strncpy(cfg.pairedHost, phost.c_str(), sizeof(cfg.pairedHost) - 1);
    cfg.pairedHost[sizeof(cfg.pairedHost) - 1] = '\0';
    cfg.visitsEnabled = prefs.getBool("ven", true);
    cfg.autoVisits = prefs.getBool("aven", true);
    uint8_t wtx = prefs.getUChar("wtx", 0);
    cfg.wifiTxPower = (wtx < 3) ? (WifiTxPower)wtx : WifiTxPower::Max;
    uint8_t bzm = prefs.getUChar("bzmod", (uint8_t)BuzzerMode::Passive);
    cfg.buzzerMode = (bzm == (uint8_t)BuzzerMode::Off) ? BuzzerMode::Off : BuzzerMode::Passive;
    uint8_t bzs = prefs.getUChar("bzsty", (uint8_t)BuzzerStyle::Cozy);
    cfg.buzzerStyle = (bzs < 3) ? (BuzzerStyle)bzs : BuzzerStyle::Cozy;
    cfg.buzzerQuiet = prefs.getBool("bzq", true);
    cfg.buzzerMuted = prefs.getBool("bzmut", false);
    cfg.buzzerHourly = prefs.getBool("bzhr", false);
    cfg.imuEnabled = prefs.getBool("imuen", true);
    cfg.imuShakeReact = prefs.getBool("imushk", true);
    cfg.imuFlipSleep = prefs.getBool("imuflp", true);
    cfg.imuAutoRotate = prefs.getBool("imurot", false);
    cfg.imuInvertTilt = prefs.getBool("imuinv", false);
    cfg.imuRollToy = prefs.getBool("imutoy", true);
    cfg.imuKnockReact = prefs.getBool("imuknk", true);
    cfg.imuCalibrated = prefs.getBool("imucal", false);
    cfg.imuRefX = prefs.getFloat("imux", 0.0f);
    cfg.imuRefY = prefs.getFloat("imuy", -1.0f);
    cfg.imuRefZ = prefs.getFloat("imuz", 0.0f);
    cfg.imuRightX = prefs.getFloat("imrx", 1.0f);
    cfg.imuRightY = prefs.getFloat("imry", 0.0f);
    cfg.imuRightZ = prefs.getFloat("imrz", 0.0f);
    cfg.imuFwdX = prefs.getFloat("imfx", 0.0f);
    cfg.imuFwdY = prefs.getFloat("imfy", 0.0f);
    cfg.imuFwdZ = prefs.getFloat("imfz", 1.0f);
    cfg.imuHasFullBasis = prefs.getBool("imufb", false);
    prefs.end();
}

void saveSensorPrefs() {
    prefs.begin("sprout", false);
    prefs.putUChar("bzmod", (uint8_t)cfg.buzzerMode);
    prefs.putUChar("bzsty", (uint8_t)cfg.buzzerStyle);
    prefs.putBool("bzq", cfg.buzzerQuiet);
    prefs.putBool("bzmut", cfg.buzzerMuted);
    prefs.putBool("bzhr", cfg.buzzerHourly);
    prefs.putBool("imuen", cfg.imuEnabled);
    prefs.putBool("imushk", cfg.imuShakeReact);
    prefs.putBool("imuflp", cfg.imuFlipSleep);
    prefs.putBool("imurot", cfg.imuAutoRotate);
    prefs.putBool("imuinv", cfg.imuInvertTilt);
    prefs.putBool("imutoy", cfg.imuRollToy);
    prefs.putBool("imuknk", cfg.imuKnockReact);
    prefs.putBool("imucal", cfg.imuCalibrated);
    prefs.putFloat("imux", cfg.imuRefX);
    prefs.putFloat("imuy", cfg.imuRefY);
    prefs.putFloat("imuz", cfg.imuRefZ);
    prefs.putFloat("imrx", cfg.imuRightX);
    prefs.putFloat("imry", cfg.imuRightY);
    prefs.putFloat("imrz", cfg.imuRightZ);
    prefs.putFloat("imfx", cfg.imuFwdX);
    prefs.putFloat("imfy", cfg.imuFwdY);
    prefs.putFloat("imfz", cfg.imuFwdZ);
    prefs.putBool("imufb", cfg.imuHasFullBasis);
    prefs.end();
}

void saveConfig() {
    prefs.begin("sprout", false);
    prefs.putString("name", cfg.name);
    prefs.putUChar("mode", (uint8_t)cfg.mode);
    prefs.putUChar("theme", (uint8_t)cfg.theme);
    prefs.putUChar("char", (uint8_t)cfg.character);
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
    prefs.putUInt("treats", cfg.treats);
    prefs.putUChar("acc", (uint8_t)cfg.accessory);
    prefs.putUChar("bmo", cfg.bdayMonth);
    prefs.putUChar("bdy", cfg.bdayDay);
    prefs.putUChar("dtact", cfg.doubleTapAction);
    prefs.putUChar("lpact", cfg.longPressAction);
    prefs.putString("ptok", cfg.pairToken);
    prefs.putString("phost", cfg.pairedHost);
    prefs.putBool("ven", cfg.visitsEnabled);
    prefs.putBool("aven", cfg.autoVisits);
    prefs.putUChar("wtx", (uint8_t)cfg.wifiTxPower);
    prefs.putUChar("bzmod", (uint8_t)cfg.buzzerMode);
    prefs.putUChar("bzsty", (uint8_t)cfg.buzzerStyle);
    prefs.putBool("bzq", cfg.buzzerQuiet);
    prefs.putBool("bzmut", cfg.buzzerMuted);
    prefs.putBool("bzhr", cfg.buzzerHourly);
    prefs.putBool("imuen", cfg.imuEnabled);
    prefs.putBool("imushk", cfg.imuShakeReact);
    prefs.putBool("imuflp", cfg.imuFlipSleep);
    prefs.putBool("imurot", cfg.imuAutoRotate);
    prefs.putBool("imuinv", cfg.imuInvertTilt);
    prefs.putBool("imutoy", cfg.imuRollToy);
    prefs.putBool("imuknk", cfg.imuKnockReact);
    prefs.putBool("imucal", cfg.imuCalibrated);
    prefs.putFloat("imux", cfg.imuRefX);
    prefs.putFloat("imuy", cfg.imuRefY);
    prefs.putFloat("imuz", cfg.imuRefZ);
    prefs.putFloat("imrx", cfg.imuRightX);
    prefs.putFloat("imry", cfg.imuRightY);
    prefs.putFloat("imrz", cfg.imuRightZ);
    prefs.putFloat("imfx", cfg.imuFwdX);
    prefs.putFloat("imfy", cfg.imuFwdY);
    prefs.putFloat("imfz", cfg.imuFwdZ);
    prefs.putBool("imufb", cfg.imuHasFullBasis);
    prefs.end();
}

void savePairingPrefs() {
    prefs.begin("sprout", false);
    prefs.putString("ptok", cfg.pairToken);
    prefs.putString("phost", cfg.pairedHost);
    prefs.end();
}

void saveVisitPrefs() {
    prefs.begin("sprout", false);
    prefs.putBool("ven", cfg.visitsEnabled);
    prefs.putBool("aven", cfg.autoVisits);
    prefs.putUChar("wtx", (uint8_t)cfg.wifiTxPower);
    prefs.putUChar("bzmod", (uint8_t)cfg.buzzerMode);
    prefs.putUChar("bzsty", (uint8_t)cfg.buzzerStyle);
    prefs.putBool("bzq", cfg.buzzerQuiet);
    prefs.putBool("bzmut", cfg.buzzerMuted);
    prefs.putBool("bzhr", cfg.buzzerHourly);
    prefs.putBool("imuen", cfg.imuEnabled);
    prefs.putBool("imushk", cfg.imuShakeReact);
    prefs.putBool("imuflp", cfg.imuFlipSleep);
    prefs.putBool("imurot", cfg.imuAutoRotate);
    prefs.putBool("imuinv", cfg.imuInvertTilt);
    prefs.putBool("imutoy", cfg.imuRollToy);
    prefs.putBool("imuknk", cfg.imuKnockReact);
    prefs.putBool("imucal", cfg.imuCalibrated);
    prefs.putFloat("imux", cfg.imuRefX);
    prefs.putFloat("imuy", cfg.imuRefY);
    prefs.putFloat("imuz", cfg.imuRefZ);
    prefs.putFloat("imrx", cfg.imuRightX);
    prefs.putFloat("imry", cfg.imuRightY);
    prefs.putFloat("imrz", cfg.imuRightZ);
    prefs.putFloat("imfx", cfg.imuFwdX);
    prefs.putFloat("imfy", cfg.imuFwdY);
    prefs.putFloat("imfz", cfg.imuFwdZ);
    prefs.putBool("imufb", cfg.imuHasFullBasis);
    prefs.end();
}

void initHardwareIdentity() {
    uint8_t mac[6] = {0};
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    snprintf(rt.deviceId, sizeof(rt.deviceId), "%02x%02x%02x", mac[3], mac[4], mac[5]);
    snprintf(rt.macStr, sizeof(rt.macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    snprintf(rt.hostname, sizeof(rt.hostname), "sprout-%s", rt.deviceId);
}

const char* modeToStr(ScreenMode m) {
    if (m == ScreenMode::Clock) return "clock";
    if (m == ScreenMode::Potions) return "potions";
    return "pet";
}

const char* getVisitBusyReason(bool forAutoVisit = false) {
    if (rt.visitState != VisitState::Home) return "visiting";
    if (rt.sleeping) return "sleeping";
    if (rt.timerRunning) return "timer";
    if (rt.alertKind != AlertKind::None) return "alert";
    if (rt.pairingActive) return "pairing";
    if (rt.imuCalStep > 0) return "calibrating";
    if (forAutoVisit && rt.onAir) return "on_air";
    if (forAutoVisit && rt.gameQuiet) return "game_quiet";
    return "";
}

bool isCubeBusyForVisit() {
    return getVisitBusyReason(false)[0] != '\0';
}

bool isCubeBusyForAutoVisit() {
    return getVisitBusyReason(true)[0] != '\0';
}

void recordEvent(const char* evName, bool emitSerial = true) {
    rt.eventSeq++;
    strncpy(rt.lastEvent, evName, sizeof(rt.lastEvent) - 1);
    rt.lastEvent[sizeof(rt.lastEvent) - 1] = '\0';

    if (!emitSerial) return;

    JsonDocument doc;
    doc["event"] = evName;
    doc["seq"] = rt.eventSeq;
    doc["device_id"] = rt.deviceId;
    doc["mode"] = modeToStr(cfg.mode);
    doc["sleeping"] = rt.sleeping;
    doc["pats"] = cfg.pats;
    doc["paired"] = isPaired();
    doc["visit_state"] = visitStateToName(rt.visitState);
    String out;
    serializeJson(doc, out);
    Serial.println(out);
}

String buildPublicInfoJson() {
    JsonDocument doc;
    doc["event"] = "info";
    doc["device_id"] = rt.deviceId;
    doc["mac"] = rt.macStr;
    doc["name"] = cfg.name;
    doc["fw"] = FW_VERSION;
    doc["fw_variant"] = SPROUT_ENABLE_SENSORS ? "sensors" : "standard";
    doc["sensors_build"] = (bool)SPROUT_ENABLE_SENSORS;
    doc["hostname"] = String(rt.hostname) + ".local";
    doc["ip"] = rt.ipStr;
    doc["theme"] = themeToName(cfg.theme);
    doc["character"] = characterToName(cfg.character);
    doc["accessory"] = accessoryToName(cfg.accessory);
    doc["paired"] = isPaired();
    doc["pairing_active"] = rt.pairingActive;
    doc["visits_enabled"] = cfg.visitsEnabled;
    const char* busyReason = getVisitBusyReason(false);
    doc["busy"] = (busyReason[0] != '\0');
    doc["busy_reason"] = busyReason;
    doc["visit_state"] = visitStateToName(rt.visitState);
    String out;
    serializeJson(doc, out);
    return out;
}

String buildStatusJson() {
    unsigned long now = millis();
    JsonDocument doc;
    doc["event"] = "status";
    doc["device_id"] = rt.deviceId;
    doc["mac"] = rt.macStr;
    doc["name"] = cfg.name;
    doc["fw"] = FW_VERSION;
    doc["fw_variant"] = SPROUT_ENABLE_SENSORS ? "sensors" : "standard";
    doc["sensors_build"] = (bool)SPROUT_ENABLE_SENSORS;
    doc["paired"] = isPaired();
    doc["paired_host"] = cfg.pairedHost;
    doc["pairing_active"] = rt.pairingActive;
    doc["visits_enabled"] = cfg.visitsEnabled;
    doc["auto_visits"] = cfg.autoVisits;
    const char* busyReason = getVisitBusyReason(false);
    doc["busy"] = (busyReason[0] != '\0');
    doc["busy_reason"] = busyReason;
    doc["visit_state"] = visitStateToName(rt.visitState);
    doc["peer_id"] = rt.peerId;
    doc["peer_name"] = rt.peerName;
    doc["peer_theme"] = themeToName(rt.peerTheme);
    doc["peer_character"] = characterToName(rt.peerCharacter);
    doc["peer_acc"] = accessoryToName(rt.peerAcc);
    uint32_t visitRemSec = 0;
    if (rt.visitState != VisitState::Home && isSpanActive(now, rt.visitStartMs, rt.visitDurMs)) {
        visitRemSec = (uint32_t)((rt.visitDurMs - (now - rt.visitStartMs)) / 1000UL);
    }
    doc["visit_rem_sec"] = visitRemSec;
    JsonArray peersArr = doc["peers"].to<JsonArray>();
    for (uint8_t i = 0; i < rt.peerCount; i++) {
        const PeerInfo& p = rt.peers[i];
        JsonObject po = peersArr.add<JsonObject>();
        po["id"] = p.id;
        po["name"] = p.name;
        po["ip"] = p.ip;
        po["fw"] = p.fw;
        po["theme"] = themeToName(p.theme);
        po["character"] = characterToName(p.character);
        po["acc"] = accessoryToName(p.acc);
        po["visits_enabled"] = p.visitsEnabled;
        po["busy"] = p.busy;
        po["busy_reason"] = p.busyReason;
        po["paired"] = p.paired;
    }

    doc["mode"] = modeToStr(cfg.mode);
    doc["theme"] = themeToName(cfg.theme);
    doc["character"] = characterToName(cfg.character);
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
    doc["friendship_level"] = friendshipLevel(cfg.pats);
    doc["bday_month"] = cfg.bdayMonth;
    doc["bday_day"] = cfg.bdayDay;
    doc["double_tap_action"] = cfg.doubleTapAction;
    doc["long_press_action"] = cfg.longPressAction;
    doc["cpu_pct"] = rt.cpuPct;
    doc["ram_pct"] = rt.ramPct;
    doc["gpu_pct"] = rt.gpuPct;
    doc["game_quiet"] = rt.gameQuiet;
    doc["game_name"] = rt.gameName;
    doc["event_label"] = rt.eventLabel;
    doc["event_days"] = rt.eventDays;
    doc["wifi"] = rt.wifiConnected;
    doc["wifi_rssi"] = rt.wifiConnected ? WiFi.RSSI() : 0;
    doc["wifi_channel"] = rt.wifiConnected ? WiFi.channel() : 0;
    doc["wifi_tx_power"] = wifiTxPowerToName(cfg.wifiTxPower);
    doc["uptime_sec"] = (uint32_t)(now / 1000UL);
    doc["ssid"] = cfg.wifiSsid;
    doc["ip"] = rt.ipStr;
    doc["hostname"] = String(rt.hostname) + ".local";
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
    doc["year"] = rt.year;
    bool bubbleActive = (rt.bubbleText[0] != '\0') && isSpanActive(now, rt.bubbleStartMs, rt.bubbleDurMs);
    doc["bubble_active"] = bubbleActive;
    doc["bubble_kind"] = bubbleKindToName(rt.bubbleKind);
    doc["bubble_text"] = bubbleActive ? rt.bubbleText : "";
    doc["happy"] = isSpanActive(now, rt.happyStartMs, rt.happyDurMs);
    doc["confetti"] = isSpanActive(now, rt.confettiStartMs, rt.confettiDurMs);
    bool treatActive = isSpanActive(now, rt.treatStartMs, rt.treatDurMs);
    doc["treats"] = cfg.treats;
    doc["treat_active"] = treatActive;
    doc["treat_kind"] = treatActive ? rt.treatKind : 0;
    doc["treat_elapsed_ms"] = treatActive ? (uint32_t)(now - rt.treatStartMs) : 0;
    doc["timer_running"] = rt.timerRunning;
    doc["timer_paused"] = rt.timerPaused;
    doc["timer_rem"] = rt.timerRemSec;
    doc["timer_total"] = rt.timerTotalSec;
    doc["timer_label"] = rt.timerLabel;
    doc["media_playing"] = rt.mediaPlaying;
    doc["media_title"] = rt.mediaTitle;
    doc["media_artist"] = rt.mediaArtist;
    doc["on_air"] = rt.onAir;
    doc["on_air_app"] = rt.onAirApp;
    doc["buzzer_mode"] = buzzerModeToName(cfg.buzzerMode);
    doc["buzzer_style"] = buzzerStyleToName(cfg.buzzerStyle);
    doc["buzzer_quiet"] = cfg.buzzerQuiet;
    doc["buzzer_muted"] = cfg.buzzerMuted;
    doc["buzzer_hourly"] = cfg.buzzerHourly;
    doc["imu_present"] = rt.imuPresent;
    doc["imu_addr"] = rt.imuAddr;
    doc["imu_who"] = rt.imuWhoAmI;
    doc["imu_enabled"] = cfg.imuEnabled;
    doc["imu_shake_react"] = cfg.imuShakeReact;
    doc["imu_flip_sleep"] = cfg.imuFlipSleep;
    doc["imu_auto_rotate"] = cfg.imuAutoRotate;
    doc["imu_invert_tilt"] = cfg.imuInvertTilt;
    doc["imu_roll_toy"] = cfg.imuRollToy;
    doc["imu_knock_react"] = cfg.imuKnockReact;
    doc["imu_calibrated"] = cfg.imuCalibrated;
    doc["imu_full_basis"] = cfg.imuHasFullBasis;
    doc["imu_tilt_x"] = (int)roundf(rt.imuTiltX * 100.0f);
    doc["imu_tilt_y"] = (int)roundf(rt.imuTiltY * 100.0f);
    doc["imu_upright"] = (int)roundf(rt.imuUprightDot * 100.0f);
    doc["imu_shakes"] = rt.imuShakes;
    doc["imu_knocks"] = rt.imuKnocks;
    doc["dizzy"] = isSpanActive(now, rt.dizzyStartMs, rt.dizzyDurMs);
    doc["snowglobe"] = isSpanActive(now, rt.snowglobeStartMs, rt.snowglobeDurMs);
    doc["tumbling"] = isSpanActive(now, rt.tumbleStartMs, rt.tumbleDurMs);
    doc["tumble_dir"] = rt.tumbleDir;
    doc["curious"] = isSpanActive(now, rt.curiousStartMs, rt.curiousDurMs);
    doc["toy_active"] = rt.toyActive;
    doc["toy_x"] = (int)roundf(rt.toyX);
    doc["imu_cal_step"] = rt.imuCalStep;
    doc["imu_cal_pct"] = rt.imuCalPct;
    doc["imu_cal_steady"] = rt.imuCalSteady;
    doc["event_seq"] = rt.eventSeq;
    doc["last_event"] = rt.lastEvent;
    doc["frame_us"] = rt.lastFrameUs;
    doc["free_heap"] = ESP.getFreeHeap();

    String out;
    serializeJson(doc, out);
    return out;
}

void clearVisitState() {
    rt.visitState = VisitState::Home;
    rt.visitStartMs = 0;
    rt.visitDurMs = 0;
    rt.peerId[0] = '\0';
    rt.peerName[0] = '\0';
    rt.peerIp[0] = '\0';
    rt.peerCharacter = CharacterId::Sprout;
    rt.visitSharedPats = 0;
    rt.lastVisitEndMs = millis();
    net.updateMdnsTxt();
}

void scheduleNextAutoVisit() {
    unsigned long span = AUTO_VISIT_MAX_MS - AUTO_VISIT_MIN_MS;
    unsigned long offset = (span > 0) ? (esp_random() % span) : 0;
    rt.nextAutoVisitMs = millis() + AUTO_VISIT_MIN_MS + offset;
}

void endCurrentVisit(bool notifyPeer, bool emitSerial = true) {
    if (rt.visitState == VisitState::Home) return;
    bool wasAway = (rt.visitState == VisitState::Away);
    char savedPeerName[20];
    strncpy(savedPeerName, rt.peerName, sizeof(savedPeerName) - 1);
    savedPeerName[sizeof(savedPeerName) - 1] = '\0';
    char savedPeerIp[20];
    strncpy(savedPeerIp, rt.peerIp, sizeof(savedPeerIp) - 1);
    savedPeerIp[sizeof(savedPeerIp) - 1] = '\0';
    uint16_t savedSharedPats = rt.visitSharedPats;

    if (notifyPeer && savedPeerIp[0] != '\0') {
        JsonDocument body;
        body["from_id"] = rt.deviceId;
        body["from_name"] = cfg.name;
        body["shared_pats"] = savedSharedPats;
        String payload, reply;
        serializeJson(body, payload);
        if (net.postPeerJson(savedPeerIp, "/api/visit/leave", payload, &reply) && wasAway) {
            JsonDocument rep;
            if (deserializeJson(rep, reply) == DeserializationError::Ok) {
                int bonus = min(25, max(0, rep["shared_pats"] | 0));
                if (bonus > 0) {
                    cfg.pats += (uint32_t)bonus;
                    prefs.begin("sprout", false);
                    prefs.putUInt("pats", cfg.pats);
                    prefs.end();
                }
            }
        }
    }

    clearVisitState();
    scheduleNextAutoVisit();

    char msg[64];
    if (wasAway) {
        snprintf(msg, sizeof(msg), "Back from %s's!", savedPeerName[0] ? savedPeerName : "friend");
        renderer.triggerHearts(78, 134, 4);
    } else {
        snprintf(msg, sizeof(msg), "Bye %s!", savedPeerName[0] ? savedPeerName : "friend");
    }
    showBubble(msg, BubbleKind::Love, 4500UL);
    recordEvent("visit_end", emitSerial);
}

bool startVisitToPeer(const char* targetId, const char* targetIp, const char* targetName, uint32_t durSec, String& errOut, bool emitSerial = true, bool isAuto = false) {
    if (!cfg.visitsEnabled) {
        errOut = "visits_disabled";
        return false;
    }
    if (!rt.wifiConnected) {
        errOut = "wifi_offline";
        return false;
    }
    const char* selfBusy = getVisitBusyReason(isAuto);
    if (selfBusy[0] != '\0') {
        errOut = String("self_") + selfBusy;
        return false;
    }
    if (!targetIp || targetIp[0] == '\0') {
        errOut = "missing_peer_ip";
        return false;
    }

    uint32_t clampedDur = constrain(durSec, 30, 600);
    JsonDocument body;
    body["from_id"] = rt.deviceId;
    body["from_name"] = cfg.name;
    body["from_theme"] = themeToName(cfg.theme);
    body["from_character"] = characterToName(cfg.character);
    body["from_acc"] = accessoryToName(cfg.accessory);
    body["duration_sec"] = clampedDur;
    body["auto"] = isAuto;
    String payload, reply;
    serializeJson(body, payload);

    if (!net.postPeerJson(targetIp, "/api/visit/arrive", payload, &reply)) {
        JsonDocument errDoc;
        if (reply.length() > 0 && deserializeJson(errDoc, reply) == DeserializationError::Ok) {
            const char* peerReason = errDoc["busy_reason"] | "";
            const char* peerErr = errDoc["error"] | "";
            if (peerReason[0] != '\0') {
                errOut = String("peer_") + peerReason;
                return false;
            }
            if (peerErr[0] != '\0') {
                errOut = peerErr;
                return false;
            }
        }
        errOut = "peer_rejected_or_unreachable";
        return false;
    }

    char cleanName[20] = "";
    sanitizeText(targetName, cleanName, sizeof(cleanName), "friend");
    JsonDocument rep;
    if (deserializeJson(rep, reply) == DeserializationError::Ok) {
        const char* rName = rep["host_name"] | "";
        if (rName[0] != '\0') sanitizeText(rName, cleanName, sizeof(cleanName), "friend");
        const char* rId = rep["host_id"] | "";
        if (rId[0] != '\0') targetId = rId;
        const char* rTheme = rep["host_theme"] | "";
        if (rTheme[0] != '\0') rt.peerTheme = themeFromName(rTheme);
        rt.peerCharacter = characterFromName(rep["host_character"] | "sprout");
        const char* rAcc = rep["host_acc"] | "";
        if (rAcc[0] != '\0') rt.peerAcc = accessoryFromName(rAcc);
    }

    rt.visitState = VisitState::Away;
    rt.visitStartMs = millis();
    rt.visitDurMs = (unsigned long)clampedDur * 1000UL;
    strncpy(rt.peerId, targetId ? targetId : "", sizeof(rt.peerId) - 1);
    rt.peerId[sizeof(rt.peerId) - 1] = '\0';
    strncpy(rt.peerName, cleanName, sizeof(rt.peerName) - 1);
    rt.peerName[sizeof(rt.peerName) - 1] = '\0';
    strncpy(rt.peerIp, targetIp, sizeof(rt.peerIp) - 1);
    rt.peerIp[sizeof(rt.peerIp) - 1] = '\0';
    rt.visitSharedPats = 0;

    char msg[64];
    snprintf(msg, sizeof(msg), "Visiting %s!", rt.peerName);
    showBubble(msg, BubbleKind::Love, 3800UL);
    net.updateMdnsTxt();
    recordEvent("visit_start", emitSerial);
    return true;
}

void triggerResetPairing(bool announceEvent, bool emitSerial = true) {
    if (rt.visitState != VisitState::Home) {
        endCurrentVisit(true, emitSerial);
    }
    cfg.pairToken[0] = '\0';
    cfg.pairedHost[0] = '\0';
    rt.pairingActive = false;
    rt.pairPin[0] = '\0';
    rt.pairDurMs = 0;
    rt.pairFailCount = 0;
    rt.pairRequestHost[0] = '\0';
    savePairingPrefs();
    showBubble("Pairing reset!", BubbleKind::Note, 4500UL);
    net.updateMdnsTxt();
    if (announceEvent) {
        recordEvent("pairing_reset", emitSerial);
    }
}

void triggerPetReaction(bool fromTouch) {
    if (fromTouch && rt.visitState == VisitState::Away) {
        endCurrentVisit(true);
        return;
    }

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
    if (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) {
        renderer.triggerHearts(120, 188, visuallySleeping ? 2 : 5);
    } else if (visuallySleeping) {
        renderer.triggerHearts(178, 152, 2);
    } else if (rt.visitState == VisitState::Hosting) {
        renderer.triggerHearts(56, 134, 3);
        renderer.triggerHearts(126, 148, 3);
        rt.visitSharedPats++;
        if (rt.peerIp[0] != '\0') {
            JsonDocument pbody;
            pbody["from_id"] = rt.deviceId;
            pbody["from_name"] = cfg.name;
            String ppayload;
            serializeJson(pbody, ppayload);
            net.postPeerJson(rt.peerIp, "/api/visit/pat", ppayload);
        }
    } else {
        renderer.triggerHearts(78, 134, 5);
    }

    if (fromTouch) {
        playSoundCue(SoundCue::Pat);
        recordEvent("touch_tap");
    } else {
        playSoundCue(SoundCue::Pat);
    }
}

bool isScheduledSleepTime() {
    if (!rt.timeValid) return false;
    uint16_t curMin = rt.hour * 60 + rt.minute;
    if (cfg.sleepMin > cfg.wakeMin) {
        return (curMin >= cfg.sleepMin || curMin < cfg.wakeMin);
    } else {
        return (curMin >= cfg.sleepMin && curMin < cfg.wakeMin);
    }
}

void saveQuickPrefs(bool modeChanged, bool themeChanged, bool accChanged, bool charChanged = false) {
    if (!modeChanged && !themeChanged && !accChanged && !charChanged) return;
    prefs.begin("sprout", false);
    if (modeChanged) prefs.putUChar("mode", (uint8_t)cfg.mode);
    if (themeChanged) prefs.putUChar("theme", (uint8_t)cfg.theme);
    if (accChanged) prefs.putUChar("acc", (uint8_t)cfg.accessory);
    if (charChanged) prefs.putUChar("char", (uint8_t)cfg.character);
    prefs.end();
    if (themeChanged || accChanged || charChanged) {
        net.updateMdnsTxt();
        if (rt.visitState == VisitState::Away && rt.peerIp[0] != '\0') {
            JsonDocument rbody;
            rbody["from_id"] = rt.deviceId;
            rbody["from_name"] = cfg.name;
            rbody["from_theme"] = themeToName(cfg.theme);
            rbody["from_character"] = characterToName(cfg.character);
            rbody["from_acc"] = accessoryToName(cfg.accessory);
            String rpayload;
            serializeJson(rbody, rpayload);
            net.postPeerJson(rt.peerIp, "/api/visit/rename", rpayload);
        }
    }
}

void clearWakeAnimations() {
    rt.happyDurMs = 0;
    rt.treatDurMs = 0;
}

void updateSleepSchedule() {
    unsigned long now = millis();
    if (now - lastScheduleCheckMs < 5000UL) return;
    lastScheduleCheckMs = now;

    // Optional gentle top-of-the-hour retro watch pip
    if (rt.timeValid && cfg.buzzerHourly && rt.minute == 0) {
        int32_t hourKey = (int32_t)rt.year * 100000 + (int32_t)rt.month * 1000 + (int32_t)rt.day * 32 + rt.hour;
        if (hourKey != rt.lastHourlyChimeKey) {
            rt.lastHourlyChimeKey = hourKey;
            playSoundCue(SoundCue::Hourly);
        }
    }

    if (!cfg.autoSleep || !rt.timeValid) return;

    bool schedSleep = isScheduledSleepTime();
    if (!rt.scheduleInitialized) {
        rt.scheduleInitialized = true;
        rt.lastScheduledSleep = schedSleep;
        if (!rt.manualSleepOverride && rt.sleeping != schedSleep) {
            rt.sleeping = schedSleep;
            if (schedSleep) {
                rt.moodOverride = MoodOverride::Auto;
                rt.timeOverride = TimeOverride::Auto;
                clearWakeAnimations();
            }
            applyBacklight();
        }
        return;
    }
    if (schedSleep != rt.lastScheduledSleep) {
        rt.lastScheduledSleep = schedSleep;
        rt.manualSleepOverride = false;
        rt.sleeping = schedSleep;
        if (schedSleep) {
            rt.moodOverride = MoodOverride::Auto;
            rt.timeOverride = TimeOverride::Auto;
            clearWakeAnimations();
        }
        applyBacklight();
    } else if (!rt.manualSleepOverride && rt.sleeping != schedSleep) {
        rt.sleeping = schedSleep;
        if (schedSleep) {
            clearWakeAnimations();
        }
        applyBacklight();
    }
}

// --- 6-Digit PIN Pairing Handler ---
String handlePairAction(const String& action, const String& rawBody, int& httpStatus, bool fromUsb = false) {
    unsigned long now = millis();
    JsonDocument doc;
    if (rawBody.length() > 0) {
        deserializeJson(doc, rawBody);
    }

    if (action == "start") {
        if (isPaired()) {
            httpStatus = 409;
            return "{\"ok\":false,\"code\":\"already_paired\",\"error\":\"Cube is already paired. Unpair first.\"}";
        }
        if (rt.pairLockUntilMs > 0 && (long)(rt.pairLockUntilMs - now) > 0) {
            httpStatus = 429;
            return "{\"ok\":false,\"code\":\"locked\",\"error\":\"Too many attempts. Please wait 30 seconds.\"}";
        }
        uint32_t pinNum = esp_random() % 1000000UL;
        snprintf(rt.pairPin, sizeof(rt.pairPin), "%06lu", (unsigned long)pinNum);
        sanitizeText(doc["host"] | "", rt.pairRequestHost, sizeof(rt.pairRequestHost), "");
        rt.pairingActive = true;
        rt.pairStartMs = now;
        rt.pairDurMs = PAIR_WINDOW_MS;
        rt.pairFailCount = 0;
        applyBacklight();
        if (rt.visitState != VisitState::Home) {
            endCurrentVisit(true, !fromUsb);
        }
        net.updateMdnsTxt();

        httpStatus = 200;
        JsonDocument rep;
        rep["ok"] = true;
        rep["device_id"] = rt.deviceId;
        rep["hostname"] = String(rt.hostname) + ".local";
        rep["name"] = cfg.name;
        rep["expires_in"] = (uint32_t)(PAIR_WINDOW_MS / 1000UL);
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (action == "confirm") {
        if (isPaired()) {
            httpStatus = 409;
            return "{\"ok\":false,\"code\":\"already_paired\",\"error\":\"Cube is already paired.\"}";
        }
        if (rt.pairLockUntilMs > 0 && (long)(rt.pairLockUntilMs - now) > 0) {
            httpStatus = 429;
            return "{\"ok\":false,\"code\":\"locked\",\"error\":\"Too many attempts. Wait 30 seconds.\"}";
        }
        if (!rt.pairingActive || !isSpanActive(now, rt.pairStartMs, rt.pairDurMs)) {
            rt.pairingActive = false;
            rt.pairPin[0] = '\0';
            httpStatus = 400;
            return "{\"ok\":false,\"code\":\"expired\",\"error\":\"Pairing session expired. Start again.\"}";
        }
        const char* submittedPin = doc["pin"] | "";
        char cleanPin[12] = "";
        int pj = 0;
        for (int i = 0; submittedPin[i] != '\0' && pj < 10; i++) {
            if (submittedPin[i] >= '0' && submittedPin[i] <= '9') {
                cleanPin[pj++] = submittedPin[i];
            }
        }
        cleanPin[pj] = '\0';

        if (!secureStrEq(rt.pairPin, cleanPin)) {
            rt.pairFailCount++;
            if (rt.pairFailCount >= 5) {
                rt.pairLockUntilMs = now + PAIR_LOCK_MS;
                rt.pairingActive = false;
                rt.pairPin[0] = '\0';
                httpStatus = 429;
                return "{\"ok\":false,\"code\":\"locked\",\"error\":\"Too many wrong PINs. Locked for 30s.\"}";
            }
            httpStatus = 401;
            JsonDocument rep;
            rep["ok"] = false;
            rep["code"] = "bad_pin";
            rep["attempts_left"] = (int)(5 - rt.pairFailCount);
            rep["error"] = "Incorrect PIN. Check the cube screen.";
            String out;
            serializeJson(rep, out);
            return out;
        }

        // Generate 32-hex-char cryptographic random token
        snprintf(cfg.pairToken, sizeof(cfg.pairToken), "%08lx%08lx%08lx%08lx",
                 (unsigned long)esp_random(), (unsigned long)esp_random(),
                 (unsigned long)esp_random(), (unsigned long)esp_random());
        const char* hostIn = doc["host"] | rt.pairRequestHost;
        sanitizeText(hostIn, cfg.pairedHost, sizeof(cfg.pairedHost), "PC");
        savePairingPrefs();

        rt.pairingActive = false;
        rt.pairPin[0] = '\0';
        rt.pairDurMs = 0;
        rt.pairFailCount = 0;
        applyBacklight();
        renderer.triggerHearts(78, 134, 6);
        char msg[64];
        snprintf(msg, sizeof(msg), "Paired with %.20s!", cfg.pairedHost);
        showBubble(msg, BubbleKind::Love, 5000UL);
        net.updateMdnsTxt();
        recordEvent("paired", !fromUsb);

        httpStatus = 200;
        JsonDocument rep;
        rep["ok"] = true;
        rep["device_id"] = rt.deviceId;
        rep["token"] = cfg.pairToken;
        rep["hostname"] = String(rt.hostname) + ".local";
        rep["name"] = cfg.name;
        rep["ip"] = rt.ipStr;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (action == "cancel") {
        rt.pairingActive = false;
        rt.pairPin[0] = '\0';
        rt.pairDurMs = 0;
        applyBacklight();
        net.updateMdnsTxt();
        httpStatus = 200;
        return "{\"ok\":true}";
    }

    httpStatus = 400;
    return "{\"ok\":false,\"error\":\"unknown_pair_action\"}";
}

// --- Cube-to-Cube Visit & Social Handler (visual only) ---
String handleVisitAction(const String& action, const String& rawBody, const String& remoteIp, int& httpStatus) {
    unsigned long now = millis();
    JsonDocument doc;
    if (deserializeJson(doc, rawBody) != DeserializationError::Ok) {
        httpStatus = 400;
        return "{\"ok\":false,\"error\":\"invalid_json\"}";
    }

    if (action == "arrive") {
        if (!cfg.visitsEnabled) {
            httpStatus = 403;
            return "{\"ok\":false,\"error\":\"visits_disabled\"}";
        }
        bool isAuto = doc["auto"] | false;
        const char* busyReason = getVisitBusyReason(isAuto);
        if (busyReason[0] != '\0') {
            httpStatus = 409;
            JsonDocument rep;
            rep["ok"] = false;
            rep["error"] = "busy";
            rep["busy_reason"] = busyReason;
            String out;
            serializeJson(rep, out);
            return out;
        }
        const char* fromId = doc["from_id"] | "";
        char fromName[20] = "";
        sanitizeText(doc["from_name"] | "Friend", fromName, sizeof(fromName), "Friend");
        uint32_t durSec = constrain(doc["duration_sec"] | 180, 30, 600);

        rt.visitState = VisitState::Hosting;
        rt.visitStartMs = now;
        rt.visitDurMs = (unsigned long)durSec * 1000UL;
        strncpy(rt.peerId, fromId, sizeof(rt.peerId) - 1);
        rt.peerId[sizeof(rt.peerId) - 1] = '\0';
        strncpy(rt.peerName, fromName, sizeof(rt.peerName) - 1);
        rt.peerName[sizeof(rt.peerName) - 1] = '\0';
        strncpy(rt.peerIp, remoteIp.c_str(), sizeof(rt.peerIp) - 1);
        rt.peerIp[sizeof(rt.peerIp) - 1] = '\0';
        rt.peerTheme = themeFromName(doc["from_theme"] | "classic");
        rt.peerCharacter = characterFromName(doc["from_character"] | "sprout");
        rt.peerAcc = accessoryFromName(doc["from_acc"] | "none");
        rt.visitSharedPats = 0;

        renderer.triggerHearts(126, 148, 5);
        char msg[64];
        snprintf(msg, sizeof(msg), "%s stopped by!", rt.peerName);
        showBubble(msg, BubbleKind::Love, 5000UL);
        playSoundCue(SoundCue::Visit);
        net.updateMdnsTxt();
        recordEvent("visit_arrived");

        httpStatus = 200;
        JsonDocument rep;
        rep["ok"] = true;
        rep["host_id"] = rt.deviceId;
        rep["host_name"] = cfg.name;
        rep["host_theme"] = themeToName(cfg.theme);
        rep["host_character"] = characterToName(cfg.character);
        rep["host_acc"] = accessoryToName(cfg.accessory);
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (action == "leave") {
        const char* fromId = doc["from_id"] | "";
        uint16_t sharedPats = rt.visitSharedPats;
        if (rt.visitState == VisitState::Hosting) {
            if (fromId[0] == '\0' || strcmp(rt.peerId, fromId) == 0) {
                char savedName[20];
                strncpy(savedName, rt.peerName, sizeof(savedName) - 1);
                savedName[sizeof(savedName) - 1] = '\0';
                clearVisitState();
                scheduleNextAutoVisit();
                char msg[64];
                snprintf(msg, sizeof(msg), "Bye %s!", savedName[0] ? savedName : "friend");
                showBubble(msg, BubbleKind::Love, 4000UL);
                recordEvent("visit_end");
            }
        } else if (rt.visitState == VisitState::Away) {
            if (fromId[0] == '\0' || strcmp(rt.peerId, fromId) == 0) {
                int bonus = min(25, max(0, doc["shared_pats"] | 0));
                if (bonus > 0) {
                    cfg.pats += (uint32_t)bonus;
                    prefs.begin("sprout", false);
                    prefs.putUInt("pats", cfg.pats);
                    prefs.end();
                }
                char savedName[20];
                strncpy(savedName, rt.peerName, sizeof(savedName) - 1);
                savedName[sizeof(savedName) - 1] = '\0';
                clearVisitState();
                scheduleNextAutoVisit();
                char msg[64];
                snprintf(msg, sizeof(msg), "Back from %s's!", savedName[0] ? savedName : "friend");
                showBubble(msg, BubbleKind::Love, 4500UL);
                renderer.triggerHearts(78, 134, 4);
                recordEvent("visit_end");
            }
        }
        httpStatus = 200;
        JsonDocument rep;
        rep["ok"] = true;
        rep["shared_pats"] = sharedPats;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (action == "pat") {
        const char* fromId = doc["from_id"] | "";
        if (rt.visitState == VisitState::Away &&
            (fromId[0] == '\0' || strcmp(rt.peerId, fromId) == 0) &&
            (now - lastVisitPatRxMs >= 1500UL)) {
            lastVisitPatRxMs = now;
            cfg.pats++;
            if (cfg.pats % 5 == 0) {
                prefs.begin("sprout", false);
                prefs.putUInt("pats", cfg.pats);
                prefs.end();
            }
            rt.visitSharedPats++;
            recordEvent("visit_pat");
        }
        httpStatus = 200;
        return "{\"ok\":true}";
    }

    if (action == "social") {
        if (!cfg.visitsEnabled) {
            httpStatus = 403;
            return "{\"ok\":false,\"error\":\"visits_disabled\"}";
        }
        if (rt.sleeping || rt.alertKind != AlertKind::None || rt.pairingActive) {
            httpStatus = 409;
            return "{\"ok\":false,\"error\":\"busy\"}";
        }
        if (lastSocialRxMs > 0 && (now - lastSocialRxMs < 10000UL)) {
            httpStatus = 429;
            return "{\"ok\":false,\"error\":\"cooldown\"}";
        }
        lastSocialRxMs = now;

        char fromName[20] = "";
        sanitizeText(doc["from_name"] | "Friend", fromName, sizeof(fromName), "Friend");
        const char* kind = doc["kind"] | "wave";
        char extraText[48] = "";
        sanitizeText(doc["text"] | "", extraText, sizeof(extraText), "");

        if (strcasecmp(kind, "treat") == 0) {
            cfg.treats++;
            prefs.begin("sprout", false);
            prefs.putUInt("treats", cfg.treats);
            prefs.end();
            uint8_t treatCount = 5;
            rt.treatKind = (uint8_t)(((cfg.treats - 1) % treatCount) + 1);
            rt.treatStartMs = now;
            rt.treatDurMs = (rt.treatKind == 5) ? ((cfg.character == CharacterId::Dog || cfg.character == CharacterId::Kitty) ? 9500UL : 9000UL) : 8500UL;
            rt.happyStartMs = now;
            rt.happyDurMs = 4500UL;
            renderer.triggerHearts((cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 120 : 78,
                                   (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 188 : 134, 6);
            char msg[80];
            if (cfg.character == CharacterId::Bunny) snprintf(msg, sizeof(msg), "%s sent a carrot!", fromName);
            else if (cfg.character == CharacterId::Raccoon) snprintf(msg, sizeof(msg), "%s sent a cookie!", fromName);
            else if (cfg.character == CharacterId::Dog) snprintf(msg, sizeof(msg), "%s sent a bone!", fromName);
            else if (cfg.character == CharacterId::Kitty) snprintf(msg, sizeof(msg), "%s sent a fish treat!", fromName);
            else snprintf(msg, sizeof(msg), "%s sent a berry!", fromName);
            showBubble(msg, BubbleKind::Love, 5000UL);
        } else if (strcasecmp(kind, "hug") == 0) {
            rt.happyStartMs = now;
            rt.happyDurMs = 4500UL;
            renderer.triggerHearts((cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 120 : 78,
                                   (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 188 : 134, 8);
            char msg[80];
            snprintf(msg, sizeof(msg), "%s sent a big hug!", fromName);
            showBubble(msg, BubbleKind::Love, 5500UL);
        } else if (strcasecmp(kind, "sparkles") == 0) {
            rt.confettiStartMs = now;
            rt.confettiDurMs = 6000UL;
            rt.happyStartMs = now;
            rt.happyDurMs = 4500UL;
            renderer.triggerHearts((cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 120 : 78,
                                   (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 188 : 134, 6);
            char msg[80];
            snprintf(msg, sizeof(msg), "%s sent sparkles!", fromName);
            showBubble(msg, BubbleKind::Love, 5500UL);
        } else if (strcasecmp(kind, "boop") == 0) {
            rt.happyStartMs = now;
            rt.happyDurMs = 3200UL;
            renderer.triggerHearts((cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 120 : 78,
                                   (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 188 : 134, 4);
            char msg[80];
            snprintf(msg, sizeof(msg), "%s booped your nose!", fromName);
            showBubble(msg, BubbleKind::Love, 4500UL);
        } else {
            rt.happyStartMs = now;
            rt.happyDurMs = 3500UL;
            renderer.triggerHearts((cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 120 : 78,
                                   (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 188 : 134, 4);
            char msg[96];
            if (extraText[0] != '\0') {
                snprintf(msg, sizeof(msg), "%s: %s", fromName, extraText);
            } else {
                snprintf(msg, sizeof(msg), "%s says hi!", fromName);
            }
            showBubble(msg, BubbleKind::Love, 5500UL);
        }
        playSoundCue(SoundCue::Visit);
        recordEvent("visit_social");
        httpStatus = 200;
        return "{\"ok\":true}";
    }

    if (action == "rename") {
        const char* fromId = doc["from_id"] | "";
        if (rt.visitState != VisitState::Home &&
            (fromId[0] == '\0' || strcmp(rt.peerId, fromId) == 0)) {
            char newName[20] = "";
            sanitizeText(doc["from_name"] | "", newName, sizeof(newName), "");
            if (newName[0] != '\0') {
                strncpy(rt.peerName, newName, sizeof(rt.peerName) - 1);
                rt.peerName[sizeof(rt.peerName) - 1] = '\0';
            }
            if (doc["from_theme"].is<const char*>()) {
                rt.peerTheme = themeFromName(doc["from_theme"].as<const char*>());
            }
            if (doc["from_character"].is<const char*>()) {
                rt.peerCharacter = characterFromName(doc["from_character"].as<const char*>());
            }
            if (doc["from_acc"].is<const char*>()) {
                rt.peerAcc = accessoryFromName(doc["from_acc"].as<const char*>());
            }
        }
        httpStatus = 200;
        return "{\"ok\":true}";
    }

    httpStatus = 400;
    return "{\"ok\":false,\"error\":\"unknown_visit_action\"}";
}

// --- Unified JSON Command Processor (USB Serial & Wi-Fi HTTP) ---
String handleCommandJson(const String& raw, const char* transportName, const String& authToken, int& httpStatus) {
    httpStatus = 200;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, raw);
    if (err) {
        httpStatus = 400;
        return "{\"event\":\"error\",\"message\":\"invalid_json\"}";
    }

    const char* cmd = doc["cmd"] | "";

    // Public unauthenticated commands
    if (strcmp(cmd, "ping") == 0) {
        JsonDocument rep;
        rep["event"] = "pong";
        rep["device_id"] = rt.deviceId;
        rep["mac"] = rt.macStr;
        rep["name"] = cfg.name;
        rep["fw"] = FW_VERSION;
        rep["fw_variant"] = SPROUT_ENABLE_SENSORS ? "sensors" : "standard";
        rep["sensors_build"] = (bool)SPROUT_ENABLE_SENSORS;
        rep["theme"] = themeToName(cfg.theme);
        rep["character"] = characterToName(cfg.character);
        rep["accessory"] = accessoryToName(cfg.accessory);
        rep["wifi"] = rt.wifiConnected;
        rep["ip"] = rt.ipStr;
        rep["hostname"] = String(rt.hostname) + ".local";
        rep["paired"] = isPaired();
        rep["visits_enabled"] = cfg.visitsEnabled;
        rep["transport"] = transportName;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "get_info") == 0) {
        return buildPublicInfoJson();
    }

    bool fromUsb = (strcmp(transportName, "usb") == 0);
    if (strcmp(cmd, "pair_start") == 0) {
        return handlePairAction("start", raw, httpStatus, fromUsb);
    }
    if (strcmp(cmd, "pair_confirm") == 0) {
        return handlePairAction("confirm", raw, httpStatus, fromUsb);
    }
    if (strcmp(cmd, "pair_cancel") == 0) {
        return handlePairAction("cancel", raw, httpStatus, fromUsb);
    }

    if (strcmp(cmd, "usb_reset_pairing") == 0) {
        if (!fromUsb) {
            httpStatus = 403;
            return "{\"event\":\"error\",\"code\":\"usb_only\",\"message\":\"Physical USB required to reset pairing.\"}";
        }
        triggerResetPairing(true, false);
        JsonDocument rep;
        rep["ok"] = true;
        rep["event"] = "usb_reset_result";
        rep["device_id"] = rt.deviceId;
        rep["paired"] = false;
        String out;
        serializeJson(rep, out);
        return out;
    }

    // Auth gate for all remaining commands
    String effectiveToken = authToken;
    if (effectiveToken.length() == 0 && doc["token"].is<const char*>()) {
        effectiveToken = doc["token"].as<const char*>();
        effectiveToken.trim();
    }
    if (!verifyToken(effectiveToken)) {
        httpStatus = 401;
        JsonDocument rep;
        rep["event"] = "error";
        rep["code"] = isPaired() ? "unauthorized" : "unpaired";
        rep["device_id"] = rt.deviceId;
        rep["paired"] = isPaired();
        String out;
        serializeJson(rep, out);
        return out;
    }

    // Authenticated commands
    rt.lastPcActivityMs = millis();
    if (strcmp(cmd, "unpair") == 0) {
        triggerResetPairing(true, !fromUsb);
        JsonDocument rep;
        rep["ok"] = true;
        rep["event"] = "unpair_result";
        rep["device_id"] = rt.deviceId;
        rep["paired"] = false;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "get_status") == 0) {
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_visits") == 0) {
        bool changed = false;
        if (doc["visits_enabled"].is<bool>()) {
            bool nv = doc["visits_enabled"].as<bool>();
            if (nv != cfg.visitsEnabled) {
                cfg.visitsEnabled = nv;
                changed = true;
            }
            if (!cfg.visitsEnabled && rt.visitState != VisitState::Home) {
                endCurrentVisit(true);
            }
        }
        if (doc["auto_visits"].is<bool>()) {
            bool na = doc["auto_visits"].as<bool>();
            if (na != cfg.autoVisits) {
                cfg.autoVisits = na;
                changed = true;
            }
            if (cfg.autoVisits) scheduleNextAutoVisit();
        }
        if (changed) {
            saveVisitPrefs();
            net.updateMdnsTxt();
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_wifi_tx_power") == 0) {
        WifiTxPower nextPwr = wifiTxPowerFromName(doc["tx_power"] | "max");
        if (nextPwr != cfg.wifiTxPower) {
            cfg.wifiTxPower = nextPwr;
            prefs.begin("sprout", false);
            prefs.putUChar("wtx", (uint8_t)cfg.wifiTxPower);
            prefs.end();
        }
        net.applyRadioTuning();
        return buildStatusJson();
    }

    if (strcmp(cmd, "get_peers") == 0) {
        net.requestPeerDiscovery();
        return buildStatusJson();
    }

    if (strcmp(cmd, "visit_send") == 0) {
        const char* tid = doc["target_id"] | "";
        const char* tip = doc["target_ip"] | "";
        const char* tname = doc["target_name"] | "Friend";
        uint32_t durSec = doc["duration_sec"] | 180;
        String errMsg;
        bool ok = startVisitToPeer(tid, tip, tname, durSec, errMsg, !fromUsb);
        if (!ok) {
            httpStatus = 409;
            JsonDocument rep;
            rep["ok"] = false;
            rep["event"] = "error";
            rep["error"] = errMsg;
            String out;
            serializeJson(rep, out);
            return out;
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "visit_recall") == 0) {
        if (rt.visitState != VisitState::Home) {
            endCurrentVisit(true, !fromUsb);
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "visit_social") == 0) {
        const char* tip = doc["target_ip"] | "";
        const char* kind = doc["kind"] | "wave";
        char extra[48] = "";
        sanitizeText(doc["text"] | "", extra, sizeof(extra), "");
        JsonDocument body;
        body["from_id"] = rt.deviceId;
        body["from_name"] = cfg.name;
        body["kind"] = kind;
        if (extra[0] != '\0') body["text"] = extra;
        String payload;
        serializeJson(body, payload);
        bool ok = net.postPeerJson(tip, "/api/visit/social", payload);
        if (!ok) {
            httpStatus = 409;
            return "{\"ok\":false,\"event\":\"error\",\"error\":\"peer_unreachable\"}";
        }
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

    if (strcmp(cmd, "give_treat") == 0) {
        unsigned long now = millis();
        rt.sleeping = false;
        rt.manualSleepOverride = true;
        applyBacklight();
        cfg.treats++;
        prefs.begin("sprout", false);
        prefs.putUInt("treats", cfg.treats);
        prefs.end();
        uint8_t treatCount = 5;
        rt.treatKind = (uint8_t)(((cfg.treats - 1) % treatCount) + 1);
        rt.treatStartMs = now;
        rt.treatDurMs = (rt.treatKind == 5) ? ((cfg.character == CharacterId::Dog || cfg.character == CharacterId::Kitty) ? 9500UL : 9000UL) : 8500UL;
        rt.happyStartMs = now;
        rt.happyDurMs = 4500UL;
        renderer.triggerHearts((cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 120 : 78,
                               (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 188 : 134, 6);
        const char* msg = "Yum! Berry magic!";
        if (cfg.character == CharacterId::Bunny) msg = "Crunch! Carrot magic!";
        else if (cfg.character == CharacterId::Raccoon) msg = "Yum! Cookie magic!";
        else if (cfg.character == CharacterId::Dog) msg = "Arf! Bone treat magic!";
        else if (cfg.character == CharacterId::Kitty) msg = "Mew! Fishy treat magic!";
        if (rt.treatKind == 2) {
            if (cfg.character == CharacterId::Bunny) msg = "A mini Bunny hopped in!";
            else if (cfg.character == CharacterId::Raccoon) msg = "A mini Raccoon appeared!";
            else if (cfg.character == CharacterId::Dog) msg = "A mini Pup trotted in!";
            else if (cfg.character == CharacterId::Kitty) msg = "A mini Kitten padded in!";
            else msg = "A mini Sprout appeared!";
        }
        else if (rt.treatKind == 3) {
            if (cfg.character == CharacterId::Dog) msg = "Rainbow bone magic!";
            else if (cfg.character == CharacterId::Kitty) msg = "Rainbow fishy magic!";
            else msg = "Rainbow treat magic!";
        }
        else if (rt.treatKind == 4) {
            if (cfg.character == CharacterId::Dog) msg = "Puppy zoomies! Woof!";
            else if (cfg.character == CharacterId::Kitty) msg = "3 AM Kitty zoomies! Mew!";
            else msg = "Sugar zoomies! Hehe!";
        }
        else if (rt.treatKind == 5) {
            if (cfg.character == CharacterId::Bunny) msg = "Carrot avalanche! Hehe!";
            else if (cfg.character == CharacterId::Raccoon) msg = "Trashcan jackpot! Apple core!";
            else if (cfg.character == CharacterId::Dog) msg = "Fetch time! Tennis ball!";
            else if (cfg.character == CharacterId::Kitty) msg = "Yarn ball chase! Purr!";
            else msg = "Fairy ring magic! Glowy!";
        }
        showBubble(msg, BubbleKind::Love, 3500UL);
        playSoundCue(SoundCue::Treat);
        return buildStatusJson();
    }

    if (strcmp(cmd, "sing") == 0) {
        unsigned long now = millis();
        rt.sleeping = false;
        rt.manualSleepOverride = true;
        applyBacklight();
        rt.happyStartMs = now;
        rt.happyDurMs = 3400UL;
        renderer.triggerHearts((cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 120 : 78,
                               (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions) ? 188 : 134, 5);
        const char* smsg = "La la la~ Happy chirp!";
        if (cfg.bdayMonth > 0 && cfg.bdayMonth == rt.month && cfg.bdayDay == rt.day) smsg = "Happy Birthday to you!";
        else if (cfg.character == CharacterId::Dog) smsg = "Arf-arf! Happy song!";
        else if (cfg.character == CharacterId::Kitty) smsg = "Mew~ purr-purr~!";
        else if (cfg.character == CharacterId::Bunny) smsg = "Hop-hop! Happy tune!";
        else if (cfg.character == CharacterId::Raccoon) smsg = "Chitter-chirp! Hehe!";
        showBubble(smsg, BubbleKind::Love, 3200UL);
        playSoundCue(SoundCue::Sing);
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_buzzer") == 0) {
#if SPROUT_ENABLE_SENSORS
        if (doc["mode"].is<const char*>()) {
            cfg.buzzerMode = buzzerModeFromName(doc["mode"].as<const char*>());
        }
        if (doc["style"].is<const char*>()) {
            cfg.buzzerStyle = buzzerStyleFromName(doc["style"].as<const char*>());
        }
        if (doc["quiet"].is<bool>()) {
            cfg.buzzerQuiet = doc["quiet"].as<bool>();
        }
        if (doc["muted"].is<bool>()) {
            cfg.buzzerMuted = doc["muted"].as<bool>();
        }
        if (doc["hourly"].is<bool>()) {
            cfg.buzzerHourly = doc["hourly"].as<bool>();
        }
        saveSensorPrefs();
        if (cfg.buzzerMode == BuzzerMode::Off || cfg.buzzerMuted) {
            buzzer.stop();
        }
#endif
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_buzzer_muted") == 0) {
#if SPROUT_ENABLE_SENSORS
        if (doc["muted"].is<bool>()) {
            cfg.buzzerMuted = doc["muted"].as<bool>();
            if (!cfg.buzzerMuted && cfg.buzzerMode == BuzzerMode::Off) {
                cfg.buzzerMode = BuzzerMode::Passive;
            }
            saveSensorPrefs();
            if (cfg.buzzerMuted) {
                buzzer.stop();
            } else {
                buzzer.play(SoundId::Tick, cfg, rt, true);
            }
        }
#endif
        return buildStatusJson();
    }

    if (strcmp(cmd, "test_buzzer") == 0) {
#if SPROUT_ENABLE_SENSORS
        const char* kind = doc["sound"] | "pat";
        SoundId sid = SoundId::Pat;
        if (strcasecmp(kind, "treat") == 0) sid = SoundId::Treat;
        else if (strcasecmp(kind, "timer") == 0) sid = SoundId::TimerDone;
        else if (strcasecmp(kind, "dizzy") == 0) sid = SoundId::Dizzy;
        else if (strcasecmp(kind, "visit") == 0) sid = SoundId::Visit;
        else if (strcasecmp(kind, "alert") == 0) sid = SoundId::Alert;
        else if (strcasecmp(kind, "boot") == 0) sid = SoundId::Boot;
        else if (strcasecmp(kind, "knock") == 0) sid = SoundId::Knock;
        else if (strcasecmp(kind, "tumble") == 0) sid = SoundId::Tumble;
        else if (strcasecmp(kind, "toy") == 0) sid = SoundId::ToyCatch;
        else if (strcasecmp(kind, "giggle") == 0) sid = SoundId::Giggle;
        else if (strcasecmp(kind, "sing") == 0) sid = SoundId::Sing;
        else if (strcasecmp(kind, "hourly") == 0) sid = SoundId::Hourly;
        else if (strcasecmp(kind, "sleep") == 0) sid = SoundId::Sleep;
        else if (strcasecmp(kind, "wake") == 0) sid = SoundId::Wake;
        if (cfg.buzzerMode == BuzzerMode::Off) {
            SproutConfig tmpCfg = cfg;
            tmpCfg.buzzerMode = BuzzerMode::Passive;
            buzzer.play(sid, tmpCfg, rt, true);
        } else {
            buzzer.play(sid, cfg, rt, true);
        }
#endif
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_imu") == 0) {
#if SPROUT_ENABLE_SENSORS
        if (doc["enabled"].is<bool>()) cfg.imuEnabled = doc["enabled"].as<bool>();
        if (doc["shake_react"].is<bool>()) cfg.imuShakeReact = doc["shake_react"].as<bool>();
        if (doc["flip_sleep"].is<bool>()) cfg.imuFlipSleep = doc["flip_sleep"].as<bool>();
        if (doc["auto_rotate"].is<bool>()) cfg.imuAutoRotate = doc["auto_rotate"].as<bool>();
        if (doc["invert_tilt"].is<bool>()) cfg.imuInvertTilt = doc["invert_tilt"].as<bool>();
        if (doc["roll_toy"].is<bool>()) cfg.imuRollToy = doc["roll_toy"].as<bool>();
        if (doc["knock_react"].is<bool>()) cfg.imuKnockReact = doc["knock_react"].as<bool>();
        if (!cfg.imuEnabled) {
            rt.imuTiltX = 0.0f;
            rt.imuTiltY = 0.0f;
            rt.imuUprightDot = 1.0f;
            rt.toyActive = false;
        }
        if (!cfg.imuRollToy) {
            rt.toyActive = false;
        }
        saveSensorPrefs();
#endif
        return buildStatusJson();
    }

    if (strcmp(cmd, "imu_calibrate") == 0) {
        bool ok = false;
#if SPROUT_ENABLE_SENSORS
        ok = imu.calibrateUpright(cfg, rt);
        if (ok) {
            saveSensorPrefs();
            buzzer.play(SoundId::Tick, cfg, rt, true);
        }
#endif
        JsonDocument rep;
        rep["ok"] = ok;
        rep["event"] = "imu_calibrate";
        rep["sensors_build"] = (bool)SPROUT_ENABLE_SENSORS;
        rep["imu_present"] = rt.imuPresent;
        rep["imu_calibrated"] = cfg.imuCalibrated;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "imu_cal_start") == 0) {
        bool ok = false;
#if SPROUT_ENABLE_SENSORS
        ok = imu.startGuidedCalibration(cfg, rt);
        if (ok) {
            rt.toyActive = false;
            applyBacklight();
            buzzer.play(SoundId::Tick, cfg, rt, true);
        }
#endif
        JsonDocument rep;
        rep["ok"] = ok;
        rep["event"] = "imu_cal_state";
        rep["sensors_build"] = (bool)SPROUT_ENABLE_SENSORS;
        rep["imu_present"] = rt.imuPresent;
        rep["step"] = rt.imuCalStep;
        rep["pct"] = rt.imuCalPct;
        rep["steady"] = rt.imuCalSteady;
        rep["tilt_x"] = (int)roundf(rt.imuTiltX * 100.0f);
        rep["tilt_y"] = (int)roundf(rt.imuTiltY * 100.0f);
        rep["upright"] = (int)roundf(rt.imuUprightDot * 100.0f);
        rep["calibrated"] = cfg.imuCalibrated;
        rep["full_basis"] = cfg.imuHasFullBasis;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "imu_cal_poll") == 0) {
        JsonDocument rep;
        rep["ok"] = (bool)SPROUT_ENABLE_SENSORS && rt.imuPresent;
        rep["event"] = "imu_cal_state";
        rep["sensors_build"] = (bool)SPROUT_ENABLE_SENSORS;
        rep["imu_present"] = rt.imuPresent;
        rep["step"] = rt.imuCalStep;
        rep["pct"] = rt.imuCalPct;
        rep["steady"] = rt.imuCalSteady;
        rep["tilt_x"] = (int)roundf(rt.imuTiltX * 100.0f);
        rep["tilt_y"] = (int)roundf(rt.imuTiltY * 100.0f);
        rep["upright"] = (int)roundf(rt.imuUprightDot * 100.0f);
        rep["calibrated"] = cfg.imuCalibrated;
        rep["full_basis"] = cfg.imuHasFullBasis;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "imu_cal_cancel") == 0) {
#if SPROUT_ENABLE_SENSORS
        imu.cancelGuidedCalibration(rt);
        applyBacklight();
#endif
        JsonDocument rep;
        rep["ok"] = true;
        rep["event"] = "imu_cal_state";
        rep["sensors_build"] = (bool)SPROUT_ENABLE_SENSORS;
        rep["imu_present"] = rt.imuPresent;
        rep["step"] = rt.imuCalStep;
        rep["pct"] = rt.imuCalPct;
        rep["steady"] = rt.imuCalSteady;
        rep["calibrated"] = cfg.imuCalibrated;
        rep["full_basis"] = cfg.imuHasFullBasis;
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "set_mode") == 0) {
        const char* m = doc["mode"] | "pet";
        ScreenMode nextMode = ScreenMode::Pet;
        if (strcasecmp(m, "clock") == 0) nextMode = ScreenMode::Clock;
        else if (strcasecmp(m, "potions") == 0) nextMode = ScreenMode::Potions;
        if (nextMode != cfg.mode) {
            cfg.mode = nextMode;
            saveQuickPrefs(true, false, false);
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_name") == 0) {
        char clean[20] = "";
        sanitizeText(doc["name"] | "Sprout", clean, sizeof(clean), "Sprout");
        strncpy(cfg.name, clean, sizeof(cfg.name) - 1);
        cfg.name[sizeof(cfg.name) - 1] = '\0';
        saveConfig();
        net.updateMdnsTxt();
        if (rt.visitState != VisitState::Home && rt.peerIp[0] != '\0') {
            JsonDocument rbody;
            rbody["from_id"] = rt.deviceId;
            rbody["from_name"] = cfg.name;
            String rpayload;
            serializeJson(rbody, rpayload);
            net.postPeerJson(rt.peerIp, "/api/visit/rename", rpayload);
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_birthday") == 0) {
        uint8_t nextMo = constrain(doc["month"] | 0, 0, 12);
        uint8_t nextDy = constrain(doc["day"] | 0, 0, 31);
        if (nextMo == 0 || nextDy == 0) {
            nextMo = 0;
            nextDy = 0;
        }
        if (nextMo != cfg.bdayMonth || nextDy != cfg.bdayDay) {
            cfg.bdayMonth = nextMo;
            cfg.bdayDay = nextDy;
            prefs.begin("sprout", false);
            prefs.putUChar("bmo", cfg.bdayMonth);
            prefs.putUChar("bdy", cfg.bdayDay);
            prefs.end();
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_gestures") == 0) {
        uint8_t nextDt = constrain(doc["double_tap"] | 0, 0, 4);
        uint8_t nextLp = constrain(doc["long_press"] | 0, 0, 2);
        if (nextDt != cfg.doubleTapAction || nextLp != cfg.longPressAction) {
            cfg.doubleTapAction = nextDt;
            cfg.longPressAction = nextLp;
            prefs.begin("sprout", false);
            prefs.putUChar("dtact", cfg.doubleTapAction);
            prefs.putUChar("lpact", cfg.longPressAction);
            prefs.end();
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "pc_stats") == 0) {
        if (doc["cpu"].is<int>()) rt.cpuPct = (int8_t)constrain(doc["cpu"].as<int>(), 0, 100);
        if (doc["ram"].is<int>()) rt.ramPct = (int8_t)constrain(doc["ram"].as<int>(), 0, 100);
        if (doc["gpu"].is<int>()) rt.gpuPct = (int8_t)constrain(doc["gpu"].as<int>(), -1, 100);
        if (doc["game_quiet"].is<bool>()) rt.gameQuiet = doc["game_quiet"].as<bool>();
        if (doc["game_name"].is<const char*>()) {
            const char* gn = doc["game_name"].as<const char*>();
            strncpy(rt.gameName, gn, sizeof(rt.gameName) - 1);
            rt.gameName[sizeof(rt.gameName) - 1] = '\0';
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_countdown") == 0) {
        const char* lbl = doc["label"] | "";
        strncpy(rt.eventLabel, lbl, sizeof(rt.eventLabel) - 1);
        rt.eventLabel[sizeof(rt.eventLabel) - 1] = '\0';
        rt.eventDays = (int16_t)constrain(doc["days"] | -1, -1, 9999);
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_theme") == 0) {
        ThemeId nextTheme = themeFromName(doc["theme"] | "classic");
        if (nextTheme != cfg.theme) {
            cfg.theme = nextTheme;
            saveQuickPrefs(false, true, false);
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_character") == 0) {
        CharacterId nextChar = characterFromName(doc["character"] | "sprout");
        if (nextChar != cfg.character) {
            cfg.character = nextChar;
            rt.treatDurMs = 0;
            rt.treatKind = 0;
            saveQuickPrefs(false, false, false, true);
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_mood") == 0) {
        rt.moodOverride = moodFromName(doc["mood"] | "auto");
        if (rt.moodOverride == MoodOverride::Happy) {
            rt.happyStartMs = millis();
            rt.happyDurMs = 4000UL;
            bool centered = (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions);
            renderer.triggerHearts(centered ? 120 : 78, centered ? 188 : 140, 4);
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_time_preview") == 0) {
        rt.timeOverride = timeOverrideFromName(doc["time_preview"] | "auto");
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_accessory") == 0) {
        AccessoryPref nextAcc = accessoryFromName(doc["accessory"] | "seasonal");
        if (nextAcc == AccessoryPref::Crown && cfg.pats < 100) {
            return buildStatusJson();
        }
        if (nextAcc != cfg.accessory) {
            cfg.accessory = nextAcc;
            saveQuickPrefs(false, false, true);
        }
        return buildStatusJson();
    }

    if (strcmp(cmd, "apply_outfit") == 0) {
        bool modeChanged = false, themeChanged = false, accChanged = false, charChanged = false;
        if (doc["mode"].is<const char*>()) {
            const char* m = doc["mode"].as<const char*>();
            ScreenMode nextMode = ScreenMode::Pet;
            if (strcasecmp(m, "clock") == 0) nextMode = ScreenMode::Clock;
            else if (strcasecmp(m, "potions") == 0) nextMode = ScreenMode::Potions;
            if (nextMode != cfg.mode) {
                cfg.mode = nextMode;
                modeChanged = true;
            }
        }
        if (doc["theme"].is<const char*>()) {
            ThemeId nextTheme = themeFromName(doc["theme"].as<const char*>());
            if (nextTheme != cfg.theme) {
                cfg.theme = nextTheme;
                themeChanged = true;
            }
        }
        if (doc["accessory"].is<const char*>()) {
            AccessoryPref nextAcc = accessoryFromName(doc["accessory"].as<const char*>());
            if (!(nextAcc == AccessoryPref::Crown && cfg.pats < 100) && nextAcc != cfg.accessory) {
                cfg.accessory = nextAcc;
                accChanged = true;
            }
        }
        if (doc["character"].is<const char*>()) {
            CharacterId nextChar = characterFromName(doc["character"].as<const char*>());
            if (nextChar != cfg.character) {
                cfg.character = nextChar;
                rt.treatDurMs = 0;
                rt.treatKind = 0;
                charChanged = true;
            }
        }
        saveQuickPrefs(modeChanged, themeChanged, accChanged, charChanged);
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
            rt.sleeping = false;
            rt.manualSleepOverride = true;
            applyBacklight();
            playSoundCue(SoundCue::TimerStart);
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

    if (strcmp(cmd, "on_air") == 0) {
        rt.onAir = doc["active"] | false;
        const char* app = doc["app"] | "";
        strncpy(rt.onAirApp, app, sizeof(rt.onAirApp) - 1);
        rt.onAirApp[sizeof(rt.onAirApp) - 1] = '\0';
        return buildStatusJson();
    }

    if (strcmp(cmd, "set_sleep") == 0) {
        bool target = doc["sleeping"] | (!rt.sleeping);
        rt.sleeping = target;
        rt.imuFlipSleeping = false;
        if (target) {
            rt.moodOverride = MoodOverride::Auto;
            clearWakeAnimations();
        }
        rt.manualSleepOverride = true;
        applyBacklight();
        playSoundCue(target ? SoundCue::Sleep : SoundCue::Wake);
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
            playSoundCue(SoundCue::Bubble);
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
            AlertKind nextAlert = alertFromName(doc["alert"].as<const char*>());
#if SPROUT_ENABLE_SENSORS
            if (nextAlert != AlertKind::None && nextAlert != lastChirpAlert &&
                (nextAlert == AlertKind::Tornado || nextAlert == AlertKind::Storm)) {
                playSoundCue(SoundCue::Alert);
            }
            lastChirpAlert = nextAlert;
#endif
            rt.alertKind = nextAlert;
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

    if (strcmp(cmd, "wifi_scan") == 0) {
        struct ScannedNet {
            char ssid[34];
            int32_t rssi;
            bool secure;
        };
        ScannedNet nets[12];
        int netCount = 0;

        net.setBgPaused(true);
        int found = WiFi.scanNetworks(false, false, false, 180);
        for (int i = 0; i < found; i++) {
            String s = WiFi.SSID(i);
            s.trim();
            if (s.length() == 0) continue;
            int32_t rssi = WiFi.RSSI(i);
            bool secure = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);

            int dupIdx = -1;
            for (int k = 0; k < netCount; k++) {
                if (strcmp(nets[k].ssid, s.c_str()) == 0) {
                    dupIdx = k;
                    break;
                }
            }
            if (dupIdx >= 0) {
                if (rssi > nets[dupIdx].rssi) {
                    nets[dupIdx].rssi = rssi;
                    nets[dupIdx].secure = secure;
                }
            } else if (netCount < 12) {
                sanitizeText(s.c_str(), nets[netCount].ssid, sizeof(nets[netCount].ssid), "");
                if (nets[netCount].ssid[0] != '\0') {
                    nets[netCount].rssi = rssi;
                    nets[netCount].secure = secure;
                    netCount++;
                }
            } else {
                // Replace weakest entry if this one is stronger
                int minIdx = 0;
                for (int k = 1; k < netCount; k++) {
                    if (nets[k].rssi < nets[minIdx].rssi) minIdx = k;
                }
                if (rssi > nets[minIdx].rssi) {
                    sanitizeText(s.c_str(), nets[minIdx].ssid, sizeof(nets[minIdx].ssid), "");
                    nets[minIdx].rssi = rssi;
                    nets[minIdx].secure = secure;
                }
            }
        }
        WiFi.scanDelete();
        net.setBgPaused(false);

        // Sort descending by RSSI
        for (int i = 0; i < netCount - 1; i++) {
            for (int j = i + 1; j < netCount; j++) {
                if (nets[j].rssi > nets[i].rssi) {
                    ScannedNet tmp = nets[i];
                    nets[i] = nets[j];
                    nets[j] = tmp;
                }
            }
        }

        JsonDocument rep;
        rep["event"] = "wifi_scan";
        rep["ok"] = true;
        rep["source"] = "cube";
        JsonArray arr = rep["networks"].to<JsonArray>();
        for (int i = 0; i < netCount; i++) {
            JsonObject no = arr.add<JsonObject>();
            no["ssid"] = nets[i].ssid;
            no["rssi"] = nets[i].rssi;
            no["secure"] = nets[i].secure;
            no["band_24"] = true;
        }
        String out;
        serializeJson(rep, out);
        return out;
    }

    if (strcmp(cmd, "wifi_setup") == 0) {
        const char* ssid = doc["ssid"] | "";
        const char* pass = doc["password"] | "";
        strncpy(cfg.wifiSsid, ssid, sizeof(cfg.wifiSsid) - 1);
        cfg.wifiSsid[sizeof(cfg.wifiSsid) - 1] = '\0';
        strncpy(cfg.wifiPass, pass, sizeof(cfg.wifiPass) - 1);
        cfg.wifiPass[sizeof(cfg.wifiPass) - 1] = '\0';
        saveConfig();

        net.setBgPaused(true);
        bool ok = net.connectWifi(cfg.wifiSsid, cfg.wifiPass, true);
        net.setBgPaused(false);
        if (ok && cfg.hasLocation) {
            net.requestWeatherFetch();
        }
        JsonDocument rep;
        rep["event"] = "wifi_result";
        rep["connected"] = ok;
        rep["device_id"] = rt.deviceId;
        rep["ip"] = rt.ipStr;
        rep["hostname"] = String(rt.hostname) + ".local";
        rep["ssid"] = cfg.wifiSsid;
        String out;
        serializeJson(rep, out);
        return out;
    }

    httpStatus = 400;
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
                    int dummyStatus = 200;
                    String reply = handleCommandJson(serialLineBuf, "usb", "", dummyStatus);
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

void toggleQuickFocusTimer() {
    if (rt.timerRunning) {
        rt.timerRunning = false;
        rt.timerPaused = false;
        rt.timerRemSec = 0;
    } else {
        strncpy(rt.timerLabel, "Focus", sizeof(rt.timerLabel) - 1);
        rt.timerLabel[sizeof(rt.timerLabel) - 1] = '\0';
        rt.timerTotalSec = 1500;
        rt.timerRemSec = 1500;
        rt.timerRunning = true;
        rt.timerPaused = false;
        rt.timerLastTickMs = millis();
        rt.sleeping = false;
        rt.manualSleepOverride = true;
        applyBacklight();
    }
}

void tryVisitRandomNeighbor(bool isAuto = false) {
    if (rt.visitState != VisitState::Home) {
        if (!isAuto) endCurrentVisit(true);
        return;
    }
    bool busyNow = isAuto ? isCubeBusyForAutoVisit() : isCubeBusyForVisit();
    if (!rt.wifiConnected || !cfg.visitsEnabled || busyNow) return;
    if (rt.peerCount == 0) {
        net.requestPeerDiscovery();
        return;
    }
    int eligible[SproutRuntime::MAX_PEERS];
    int n = 0;
    for (uint8_t i = 0; i < rt.peerCount; i++) {
        if (rt.peers[i].visitsEnabled && !rt.peers[i].busy && rt.peers[i].ip[0] != '\0') {
            eligible[n++] = i;
        }
    }
    if (n == 0) return;
    const PeerInfo& p = rt.peers[eligible[esp_random() % n]];
    String err;
    startVisitToPeer(p.id, p.ip, p.name, 150, err, true, isAuto);
}

void handleTouch() {
    TouchEvent ev = touchBtn.update();
    rt.unpairHoldPct = touchBtn.holdResetProgress();

    if (ev == TouchEvent::ExtraLongPress) {
        rt.unpairHoldPct = 0;
        triggerResetPairing(true);
        return;
    }
    if (ev == TouchEvent::SingleTap) {
        triggerPetReaction(true);
    } else if (ev == TouchEvent::DoubleTap) {
        if (cfg.doubleTapAction == 0) {
            if (cfg.mode == ScreenMode::Pet) cfg.mode = ScreenMode::Clock;
            else if (cfg.mode == ScreenMode::Clock) cfg.mode = ScreenMode::Potions;
            else cfg.mode = ScreenMode::Pet;
            saveConfig();
        } else if (cfg.doubleTapAction == 1) {
            cfg.mode = (cfg.mode == ScreenMode::Pet) ? ScreenMode::Clock : ScreenMode::Pet;
            saveConfig();
        } else if (cfg.doubleTapAction == 2) {
            toggleQuickFocusTimer();
        } else if (cfg.doubleTapAction == 4) {
            tryVisitRandomNeighbor();
        } else {
            triggerPetReaction(true);
            return;
        }
        playSoundCue(SoundCue::Tick);
        recordEvent("touch_double");
    } else if (ev == TouchEvent::LongPress) {
        if (cfg.longPressAction == 1) {
            toggleQuickFocusTimer();
            playSoundCue(SoundCue::TimerStart);
        } else if (cfg.longPressAction == 2) {
            cfg.mode = (cfg.mode == ScreenMode::Potions) ? ScreenMode::Pet : ScreenMode::Potions;
            saveConfig();
            playSoundCue(SoundCue::Tick);
        } else {
            rt.sleeping = !rt.sleeping;
            rt.imuFlipSleeping = false;
            if (rt.sleeping) {
                rt.moodOverride = MoodOverride::Auto;
                clearWakeAnimations();
            }
            rt.manualSleepOverride = true;
            applyBacklight();
            playSoundCue(rt.sleeping ? SoundCue::Sleep : SoundCue::Wake);
        }
        recordEvent("touch_hold");
    }
}

#if SPROUT_ENABLE_SENSORS
unsigned long lastToyStepMs = 0;

void updateRollingMeadowToy() {
    unsigned long now = millis();
    bool canPlay = cfg.imuEnabled && cfg.imuRollToy && rt.imuPresent &&
                   !rt.sleeping && cfg.mode == ScreenMode::Pet &&
                   rt.visitState == VisitState::Home &&
                   rt.imuCalStep == 0 && !rt.pairingActive &&
                   !isSpanActive(now, rt.tumbleStartMs, rt.tumbleDurMs) &&
                   !isSpanActive(now, rt.treatStartMs, rt.treatDurMs) &&
                   !isSpanActive(now, rt.dizzyStartMs, rt.dizzyDurMs);

    if (!canPlay) {
        rt.toyActive = false;
        lastToyStepMs = now;
        return;
    }

    float dt = (lastToyStepMs == 0) ? 0.03f : (float)(now - lastToyStepMs) / 1000.0f;
    if (dt < 0.015f) return;
    if (dt > 0.07f) dt = 0.07f;
    lastToyStepMs = now;

    float tx = rt.imuTiltX;
    if (fabsf(tx) >= 0.37f) {
        rt.toyLastTiltMs = now;
        if (!rt.toyActive) {
            rt.toyActive = true;
            rt.toyBuddyX = constrain(78.0f + tx * 20.0f, 44.0f, 196.0f);
            rt.toyX = (tx > 0.0f) ? 168.0f : 44.0f;
            rt.toyVx = tx * 80.0f;
            rt.toyLastCatchMs = now - 1600UL;
        }
    }

    if (!rt.toyActive) return;

    // Roll toy with gravity + gentle meadow grass friction
    rt.toyVx += tx * 210.0f * dt;
    rt.toyVx *= 0.94f;
    rt.toyX += rt.toyVx * dt;
    if (rt.toyX < 18.0f) {
        rt.toyX = 18.0f;
        rt.toyVx = fabsf(rt.toyVx) * 0.55f + 16.0f;
    } else if (rt.toyX > 222.0f) {
        rt.toyX = 222.0f;
        rt.toyVx = -fabsf(rt.toyVx) * 0.55f - 16.0f;
    }

    // Buddy trots eagerly after the rolling toy
    float targetBuddyX = constrain(rt.toyX, 38.0f, 202.0f);
    float dx = targetBuddyX - rt.toyBuddyX;
    float maxStep = 72.0f * dt;
    if (dx > maxStep) dx = maxStep;
    else if (dx < -maxStep) dx = -maxStep;
    rt.toyBuddyX += dx;

    // Catch check for hearts + joyful chirp + playful boop launch
    if (fabsf(rt.toyX - rt.toyBuddyX) < 17.0f && (now - rt.toyLastCatchMs >= 2200UL)) {
        rt.toyLastCatchMs = now;
        rt.happyStartMs = now;
        rt.happyDurMs = 2200UL;
        renderer.triggerHearts((int)rt.toyBuddyX, 134, 4);
        playSoundCue(SoundCue::ToyCatch);
        float pushDir = (fabsf(tx) >= 0.25f) ? ((tx > 0.0f) ? 1.0f : -1.0f)
                                             : ((rt.toyBuddyX < 120.0f) ? 1.0f : -1.0f);
        rt.toyVx = pushDir * 115.0f;
        rt.toyX = constrain(rt.toyBuddyX + pushDir * 22.0f, 20.0f, 220.0f);
        if (!isSpanActive(now, rt.bubbleStartMs, rt.bubbleDurMs)) {
            const char* cmsg = "Got the berry!";
            if (cfg.character == CharacterId::Bunny) cmsg = "Caught the carrot!";
            else if (cfg.character == CharacterId::Raccoon) cmsg = "Got the cookie!";
            else if (cfg.character == CharacterId::Dog) cmsg = "Good catch! Woof!";
            else if (cfg.character == CharacterId::Kitty) cmsg = "Pounced the yarn! Mew!";
            showBubble(cmsg, BubbleKind::Love, 2200UL);
        }
    }

    // Quietly tuck the toy away once cube sits flat for ~3.6 seconds
    if (fabsf(tx) < 0.25f && (now - rt.toyLastTiltMs > 3600UL)) {
        rt.toyActive = false;
    }
}

void handleImu() {
    uint8_t nextRot = cfg.rotation;
    ImuEvent ev = imu.update(cfg, rt, nextRot);
    updateRollingMeadowToy();
    if (ev == ImuEvent::None) return;

    unsigned long now = millis();
    if (ev == ImuEvent::CalStepDone) {
        buzzer.play(SoundId::Tick, cfg, rt, true);
    } else if (ev == ImuEvent::CalAllDone) {
        saveSensorPrefs();
        applyBacklight();
        buzzer.play(SoundId::Treat, cfg, rt, true);
        renderer.triggerHearts(120, 128, 5);
        recordEvent("imu_calibrated");
    } else if (ev == ImuEvent::Shake) {
        if (rt.sleeping) return;
        rt.dizzyStartMs = now;
        rt.dizzyDurMs = 3600UL;
        rt.snowglobeStartMs = now;
        rt.snowglobeDurMs = 5200UL;
        rt.happyStartMs = now;
        rt.happyDurMs = 2600UL;
        rt.toyActive = false;
        bool centered = (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions);
        renderer.triggerHearts(centered ? 120 : 78, centered ? 188 : 134, 4);
        const char* msg = ((rt.imuShakes % 2) == 1) ? "Wheee! Snowglobe!" : "Sparkle swirl!";
        if (cfg.character == CharacterId::Dog) msg = "Shake-shake! Woof!";
        else if (cfg.character == CharacterId::Kitty) msg = "Whoa! Sparkly paws!";
        else if (cfg.character == CharacterId::Bunny) msg = "Whoa! Snowglobe hop!";
        else if (cfg.character == CharacterId::Raccoon) msg = "Whoa! Sparkle storm!";
        showBubble(msg, BubbleKind::Love, 3400UL);
        playSoundCue(SoundCue::Dizzy);
        recordEvent("imu_shake");
    } else if (ev == ImuEvent::Knock) {
        rt.curiousStartMs = now;
        rt.curiousDurMs = 2800UL;
        if (rt.sleeping) {
            showBubble("Hmm? Zzz...", BubbleKind::Note, 2400UL);
            playSoundCue(SoundCue::Tick);
        } else {
            rt.happyStartMs = now;
            rt.happyDurMs = 2200UL;
            bool centered = (cfg.mode == ScreenMode::Clock || cfg.mode == ScreenMode::Potions);
            renderer.triggerHearts(centered ? 120 : 78, centered ? 188 : 134, 3);
            const char* msg = ((rt.imuKnocks % 2) == 1) ? "Knock knock! Who's there?" : "Hewwo? I heard a tap!";
            if (cfg.character == CharacterId::Dog) msg = "Arf? Who's at the door?";
            else if (cfg.character == CharacterId::Kitty) msg = "Mew? What was that tap?";
            else if (cfg.character == CharacterId::Bunny) msg = "Ears up! Who knocked?";
            else if (cfg.character == CharacterId::Raccoon) msg = "Tap tap? Got snacks?";
            showBubble(msg, BubbleKind::Love, 3000UL);
            playSoundCue(SoundCue::Knock);
        }
        recordEvent("imu_knock");
    } else if (ev == ImuEvent::TumbleLeft || ev == ImuEvent::TumbleRight) {
        if (rt.sleeping) return;
        rt.tumbleStartMs = now;
        rt.tumbleDurMs = 1450UL;
        rt.tumbleDir = (ev == ImuEvent::TumbleRight) ? 1 : -1;
        rt.happyStartMs = now;
        rt.happyDurMs = 2400UL;
        rt.toyActive = false;
        const char* msg = "Whoa! Roly-poly!";
        if (cfg.character == CharacterId::Dog) msg = "Barrel roll! Arf!";
        else if (cfg.character == CharacterId::Kitty) msg = "Acrobat kitty! Purr!";
        else if (cfg.character == CharacterId::Bunny) msg = "Binky tumble!";
        else if (cfg.character == CharacterId::Raccoon) msg = "Tumble roll! Hehe!";
        showBubble(msg, BubbleKind::Love, 2600UL);
        playSoundCue(SoundCue::Tumble);
        recordEvent("imu_tumble");
    } else if (ev == ImuEvent::FlipDown) {
        if (!rt.sleeping) {
            rt.sleeping = true;
            rt.imuFlipSleeping = true;
            rt.manualSleepOverride = true;
            rt.moodOverride = MoodOverride::Auto;
            rt.toyActive = false;
            clearWakeAnimations();
            applyBacklight();
            playSoundCue(SoundCue::Sleep);
            recordEvent("imu_flip_sleep");
        }
    } else if (ev == ImuEvent::FlipUp) {
        if (rt.sleeping && rt.imuFlipSleeping) {
            rt.sleeping = false;
            rt.imuFlipSleeping = false;
            rt.manualSleepOverride = isScheduledSleepTime() ? true : false;
            applyBacklight();
            showBubble("Peekaboo! Back up!", BubbleKind::Love, 3000UL);
            playSoundCue(SoundCue::Wake);
            recordEvent("imu_flip_wake");
        }
    } else if (ev == ImuEvent::AutoRotate) {
        nextRot = nextRot % 4;
        if (nextRot != cfg.rotation) {
            cfg.rotation = nextRot;
            tft.setRotation(cfg.rotation);
            prefs.begin("sprout", false);
            prefs.putUChar("rot", cfg.rotation);
            prefs.end();
            recordEvent("imu_rotate");
        }
    }
}
#endif

void updateVisitsAndPairing() {
    unsigned long now = millis();

    // Expire pairing PIN after 90s
    if (rt.pairingActive && !isSpanActive(now, rt.pairStartMs, rt.pairDurMs)) {
        rt.pairingActive = false;
        rt.pairPin[0] = '\0';
        rt.pairDurMs = 0;
        applyBacklight();
        net.updateMdnsTxt();
    }

    // Auto-clear stale PC-synced states (On Air, Game Quiet, Now Playing) if PC goes offline or sleeps
    if ((rt.onAir || rt.gameQuiet || rt.mediaPlaying) &&
        rt.lastPcActivityMs > 0 &&
        (now - rt.lastPcActivityMs >= PC_SYNC_STALE_MS)) {
        rt.onAir = false;
        rt.onAirApp[0] = '\0';
        rt.gameQuiet = false;
        rt.gameName[0] = '\0';
        rt.mediaPlaying = false;
        rt.mediaTitle[0] = '\0';
        rt.mediaArtist[0] = '\0';
    }

    // End active visit on timeout or urgent interrupts (On Air / Game Quiet do not cancel visits)
    if (rt.visitState != VisitState::Home) {
        bool interrupted = rt.sleeping || rt.timerRunning ||
                           (rt.alertKind != AlertKind::None) || rt.pairingActive;
        bool expired = !isSpanActive(now, rt.visitStartMs, rt.visitDurMs);
        if (interrupted || expired) {
            endCurrentVisit(true);
        }
    }

    // Keep mDNS TXT busy flag fresh every 5s when changed
    if (rt.wifiConnected && (now - lastMdnsSyncMs >= 5000UL)) {
        lastMdnsSyncMs = now;
        bool b = isCubeBusyForVisit();
        if (b != lastMdnsBusy) {
            lastMdnsBusy = b;
            net.updateMdnsTxt();
        }
    }

    // Occasional peer discovery & auto-visits (auto-visits wait until awake and calm)
    if (rt.wifiConnected && cfg.visitsEnabled && !isCubeBusyForVisit()) {
        if (now > 45000UL && (lastPeerScanMs == 0 || (now - lastPeerScanMs >= PEER_SCAN_INTERVAL_MS))) {
            lastPeerScanMs = now;
            net.requestPeerDiscovery();
        }
        if (cfg.autoVisits && !isCubeBusyForAutoVisit() &&
            rt.nextAutoVisitMs > 0 && (long)(now - rt.nextAutoVisitMs) >= 0) {
            scheduleNextAutoVisit();
            tryVisitRandomNeighbor(true);
        }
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
    initHardwareIdentity();
    scheduleNextAutoVisit();

    // 3. Init 240x240 ST7789 display
    tft.init();
    tft.setRotation(cfg.rotation);
    tft.fillScreen(TFT_BLACK);

    renderer.begin();

    // 4. Calibrate top capacitive touch button (GPIO 32)
    touchBtn.begin(TOUCH_PIN);
#if SPROUT_ENABLE_SENSORS
    buzzer.begin(BUZZER_PIN);
    imu.begin(cfg, rt, IMU_SDA_PIN, IMU_SCL_PIN);
#endif

    // 5. Render initial cozy frame & fade in backlight
    renderer.renderFrame(cfg, rt);
    applyBacklight();
    playSoundCue(SoundCue::Boot);

    // 6. Start async Wi-Fi / mDNS / HTTP server
    net.begin(
        &cfg,
        &rt,
        [](const String& body, const String& tok, int& status) {
            return handleCommandJson(body, "wifi", tok, status);
        },
        []() { return buildStatusJson(); },
        []() { return buildPublicInfoJson(); },
        [](const String& tok) { return verifyToken(tok); },
        [](const String& action, const String& body, int& status) {
            return handlePairAction(action, body, status);
        },
        [](const String& action, const String& body, const String& remoteIp, int& status) {
            return handleVisitAction(action, body, remoteIp, status);
        },
        []() { return isCubeBusyForVisit(); }
    );

    // Announce ready over USB Serial
    JsonDocument readyDoc;
    readyDoc["event"] = "ready";
    readyDoc["name"] = cfg.name;
    readyDoc["fw"] = FW_VERSION;
    readyDoc["fw_variant"] = SPROUT_ENABLE_SENSORS ? "sensors" : "standard";
    readyDoc["sensors_build"] = (bool)SPROUT_ENABLE_SENSORS;
    readyDoc["device_id"] = rt.deviceId;
    readyDoc["hostname"] = String(rt.hostname) + ".local";
    readyDoc["paired"] = isPaired();
    String readyOut;
    serializeJson(readyDoc, readyOut);
    Serial.println(readyOut);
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
            showBubble("Focus complete! Great job!", BubbleKind::Love, 9000UL);
            playSoundCue(SoundCue::TimerDone);
            recordEvent("timer_done");
        } else {
            rt.timerRemSec -= elapsed;
        }
    }
}

void midFrameService() {
    handleTouch();
#if SPROUT_ENABLE_SENSORS
    buzzer.update(cfg);
#endif
    net.pumpClient();
}

void loop() {
    processSerial();
    handleTouch();
#if SPROUT_ENABLE_SENSORS
    buzzer.update(cfg);
    handleImu();
#endif
    net.update();
    updateSleepSchedule();
    updateFocusTimer();
    updateVisitsAndPairing();

    unsigned long now = millis();
    if (now - lastFrameMs >= 55) { // ~18 FPS buttery cottagecore animation
        lastFrameMs = now;
        renderer.renderFrame(cfg, rt, midFrameService);
    }
}
