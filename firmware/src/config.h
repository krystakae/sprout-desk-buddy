#pragma once
#include <Arduino.h>

#ifndef TFT_PWER_PIN
#define TFT_PWER_PIN 21
#endif

#ifndef TFT_BL
#define TFT_BL 19
#endif

#ifndef TOUCH_PIN
#define TOUCH_PIN 32
#endif

#ifndef SPROUT_ENABLE_SENSORS
#define SPROUT_ENABLE_SENSORS 0
#endif

// Optional Maker Hardware Mods (compiled in only when SPROUT_ENABLE_SENSORS=1)
#ifndef BUZZER_PIN
#define BUZZER_PIN 25      // XH-32S Pin 10 (5th from bottom-left): Active/Passive Buzzer +
#endif

#ifndef IMU_SDA_PIN
#define IMU_SDA_PIN 27     // XH-32S Pin 12 (3rd from bottom-left): MPU-6050 I2C SDA
#endif

#ifndef IMU_SCL_PIN
#define IMU_SCL_PIN 22     // XH-32S Pin 36 (3rd from top-right):   MPU-6050 I2C SCL
#endif

#define FW_VERSION "1.4.1"
#define DEVICE_HOSTNAME "sprout"
#define SCREEN_W 240
#define SCREEN_H 240
#define BAND_H 48  // 240 / 48 = 5 horizontal strips (~23 KB RAM total)

// Backlight PWM config (active LOW on NM-TV-1.54: duty 0 = full bright, 255 = off)
#define BL_PWM_CHANNEL 0
#define BL_PWM_FREQ 5000
#define BL_PWM_RES 8

// Passive piezo LEDC channel (Timer 2, isolated from TFT_BL Channel 0 / Timer 0)
#define BUZZER_PWM_CHANNEL 4

enum class ScreenMode : uint8_t {
    Pet = 0,
    Clock = 1,
    Potions = 2
};

enum class ThemeId : uint8_t {
    Classic = 0,
    Sakura = 1,
    Sage = 2,
    Autumn = 3,
    Lavender = 4,
    Blueberry = 5
};

enum class CharacterId : uint8_t {
    Sprout = 0,
    Bunny = 1,
    Raccoon = 2,
    Dog = 3,
    Kitty = 4
};

enum class WeatherKind : uint8_t {
    Unknown = 0,
    Clear = 1,
    PartlyCloudy = 2,
    Cloudy = 3,
    Rain = 4,
    Snow = 5,
    Storm = 6
};

enum class MoodOverride : uint8_t {
    Auto = 0,
    Cozy = 1,
    Happy = 2,
    Sleepy = 3,
    Sunny = 4,
    Rainy = 5,
    Chilly = 6,
    Snowy = 7,
    Stormy = 8,
    Tornado = 9,
    Windy = 10,
    Dancing = 11,
    OnAir = 12
};

enum class AlertKind : uint8_t {
    None = 0,
    Windy = 1,
    Storm = 2,
    Tornado = 3
};

enum class TimeOverride : uint8_t {
    Auto = 0,
    Morning = 1,
    Day = 2,
    Sunset = 3,
    Night = 4
};

enum class AccessoryPref : uint8_t {
    Seasonal = 0,
    Daily = 1,
    None = 2,
    Flower = 3,
    Witch = 4,
    Bow = 5,
    Beanie = 6,
    Leaf = 7,
    Crown = 8,
    Frog = 9,
    Beret = 10,
    Halo = 11,
    Cowboy = 12
};

enum class BubbleKind : uint8_t {
    Note = 0,
    Hydrate = 1,
    Stretch = 2,
    Love = 3
};

enum class VisitState : uint8_t {
    Home = 0,
    Away = 1,
    Hosting = 2
};

enum class WifiTxPower : uint8_t {
    Max = 0,
    Balanced = 1,
    LowNoise = 2
};

enum class BuzzerMode : uint8_t {
    Off = 0,
    Active = 1,
    Passive = 2
};

enum class BuzzerStyle : uint8_t {
    Gentle = 0,
    Cozy = 1,
    Cheerful = 2
};

struct PeerInfo {
    char id[13] = "";
    char name[20] = "";
    char ip[20] = "";
    char fw[12] = "";
    ThemeId theme = ThemeId::Classic;
    CharacterId character = CharacterId::Sprout;
    AccessoryPref acc = AccessoryPref::None;
    bool visitsEnabled = true;
    bool busy = false;
    char busyReason[16] = "";
    bool paired = false;
    unsigned long lastSeenMs = 0;
};

struct SproutConfig {
    char name[20] = "Sprout";
    ScreenMode mode = ScreenMode::Pet;
    ThemeId theme = ThemeId::Classic;
    CharacterId character = CharacterId::Sprout;
    uint8_t brightness = 80;       // 10..100
    uint8_t nightDim = 22;         // 5..60
    uint8_t rotation = 0;          // 0..3 (0, 90, 180, 270 deg)
    bool use24h = false;           // false = 12-hour clock
    bool useCelsius = false;       // false = Fahrenheit
    uint16_t wakeMin = 450;        // 7:30 AM
    uint16_t sleepMin = 1350;      // 10:30 PM
    bool autoSleep = true;
    char wifiSsid[64] = "";
    char wifiPass[64] = "";
    char city[48] = "";
    float lat = 0.0f;
    float lon = 0.0f;
    bool hasLocation = false;
    int32_t tzOffsetSec = -21600;  // Default US Central (-6h), synced from PC
    uint32_t pats = 0;
    uint32_t treats = 0;
    AccessoryPref accessory = AccessoryPref::Seasonal;
    uint8_t bdayMonth = 0;         // 0 = disabled, 1..12
    uint8_t bdayDay = 0;           // 1..31
    uint8_t doubleTapAction = 0;   // 0=cycle_views, 1=toggle_clock, 2=focus_25, 3=pet, 4=visit_neighbor
    uint8_t longPressAction = 0;   // 0=sleep, 1=focus_25, 2=potions
    char pairToken[33] = "";       // 32-hex-char secret token; empty = unpaired
    char pairedHost[32] = "";      // Paired PC name
    bool visitsEnabled = true;     // Allow cube-to-cube visits & social messages
    bool autoVisits = true;        // Occasionally auto-visit calm neighbors
    WifiTxPower wifiTxPower = WifiTxPower::Max;

    // Optional Buzzer & MPU-6050 IMU settings
    BuzzerMode buzzerMode = BuzzerMode::Passive; // Tone glide synth engine (Off or On/Tone)
    BuzzerStyle buzzerStyle = BuzzerStyle::Cozy; // Whisper (Gentle) / Cozy / Bright (Cheerful)
    bool buzzerQuiet = true;       // Auto-mute during sleep, On Air calls, and fullscreen games
    bool buzzerMuted = false;      // Quick 1-click silence override
    bool buzzerHourly = false;     // Optional gentle top-of-the-hour retro watch pip
    bool imuEnabled = true;
    bool imuShakeReact = true;
    bool imuFlipSleep = true;
    bool imuAutoRotate = false;
    bool imuInvertTilt = false;
    bool imuRollToy = true;        // Rolling berry/carrot/cookie/ball when tilted > ~22 deg
    bool imuKnockReact = true;     // Curious perk-up on gentle desk knock / side tap
    bool imuCalibrated = false;
    float imuRefX = 0.0f;
    float imuRefY = -1.0f;
    float imuRefZ = 0.0f;
    float imuRightX = 1.0f;
    float imuRightY = 0.0f;
    float imuRightZ = 0.0f;
    float imuFwdX = 0.0f;
    float imuFwdY = 0.0f;
    float imuFwdZ = 1.0f;
    bool imuHasFullBasis = false;
};

struct SproutRuntime {
    bool sleeping = false;
    bool manualSleepOverride = false;
    bool lastScheduledSleep = false;
    bool scheduleInitialized = false;
    MoodOverride moodOverride = MoodOverride::Auto;
    TimeOverride timeOverride = TimeOverride::Auto;

    // Affection & Focus celebration animation state (rollover-safe start + duration)
    unsigned long happyStartMs = 0;
    unsigned long happyDurMs = 0;
    unsigned long confettiStartMs = 0;
    unsigned long confettiDurMs = 0;
    unsigned long treatStartMs = 0;
    unsigned long treatDurMs = 0;
    uint8_t treatKind = 0; // 0=none, 1=berry_glow, 2=mini_sprout, 3=rainbow_butterflies, 4=zoomies
    unsigned long lastPetMs = 0;
    uint32_t lastFrameUs = 0;

    // Focus / Pomodoro timer state
    bool timerRunning = false;
    bool timerPaused = false;
    uint32_t timerTotalSec = 1500;
    uint32_t timerRemSec = 0;
    unsigned long timerLastTickMs = 0;
    char timerLabel[20] = "Focus";

    // Windows "Now Playing" state (shown on Cozy Clock)
    bool mediaPlaying = false;
    char mediaTitle[64] = "";
    char mediaArtist[48] = "";

    // Windows "On Air" / Discord & Call state
    bool onAir = false;
    char onAirApp[20] = "";

    // Windows PC stats ("Potion Jars" view) & fullscreen game quiet state
    int8_t cpuPct = 0;
    int8_t ramPct = 0;
    int8_t gpuPct = -1;
    bool gameQuiet = false;
    char gameName[24] = "";
    unsigned long lastPcActivityMs = 0;

    // Event Countdown pill state
    char eventLabel[20] = "";
    int16_t eventDays = -1;

    // Speech bubble state (rollover-safe start + duration)
    char bubbleText[120] = "";
    BubbleKind bubbleKind = BubbleKind::Note;
    unsigned long bubbleStartMs = 0;
    unsigned long bubbleDurMs = 0;

    // Live weather state
    bool weatherValid = false;
    int16_t weatherCode = -1;
    WeatherKind weatherKind = WeatherKind::Unknown;
    float tempC = 20.0f;
    float windKmh = 0.0f;
    AlertKind alertKind = AlertKind::None;
    char alertTitle[40] = "";
    unsigned long lastWeatherFetchMs = 0;

    // Time state
    bool timeValid = false;
    int hour = 12;
    int minute = 0;
    int second = 0;
    int weekday = 2; // 0=Sun..6=Sat
    int month = 12;
    int day = 22;
    int year = 2026;

    // Network & events
    bool wifiConnected = false;
    char ipStr[20] = "";
    uint32_t eventSeq = 0;
    char lastEvent[24] = "boot";

    // Hardware identity (derived from ESP32 Wi-Fi STA MAC)
    char deviceId[13] = "";        // 6 lowercase hex chars from MAC[3..5]
    char macStr[18] = "";
    char hostname[24] = "sprout";  // sprout-xxxxxx

    // 6-digit PIN pairing runtime
    bool pairingActive = false;
    char pairPin[7] = "";
    unsigned long pairStartMs = 0;
    unsigned long pairDurMs = 0;
    uint8_t pairFailCount = 0;
    unsigned long pairLockUntilMs = 0;
    char pairRequestHost[32] = "";

    // Physical hold-to-unpair progress bar (0..100)
    uint8_t unpairHoldPct = 0;

    // Cube-to-cube visit runtime
    VisitState visitState = VisitState::Home;
    unsigned long visitStartMs = 0;
    unsigned long visitDurMs = 0;
    char peerId[13] = "";
    char peerName[20] = "";
    char peerIp[20] = "";
    ThemeId peerTheme = ThemeId::Classic;
    CharacterId peerCharacter = CharacterId::Sprout;
    AccessoryPref peerAcc = AccessoryPref::None;
    uint16_t visitSharedPats = 0;
    unsigned long lastVisitEndMs = 0;
    unsigned long nextAutoVisitMs = 0;

    // Discovered peer cache (fixed POD array, zero heap)
    static constexpr int MAX_PEERS = 6;
    PeerInfo peers[MAX_PEERS];
    uint8_t peerCount = 0;

    // Optional MPU-6050 IMU runtime state (auto-detected at boot)
    bool imuPresent = false;
    uint8_t imuAddr = 0;
    uint8_t imuWhoAmI = 0;
    float imuTiltX = 0.0f;
    float imuTiltY = 0.0f;
    float imuUprightDot = 1.0f;
    float imuTempC = 0.0f;
    uint32_t imuShakes = 0;
    uint32_t imuKnocks = 0;
    bool imuFlipSleeping = false;
    unsigned long dizzyStartMs = 0;
    unsigned long dizzyDurMs = 0;
    unsigned long snowglobeStartMs = 0;
    unsigned long snowglobeDurMs = 0;
    unsigned long tumbleStartMs = 0;
    unsigned long tumbleDurMs = 0;
    int8_t tumbleDir = 1;
    unsigned long curiousStartMs = 0;
    unsigned long curiousDurMs = 0;

    // Rolling Meadow Toy runtime state (auto-appears when tilted > ~22 deg)
    bool toyActive = false;
    float toyX = 120.0f;
    float toyVx = 0.0f;
    float toyBuddyX = 78.0f;
    unsigned long toyLastTiltMs = 0;
    unsigned long toyLastCatchMs = 0;

    // Guided 3-step IMU calibration overlay state
    // 0=idle, 1=flat, 2=tilt_left, 3=tilt_forward, 4=done_preview
    uint8_t imuCalStep = 0;
    uint8_t imuCalPct = 0;
    bool imuCalSteady = false;
    unsigned long imuCalStartMs = 0;
    int32_t lastHourlyChimeKey = -1;
};

inline bool isSpanActive(unsigned long now, unsigned long startMs, unsigned long durMs) {
    return (durMs > 0) && ((now - startMs) < durMs);
}

inline ThemeId themeFromName(const char* s) {
    if (!s) return ThemeId::Classic;
    if (strcasecmp(s, "sakura") == 0) return ThemeId::Sakura;
    if (strcasecmp(s, "sage") == 0) return ThemeId::Sage;
    if (strcasecmp(s, "autumn") == 0) return ThemeId::Autumn;
    if (strcasecmp(s, "lavender") == 0) return ThemeId::Lavender;
    if (strcasecmp(s, "blueberry") == 0 || strcasecmp(s, "blue") == 0) return ThemeId::Blueberry;
    return ThemeId::Classic;
}

inline const char* themeToName(ThemeId t) {
    switch (t) {
        case ThemeId::Sakura: return "sakura";
        case ThemeId::Sage: return "sage";
        case ThemeId::Autumn: return "autumn";
        case ThemeId::Lavender: return "lavender";
        case ThemeId::Blueberry: return "blueberry";
        default: return "classic";
    }
}

inline CharacterId characterFromName(const char* s) {
    if (!s) return CharacterId::Sprout;
    if (strcasecmp(s, "bunny") == 0 || strcasecmp(s, "rabbit") == 0) return CharacterId::Bunny;
    if (strcasecmp(s, "raccoon") == 0) return CharacterId::Raccoon;
    if (strcasecmp(s, "dog") == 0 || strcasecmp(s, "shepherd") == 0 || strcasecmp(s, "pup") == 0 || strcasecmp(s, "gsd") == 0) return CharacterId::Dog;
    if (strcasecmp(s, "kitty") == 0 || strcasecmp(s, "cat") == 0 || strcasecmp(s, "kitten") == 0) return CharacterId::Kitty;
    return CharacterId::Sprout;
}

inline const char* characterToName(CharacterId c) {
    switch (c) {
        case CharacterId::Bunny: return "bunny";
        case CharacterId::Raccoon: return "raccoon";
        case CharacterId::Dog: return "dog";
        case CharacterId::Kitty: return "kitty";
        default: return "sprout";
    }
}

inline WeatherKind weatherKindFromWmo(int code) {
    if (code < 0) return WeatherKind::Unknown;
    if (code == 0 || code == 1) return WeatherKind::Clear;
    if (code == 2) return WeatherKind::PartlyCloudy;
    if (code == 3 || code == 45 || code == 48) return WeatherKind::Cloudy;
    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) return WeatherKind::Rain;
    if ((code >= 71 && code <= 77) || (code >= 85 && code <= 86)) return WeatherKind::Snow;
    if (code >= 95) return WeatherKind::Storm;
    return WeatherKind::PartlyCloudy;
}

inline const char* weatherKindLabel(WeatherKind k) {
    switch (k) {
        case WeatherKind::Clear: return "Sunny";
        case WeatherKind::PartlyCloudy: return "Partly Cloudy";
        case WeatherKind::Cloudy: return "Cloudy";
        case WeatherKind::Rain: return "Rainy";
        case WeatherKind::Snow: return "Snowy";
        case WeatherKind::Storm: return "Stormy";
        default: return "Cozy";
    }
}

inline MoodOverride moodFromName(const char* s) {
    if (!s) return MoodOverride::Auto;
    if (strcasecmp(s, "cozy") == 0) return MoodOverride::Cozy;
    if (strcasecmp(s, "happy") == 0) return MoodOverride::Happy;
    if (strcasecmp(s, "sleepy") == 0) return MoodOverride::Sleepy;
    if (strcasecmp(s, "sunny") == 0) return MoodOverride::Sunny;
    if (strcasecmp(s, "rainy") == 0) return MoodOverride::Rainy;
    if (strcasecmp(s, "chilly") == 0) return MoodOverride::Chilly;
    if (strcasecmp(s, "snowy") == 0) return MoodOverride::Snowy;
    if (strcasecmp(s, "stormy") == 0 || strcasecmp(s, "storm") == 0) return MoodOverride::Stormy;
    if (strcasecmp(s, "tornado") == 0) return MoodOverride::Tornado;
    if (strcasecmp(s, "windy") == 0) return MoodOverride::Windy;
    if (strcasecmp(s, "dancing") == 0 || strcasecmp(s, "dance") == 0) return MoodOverride::Dancing;
    if (strcasecmp(s, "on_air") == 0 || strcasecmp(s, "onair") == 0 || strcasecmp(s, "call") == 0) return MoodOverride::OnAir;
    return MoodOverride::Auto;
}

inline const char* moodToName(MoodOverride m) {
    switch (m) {
        case MoodOverride::Cozy: return "cozy";
        case MoodOverride::Happy: return "happy";
        case MoodOverride::Sleepy: return "sleepy";
        case MoodOverride::Sunny: return "sunny";
        case MoodOverride::Rainy: return "rainy";
        case MoodOverride::Chilly: return "chilly";
        case MoodOverride::Snowy: return "snowy";
        case MoodOverride::Stormy: return "stormy";
        case MoodOverride::Tornado: return "tornado";
        case MoodOverride::Windy: return "windy";
        case MoodOverride::Dancing: return "dancing";
        case MoodOverride::OnAir: return "on_air";
        default: return "auto";
    }
}

inline const char* bubbleKindToName(BubbleKind k) {
    switch (k) {
        case BubbleKind::Hydrate: return "hydrate";
        case BubbleKind::Stretch: return "stretch";
        case BubbleKind::Love: return "love";
        default: return "note";
    }
}

inline const char* visitStateToName(VisitState v) {
    switch (v) {
        case VisitState::Away: return "away";
        case VisitState::Hosting: return "hosting";
        default: return "home";
    }
}

inline AlertKind alertFromName(const char* s) {
    if (!s) return AlertKind::None;
    if (strcasecmp(s, "tornado") == 0) return AlertKind::Tornado;
    if (strcasecmp(s, "storm") == 0) return AlertKind::Storm;
    if (strcasecmp(s, "windy") == 0) return AlertKind::Windy;
    return AlertKind::None;
}

inline const char* alertToName(AlertKind a) {
    switch (a) {
        case AlertKind::Tornado: return "tornado";
        case AlertKind::Storm: return "storm";
        case AlertKind::Windy: return "windy";
        default: return "none";
    }
}

inline TimeOverride timeOverrideFromName(const char* s) {
    if (!s) return TimeOverride::Auto;
    if (strcasecmp(s, "morning") == 0) return TimeOverride::Morning;
    if (strcasecmp(s, "day") == 0 || strcasecmp(s, "daytime") == 0) return TimeOverride::Day;
    if (strcasecmp(s, "sunset") == 0 || strcasecmp(s, "dusk") == 0) return TimeOverride::Sunset;
    if (strcasecmp(s, "night") == 0 || strcasecmp(s, "nighttime") == 0) return TimeOverride::Night;
    return TimeOverride::Auto;
}

inline const char* timeOverrideToName(TimeOverride t) {
    switch (t) {
        case TimeOverride::Morning: return "morning";
        case TimeOverride::Day: return "day";
        case TimeOverride::Sunset: return "sunset";
        case TimeOverride::Night: return "night";
        default: return "auto";
    }
}

inline AccessoryPref accessoryFromName(const char* s) {
    if (!s) return AccessoryPref::Seasonal;
    if (strcasecmp(s, "daily") == 0) return AccessoryPref::Daily;
    if (strcasecmp(s, "none") == 0) return AccessoryPref::None;
    if (strcasecmp(s, "flower") == 0) return AccessoryPref::Flower;
    if (strcasecmp(s, "witch") == 0) return AccessoryPref::Witch;
    if (strcasecmp(s, "bow") == 0) return AccessoryPref::Bow;
    if (strcasecmp(s, "beanie") == 0) return AccessoryPref::Beanie;
    if (strcasecmp(s, "leaf") == 0) return AccessoryPref::Leaf;
    if (strcasecmp(s, "crown") == 0) return AccessoryPref::Crown;
    if (strcasecmp(s, "frog") == 0) return AccessoryPref::Frog;
    if (strcasecmp(s, "beret") == 0) return AccessoryPref::Beret;
    if (strcasecmp(s, "halo") == 0) return AccessoryPref::Halo;
    if (strcasecmp(s, "cowboy") == 0) return AccessoryPref::Cowboy;
    return AccessoryPref::Seasonal;
}

inline const char* accessoryToName(AccessoryPref a) {
    switch (a) {
        case AccessoryPref::Daily: return "daily";
        case AccessoryPref::None: return "none";
        case AccessoryPref::Flower: return "flower";
        case AccessoryPref::Witch: return "witch";
        case AccessoryPref::Bow: return "bow";
        case AccessoryPref::Beanie: return "beanie";
        case AccessoryPref::Leaf: return "leaf";
        case AccessoryPref::Crown: return "crown";
        case AccessoryPref::Frog: return "frog";
        case AccessoryPref::Beret: return "beret";
        case AccessoryPref::Halo: return "halo";
        case AccessoryPref::Cowboy: return "cowboy";
        default: return "seasonal";
    }
}

inline uint8_t friendshipLevel(uint32_t pats) {
    if (pats >= 500) return 5;
    if (pats >= 250) return 4;
    if (pats >= 100) return 3;
    if (pats >= 25) return 2;
    return 1;
}

// Resolve Seasonal or Daily preference into a concrete accessory for drawing
inline AccessoryPref resolveActiveAccessory(AccessoryPref pref, int year, int month, int day) {
    if (pref == AccessoryPref::Seasonal) {
        if (month == 12 || month == 1 || month == 2) return AccessoryPref::Beanie;
        if (month >= 3 && month <= 5) return AccessoryPref::Flower;
        if (month >= 6 && month <= 8) return AccessoryPref::Leaf;
        if (month == 10) return AccessoryPref::Witch;
        return AccessoryPref::Bow;
    }
    if (pref == AccessoryPref::Daily) {
        static const AccessoryPref kPool[9] = {
            AccessoryPref::Flower, AccessoryPref::Witch, AccessoryPref::Bow,
            AccessoryPref::Beanie, AccessoryPref::Leaf, AccessoryPref::Frog,
            AccessoryPref::Beret, AccessoryPref::Halo, AccessoryPref::Cowboy
        };
        uint32_t seed = (uint32_t)(year * 372 + month * 31 + day);
        return kPool[seed % 9];
    }
    return pref;
}

// Meeus/Jones/Butcher Gregorian Easter date computation
inline void computeEasterDate(int year, int& outMonth, int& outDay) {
    int a = year % 19;
    int b = year / 100;
    int c = year % 100;
    int d = b / 4;
    int e = b % 4;
    int f = (b + 8) / 25;
    int g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30;
    int i = c / 4;
    int k = c % 4;
    int l = (32 + 2 * e + 2 * i - h - k) % 7;
    int m = (a + 11 * h + 22 * l) / 451;
    outMonth = (h + l - 7 * m + 114) / 31;
    outDay = ((h + l - 7 * m + 114) % 31) + 1;
}

inline bool isEasterDay(int year, int month, int day) {
    int em = 0, ed = 0;
    computeEasterDate(year, em, ed);
    return (month == em && day == ed);
}

inline WifiTxPower wifiTxPowerFromName(const char* s) {
    if (!s) return WifiTxPower::Max;
    if (strcasecmp(s, "balanced") == 0) return WifiTxPower::Balanced;
    if (strcasecmp(s, "low_noise") == 0 || strcasecmp(s, "low") == 0) return WifiTxPower::LowNoise;
    return WifiTxPower::Max;
}

inline const char* wifiTxPowerToName(WifiTxPower p) {
    switch (p) {
        case WifiTxPower::Balanced: return "balanced";
        case WifiTxPower::LowNoise: return "low_noise";
        default: return "max";
    }
}

inline BuzzerMode buzzerModeFromName(const char* s) {
    if (!s) return BuzzerMode::Passive;
    if (strcasecmp(s, "off") == 0 || strcasecmp(s, "none") == 0 || strcasecmp(s, "mute") == 0) return BuzzerMode::Off;
    return BuzzerMode::Passive;
}

inline const char* buzzerModeToName(BuzzerMode m) {
    return (m == BuzzerMode::Off) ? "off" : "tone";
}

inline BuzzerStyle buzzerStyleFromName(const char* s) {
    if (!s) return BuzzerStyle::Cozy;
    if (strcasecmp(s, "gentle") == 0 || strcasecmp(s, "whisper") == 0 || strcasecmp(s, "soft") == 0 || strcasecmp(s, "low") == 0) return BuzzerStyle::Gentle;
    if (strcasecmp(s, "cheerful") == 0 || strcasecmp(s, "bright") == 0 || strcasecmp(s, "lively") == 0 || strcasecmp(s, "high") == 0) return BuzzerStyle::Cheerful;
    return BuzzerStyle::Cozy;
}

inline const char* buzzerStyleToName(BuzzerStyle s) {
    switch (s) {
        case BuzzerStyle::Gentle: return "gentle";
        case BuzzerStyle::Cheerful: return "cheerful";
        default: return "cozy";
    }
}
