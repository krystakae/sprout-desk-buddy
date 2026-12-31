#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <math.h>
#include "config.h"
#include "themes.h"

// Lightweight viewport-offset wrapper over a 240x48 TFT_eSprite strip with fast Y-bounds culling.
// Skips ~75% of off-band ellipse/circle sqrt loops & font decodes while using only ~23 KB RAM!
struct BandCanvas {
    TFT_eSprite& s;
    int oy; // band top Y in screen coordinates

    inline bool overlaps(int top, int bot) const {
        return (bot >= oy) && (top < oy + BAND_H);
    }

    inline void fillRect(int x, int y, int w, int h, uint16_t c) {
        if (h > 0 && overlaps(y, y + h - 1)) s.fillRect(x, y - oy, w, h, c);
    }
    inline void drawRect(int x, int y, int w, int h, uint16_t c) {
        if (h > 0 && overlaps(y, y + h - 1)) s.drawRect(x, y - oy, w, h, c);
    }
    inline void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
        if (h > 0 && overlaps(y, y + h - 1)) s.fillRoundRect(x, y - oy, w, h, r, c);
    }
    inline void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
        if (h > 0 && overlaps(y, y + h - 1)) s.drawRoundRect(x, y - oy, w, h, r, c);
    }
    inline void fillCircle(int x, int y, int r, uint16_t c) {
        if (overlaps(y - r, y + r)) s.fillCircle(x, y - oy, r, c);
    }
    inline void drawCircle(int x, int y, int r, uint16_t c) {
        if (overlaps(y - r, y + r)) s.drawCircle(x, y - oy, r, c);
    }
    inline void fillEllipse(int x, int y, int rx, int ry, uint16_t c) {
        if (overlaps(y - ry, y + ry)) s.fillEllipse(x, y - oy, rx, ry, c);
    }
    inline void drawEllipse(int x, int y, int rx, int ry, uint16_t c) {
        if (overlaps(y - ry, y + ry)) s.drawEllipse(x, y - oy, rx, ry, c);
    }
    inline void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
        int top = min(y0, min(y1, y2));
        int bot = max(y0, max(y1, y2));
        if (overlaps(top, bot)) s.fillTriangle(x0, y0 - oy, x1, y1 - oy, x2, y2 - oy, c);
    }
    inline void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {
        if (overlaps(min(y0, y1), max(y0, y1))) s.drawLine(x0, y0 - oy, x1, y1 - oy, c);
    }
    inline void drawFastHLine(int x, int y, int w, uint16_t c) {
        if (y >= oy && y < oy + BAND_H) s.drawFastHLine(x, y - oy, w, c);
    }
    inline void drawFastVLine(int x, int y, int h, uint16_t c) {
        if (h > 0 && overlaps(y, y + h - 1)) s.drawFastVLine(x, y - oy, h, c);
    }
    inline void drawPixel(int x, int y, uint16_t c) {
        if (y >= oy && y < oy + BAND_H) s.drawPixel(x, y - oy, c);
    }
    inline void drawString(const char* txt, int x, int y, int font) {
        if (overlaps(y - 32, y + 32)) s.drawString(txt, x, y - oy, font);
    }
};

struct HeartParticle {
    float x, y, vx, vy;
    uint8_t size;
    unsigned long bornMs;
    unsigned long lifeMs;
    bool active;
};

class SproutRenderer {
public:
    explicit SproutRenderer(TFT_eSPI* tft) : _tft(tft), _strip(tft) {}

    void begin() {
        _strip.setColorDepth(16);
        _strip.createSprite(SCREEN_W, BAND_H);
        for (int i = 0; i < MAX_HEARTS; i++) _hearts[i].active = false;
    }

    void triggerHearts(int originX, int originY, int count) {
        unsigned long now = millis();
        int spawned = 0;
        for (int i = 0; i < MAX_HEARTS && spawned < count; i++) {
            if (!_hearts[i].active) {
                _hearts[i].active = true;
                _hearts[i].x = originX + (int)random(-22, 23);
                _hearts[i].y = originY + (int)random(-10, 6);
                _hearts[i].vx = (random(-12, 13)) * 0.04f;
                _hearts[i].vy = -0.65f - (random(0, 10) * 0.05f);
                _hearts[i].size = (spawned % 2 == 0) ? 5 : 4;
                _hearts[i].bornMs = now;
                _hearts[i].lifeMs = 1700 + random(0, 700);
                spawned++;
            }
        }
    }

    void renderFrame(const SproutConfig& cfg, SproutRuntime& rt, void (*midFramePump)() = nullptr) {
        uint32_t t0 = micros();
        unsigned long now = millis();
        updateParticles(now);

        // Compute shared frame animation state once per frame
        FrameAnim anim = computeAnim(cfg, rt, now);
        _activeTheme = cfg.theme;
        const ThemePalette& pal = getThemePalette(cfg.theme);

        // Render 5 horizontal bands (48 px tall each = 240 px)
        for (int bandY = 0; bandY < SCREEN_H; bandY += BAND_H) {
            BandCanvas c{_strip, bandY};
            if (cfg.mode == ScreenMode::Clock) {
                drawClockScene(c, cfg, rt, pal, anim, now);
            } else if (cfg.mode == ScreenMode::Potions) {
                drawPotionsScene(c, cfg, rt, pal, anim, now);
            } else {
                drawPetScene(c, cfg, rt, pal, anim, now);
            }
            _strip.pushSprite(0, bandY);
            if (midFramePump && (bandY + BAND_H < SCREEN_H)) {
                midFramePump();
            }
        }
        rt.lastFrameUs = micros() - t0;
    }

private:
    static constexpr int MAX_HEARTS = 8;

    struct FrameAnim {
        bool isNight;
        bool isDusk;
        bool isMorning;
        bool isSleeping;
        bool isHappy;
        bool isRainy;
        bool isStormy;
        bool isTornado;
        bool isWindy;
        bool lightningActive;
        bool isSnowy;
        bool isSunnyWarm;
        bool isChilly;
        bool isCloudy;
        bool isBlinking;
        bool hasBubble;
        bool isFocusing;
        bool isConfetti;
        bool isDizzy;
        bool isSnowglobe;
        bool isTumbling;
        bool isBalancing;
        bool isCurious;
        float tumbleElapsedSec;
        int8_t tumbleDir;
        bool toyActive;
        int toyX;
        int toyBuddyX;
        bool isDancing;
        bool isOnAir;
        bool isBirthday;
        bool isEaster;
        bool isDecember;
        bool isSpringSakura;
        bool isAutumnLeaves;
        bool isNewYears;
        bool rainbowHearts;
        uint8_t treatKind;    // 0=none, 1=glow, 2=mini_buddy, 3=rainbow_butterflies, 4=zoomies, 5=species_special
        bool treatMunching;
        float treatElapsedSec;
        uint8_t idleActivity; // 0=none, 1=tea, 2=book, 3=water
        uint8_t visitorKind;  // 0=none, 1=butterfly, 2=snail, 3=robin, 4=shooting_star
        AccessoryPref activeAcc;
        int glanceX;
        int tiltShiftX;
        int bobY;
        int squashX;
        int shiverX;
        int danceSwayX;
        float imuTiltX;
        float tSec;
        uint16_t skyTop;
        uint16_t skyBot;
    };

    FrameAnim computeAnim(const SproutConfig& cfg, const SproutRuntime& rt, unsigned long now) {
        FrameAnim a{};
        a.tSec = now * 0.001f;
        a.isSleeping = (rt.moodOverride == MoodOverride::Sleepy) || (rt.moodOverride == MoodOverride::Auto && rt.sleeping);
        a.isHappy = isSpanActive(now, rt.happyStartMs, rt.happyDurMs) || (rt.moodOverride == MoodOverride::Happy);
        a.isFocusing = rt.timerRunning;
        a.isConfetti = isSpanActive(now, rt.confettiStartMs, rt.confettiDurMs);
        a.isDizzy = !a.isSleeping && isSpanActive(now, rt.dizzyStartMs, rt.dizzyDurMs);
        a.isSnowglobe = !a.isSleeping && isSpanActive(now, rt.snowglobeStartMs, rt.snowglobeDurMs);
        a.isTumbling = !a.isSleeping && isSpanActive(now, rt.tumbleStartMs, rt.tumbleDurMs);
        a.tumbleElapsedSec = a.isTumbling ? ((now - rt.tumbleStartMs) * 0.001f) : 0.0f;
        a.tumbleDir = rt.tumbleDir;
        a.isCurious = isSpanActive(now, rt.curiousStartMs, rt.curiousDurMs);
        a.hasBubble = (rt.bubbleText[0] != '\0') && isSpanActive(now, rt.bubbleStartMs, rt.bubbleDurMs);
        a.activeAcc = resolveActiveAccessory(cfg.accessory, rt.year, rt.month, rt.day);
        a.imuTiltX = (rt.imuPresent && cfg.imuEnabled) ? rt.imuTiltX : 0.0f;
        a.isBalancing = !a.isSleeping && !a.isTumbling && !a.isDizzy && (fabsf(a.imuTiltX) >= 0.50f);
        a.toyActive = rt.toyActive && !a.isSleeping && !a.isTumbling && !a.isDizzy;
        a.toyX = (int)roundf(rt.toyX);
        a.toyBuddyX = (int)roundf(rt.toyBuddyX);
        a.tiltShiftX = (int)roundf(a.imuTiltX * (a.isBalancing ? 26.0f : 18.0f));

        // Determine time-of-day sky phase (respecting manual Time-of-Day preview!)
        int h = rt.timeValid ? rt.hour : 14;
        if (rt.timeOverride == TimeOverride::Morning) {
            a.isNight = false; a.isMorning = true; a.isDusk = false;
        } else if (rt.timeOverride == TimeOverride::Day) {
            a.isNight = false; a.isMorning = false; a.isDusk = false;
        } else if (rt.timeOverride == TimeOverride::Sunset) {
            a.isNight = false; a.isMorning = false; a.isDusk = true;
        } else if (rt.timeOverride == TimeOverride::Night) {
            a.isNight = true; a.isMorning = false; a.isDusk = false;
        } else {
            a.isNight = a.isSleeping || (h >= 20 || h < 6);
            a.isMorning = !a.isNight && (h >= 6 && h < 11);
            a.isDusk = !a.isNight && (h >= 17 && h < 20);
        }

        // Determine active weather & severe alert reactions (respecting manual mood override)
        WeatherKind wk = rt.weatherValid ? rt.weatherKind : WeatherKind::Clear;
        float tempC = rt.weatherValid ? rt.tempC : 20.0f;
        float windKmh = rt.weatherValid ? rt.windKmh : 0.0f;
        AlertKind alert = rt.alertKind;

        if (rt.moodOverride == MoodOverride::Rainy) {
            wk = WeatherKind::Rain; alert = AlertKind::None;
        } else if (rt.moodOverride == MoodOverride::Stormy) {
            wk = WeatherKind::Storm; alert = AlertKind::Storm;
        } else if (rt.moodOverride == MoodOverride::Tornado) {
            wk = WeatherKind::Storm; alert = AlertKind::Tornado;
        } else if (rt.moodOverride == MoodOverride::Windy) {
            wk = WeatherKind::PartlyCloudy; windKmh = 48.0f; alert = AlertKind::Windy;
            if (rt.timeOverride == TimeOverride::Auto) {
                a.isNight = false; a.isDusk = false;
            }
        } else if (rt.moodOverride == MoodOverride::Snowy) {
            wk = WeatherKind::Snow; tempC = -1.0f; alert = AlertKind::None;
        } else if (rt.moodOverride == MoodOverride::Sunny) {
            wk = WeatherKind::Clear; tempC = 27.0f; alert = AlertKind::None;
            if (rt.timeOverride == TimeOverride::Auto) {
                a.isNight = false; a.isDusk = false; a.isMorning = false;
            }
        } else if (rt.moodOverride == MoodOverride::Chilly) {
            wk = WeatherKind::PartlyCloudy; tempC = 3.0f; alert = AlertKind::None;
        } else if (rt.moodOverride == MoodOverride::Cozy) {
            wk = WeatherKind::PartlyCloudy; tempC = 20.0f; windKmh = 0.0f; alert = AlertKind::None;
        }

        a.isTornado = (alert == AlertKind::Tornado);
        a.isStormy = !a.isTornado && ((wk == WeatherKind::Storm) || (alert == AlertKind::Storm));
        a.isRainy = (wk == WeatherKind::Rain || a.isStormy);
        a.isWindy = !a.isTornado && !a.isStormy && ((windKmh >= 32.0f) || (alert == AlertKind::Windy));
        a.isSnowy = !a.isTornado && !a.isStormy && (wk == WeatherKind::Snow);
        a.isCloudy = (wk == WeatherKind::Cloudy || wk == WeatherKind::PartlyCloudy || a.isRainy || a.isTornado);
        a.isChilly = !a.isTornado && !a.isStormy && ((tempC <= 7.5f) || a.isSnowy);
        a.isSunnyWarm = (!a.isNight && !a.isRainy && !a.isSnowy && !a.isTornado && !a.isWindy && wk == WeatherKind::Clear && tempC >= 24.0f);

        // Periodic lightning flash during thunderstorms (double-flicker every 3.2s)
        unsigned long lPhase = now % 3200UL;
        a.lightningActive = a.isStormy && ((lPhase > 2500UL && lPhase < 2630UL) || (lPhase > 2700UL && lPhase < 2840UL));

        // Sky gradient colors (cozy cottagecore + dramatic severe weather palettes)
        if (a.isTornado) {
            a.skyTop = rgb565(34, 52, 48);
            a.skyBot = rgb565(74, 96, 82);
        } else if (a.isStormy) {
            if (a.lightningActive) {
                a.skyTop = rgb565(136, 148, 174);
                a.skyBot = rgb565(184, 194, 212);
            } else {
                a.skyTop = rgb565(34, 42, 64);
                a.skyBot = rgb565(78, 90, 112);
            }
        } else if (a.isNight) {
            a.skyTop = rgb565(20, 26, 48);
            a.skyBot = rgb565(36, 46, 74);
        } else if (a.isRainy) {
            a.skyTop = rgb565(82, 100, 118);
            a.skyBot = rgb565(138, 156, 168);
        } else if (a.isSnowy) {
            a.skyTop = rgb565(126, 148, 174);
            a.skyBot = rgb565(204, 218, 232);
        } else if (a.isDusk) {
            a.skyTop = rgb565(96, 76, 126);
            a.skyBot = rgb565(234, 152, 116);
        } else if (a.isMorning) {
            a.skyTop = rgb565(128, 178, 216);
            a.skyBot = rgb565(248, 210, 178);
        } else {
            a.skyTop = rgb565(112, 176, 218);
            a.skyBot = rgb565(202, 232, 224);
        }

        // Natural blinking every ~3.8 seconds
        unsigned long blinkPhase = now % 3800UL;
        a.isBlinking = (blinkPhase > 3620UL && blinkPhase < 3770UL);

        // Occasional gentle glance (+ responsive glance toward physical cube tilt!)
        int glanceSlot = (now / 4500UL) % 5;
        a.glanceX = (glanceSlot == 1) ? -2 : (glanceSlot == 3 ? 2 : 0);
        if (fabsf(a.imuTiltX) > 0.14f) {
            a.glanceX = constrain((int)roundf(a.imuTiltX * 3.0f), -3, 3);
        } else if (a.isDizzy) {
            a.glanceX = (int)(sinf(a.tSec * 14.0f) * 3.0f);
        }

        a.isOnAir = (rt.onAir || rt.moodOverride == MoodOverride::OnAir) && !a.isSleeping;
        a.isDancing = (rt.mediaPlaying || rt.moodOverride == MoodOverride::Dancing) && !a.isSleeping && !a.isTornado && !a.isWindy;
        a.danceSwayX = a.isDancing ? (int)(sinf(a.tSec * 6.5f) * 5.0f) : 0;

        a.isBirthday = (cfg.bdayMonth > 0 && cfg.bdayMonth == rt.month && cfg.bdayDay == rt.day);
        a.isEaster = isEasterDay(rt.year, rt.month, rt.day);
        a.isDecember = (rt.month == 12);
        a.isSpringSakura = (rt.month == 3 || rt.month == 4);
        a.isAutumnLeaves = (rt.month == 10);
        a.isNewYears = (rt.month == 12 && rt.day == 31) || (rt.month == 1 && rt.day == 1);
        a.rainbowHearts = (cfg.pats >= 500);
        if (!a.isSleeping && isSpanActive(now, rt.treatStartMs, rt.treatDurMs)) {
            a.treatKind = rt.treatKind;
            a.treatElapsedSec = (now - rt.treatStartMs) * 0.001f;
            a.treatMunching = (a.treatKind != 5) && ((now - rt.treatStartMs) < 2000UL);
            if (a.treatKind == 1) a.rainbowHearts = true;
        } else {
            a.treatKind = 0;
            a.treatElapsedSec = 0.0f;
            a.treatMunching = false;
        }

        bool calmIdle = !a.isSleeping && !a.isHappy && !a.isDancing && !a.isOnAir &&
                        !a.isFocusing && !a.isTornado && !a.isStormy && !a.isWindy && !a.isRainy;
        uint32_t actSlot = (now / 14000UL) % 6;
        if (calmIdle) {
            if (actSlot == 1) a.idleActivity = 1;
            else if (actSlot == 3) a.idleActivity = 2;
            else if (actSlot == 5) a.idleActivity = 3;
        }

        uint32_t visSlot = (now / 16000UL) % 8;
        if (!a.isTornado && !a.isStormy && !a.isWindy) {
            if (a.isNight && visSlot == 2) a.visitorKind = 4;
            else if (!a.isNight && visSlot == 1) a.visitorKind = 1;
            else if (!a.isSleeping && visSlot == 4) a.visitorKind = 2;
            else if (visSlot == 6) a.visitorKind = 3;
        }

        // Bounce & breathing
        if (a.isCurious && !a.isSleeping) {
            float hop = fabsf(sinf(a.tSec * 7.5f));
            a.bobY = -(int)(hop * 6.0f) - 2;
            a.squashX = -1;
        } else if (a.isHappy && !a.isSleeping) {
            float hop = fabsf(sinf(a.tSec * 9.5f));
            a.bobY = -(int)(hop * 10.0f);
            a.squashX = (hop < 0.25f) ? 3 : -1;
        } else if (a.isDancing) {
            float beat = fabsf(sinf(a.tSec * 6.5f));
            a.bobY = -(int)(beat * 7.0f);
            a.squashX = (beat < 0.25f) ? 2 : -1;
        } else if (a.isSleeping) {
            a.bobY = (int)(sinf(a.tSec * 1.4f) * 1.5f);
            a.squashX = 0;
        } else {
            float breath = sinf(a.tSec * 2.6f);
            a.bobY = (int)(breath * 2.5f);
            a.squashX = (breath > 0.5f) ? 1 : 0;
        }

        a.shiverX = (a.isChilly && !a.isSleeping && !a.isHappy && ((now / 120UL) % 14 < 3))
                        ? (((now / 40UL) % 2 == 0) ? -1 : 1)
                        : 0;
        if (a.isBalancing) {
            a.shiverX = (int)(sinf(a.tSec * 14.0f) * 3.0f);
        }
        if (a.isDizzy) {
            a.shiverX = (int)(sinf(a.tSec * 18.0f) * 4.0f);
        }
        return a;
    }

    void updateParticles(unsigned long now) {
        for (int i = 0; i < MAX_HEARTS; i++) {
            if (!_hearts[i].active) continue;
            if (now - _hearts[i].bornMs > _hearts[i].lifeMs) {
                _hearts[i].active = false;
                continue;
            }
            _hearts[i].x += _hearts[i].vx + sinf(now * 0.006f + i) * 0.22f;
            _hearts[i].y += _hearts[i].vy;
        }
    }

    // --- Shared drawing primitives ---

    void drawGradientBg(BandCanvas& c, uint16_t topCol, uint16_t botCol, int maxY) {
        if (maxY != _lastGradMaxY || topCol != _lastGradTop || botCol != _lastGradBot) {
            _lastGradTop = topCol;
            _lastGradBot = botCol;
            _lastGradMaxY = maxY;
            int denom = max(1, maxY - 1);
            int limit = min(maxY, SCREEN_H);
            for (int y = 0; y < limit; y++) {
                uint8_t t = (uint8_t)((y * 255) / denom);
                _gradLut[y] = lerp565(topCol, botCol, t);
            }
        }
        int yStart = c.oy;
        int yEnd = min(c.oy + BAND_H, min(maxY, SCREEN_H));
        for (int y = yStart; y < yEnd; y++) {
            c.s.drawFastHLine(0, y - c.oy, SCREEN_W, _gradLut[y]);
        }
    }

    void drawHeart(BandCanvas& c, int cx, int cy, int r, uint16_t col) {
        int off = max(2, r - 1);
        c.fillCircle(cx - off + 1, cy - 1, r - 1, col);
        c.fillCircle(cx + off - 1, cy - 1, r - 1, col);
        c.fillTriangle(cx - (r * 2 - 2), cy, cx + (r * 2 - 2), cy, cx, cy + r * 2, col);
        c.drawPixel(cx - off, cy - 2, rgb565(255, 240, 244)); // tiny shine
    }

    void drawCloud(BandCanvas& c, int x, int y, int scale, uint16_t col) {
        c.fillCircle(x, y, 10 * scale / 10, col);
        c.fillCircle(x + 11 * scale / 10, y - 4 * scale / 10, 12 * scale / 10, col);
        c.fillCircle(x + 23 * scale / 10, y, 9 * scale / 10, col);
        c.fillRoundRect(x - 8 * scale / 10, y - 2 * scale / 10, 38 * scale / 10, 12 * scale / 10, 5, col);
    }

    void drawMiniWeatherIcon(BandCanvas& c, int cx, int cy, WeatherKind wk, bool isNight) {
        if (wk == WeatherKind::Clear || wk == WeatherKind::Unknown) {
            if (isNight) {
                c.fillCircle(cx, cy, 5, rgb565(252, 238, 168));
                c.fillCircle(cx + 3, cy - 2, 4, rgb565(24, 32, 44));
            } else {
                c.fillCircle(cx, cy, 4, rgb565(254, 214, 96));
                c.drawPixel(cx - 7, cy, rgb565(254, 214, 96));
                c.drawPixel(cx + 7, cy, rgb565(254, 214, 96));
                c.drawPixel(cx, cy - 7, rgb565(254, 214, 96));
                c.drawPixel(cx, cy + 7, rgb565(254, 214, 96));
            }
        } else if (wk == WeatherKind::Rain || wk == WeatherKind::Storm) {
            c.fillCircle(cx - 3, cy - 1, 4, rgb565(186, 206, 224));
            c.fillCircle(cx + 2, cy - 2, 5, rgb565(202, 218, 234));
            c.fillRect(cx - 5, cy, 10, 3, rgb565(186, 206, 224));
            c.drawLine(cx - 3, cy + 5, cx - 4, cy + 8, rgb565(120, 198, 250));
            c.drawLine(cx + 2, cy + 5, cx + 1, cy + 8, rgb565(120, 198, 250));
        } else if (wk == WeatherKind::Snow) {
            c.fillCircle(cx - 2, cy - 1, 4, rgb565(228, 238, 248));
            c.fillCircle(cx + 3, cy - 1, 4, rgb565(240, 246, 252));
            c.drawPixel(cx - 3, cy + 6, 0xFFFF);
            c.drawPixel(cx + 1, cy + 7, 0xFFFF);
            c.drawPixel(cx + 4, cy + 5, 0xFFFF);
        } else {
            // Cloudy / PartlyCloudy
            if (wk == WeatherKind::PartlyCloudy && !isNight) {
                c.fillCircle(cx - 4, cy - 3, 4, rgb565(254, 214, 96));
            }
            c.fillCircle(cx - 2, cy, 4, rgb565(232, 240, 246));
            c.fillCircle(cx + 3, cy - 1, 5, rgb565(244, 248, 252));
            c.fillRect(cx - 4, cy + 1, 10, 3, rgb565(232, 240, 246));
        }
    }

    // --- Cozy Cottagecore Mossy Log Home ---
    void drawLogHome(BandCanvas& c, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        // Cozy shadow under the log
        c.fillEllipse(184, 194, 52, 10, pal.mossDark);

        // Chimney on back-left of log home
        uint16_t chimCol = rgb565(142, 114, 98);
        uint16_t chimDark = rgb565(106, 84, 72);
        c.fillRoundRect(148, 92, 18, 28, 3, chimCol);
        c.fillRoundRect(145, 90, 24, 6, 2, chimDark);

        // Gentle cozy chimney smoke puffs when chilly, rainy, or sleeping
        if (anim.isSleeping || anim.isChilly || anim.isRainy || anim.isNight) {
            for (int i = 0; i < 3; i++) {
                float phase = fmodf(anim.tSec * 0.45f + i * 0.33f, 1.0f);
                int sx = 157 + (int)(sinf(phase * 5.0f + i) * 5.0f) + (int)(phase * 8.0f);
                int sy = 86 - (int)(phase * 36.0f);
                int sr = 3 + (int)(phase * 4.0f);
                uint16_t smokeCol = anim.isNight ? rgb565(120, 132, 152) : rgb565(236, 234, 228);
                c.fillCircle(sx, sy, sr, smokeCol);
            }
        }

        // Main hollow-log body (warm cottage wood tones)
        uint16_t barkMain = rgb565(138, 96, 66);
        uint16_t barkDark = rgb565(102, 68, 46);
        uint16_t barkLight = rgb565(168, 122, 86);
        uint16_t woodCut = rgb565(204, 166, 122);

        // Outer rounded log roof/body
        c.fillRoundRect(128, 112, 104, 82, 26, barkDark);
        c.fillRoundRect(130, 114, 100, 78, 24, barkMain);

        // Wood-grain highlight streaks on the bark
        c.drawFastHLine(142, 128, 34, barkLight);
        c.drawFastHLine(196, 134, 22, barkLight);
        c.drawFastHLine(136, 158, 18, barkDark);
        c.drawFastHLine(198, 174, 24, barkDark);

        // Lighter cut-wood front face around doorway
        c.fillEllipse(178, 156, 38, 36, woodCut);
        c.drawEllipse(178, 156, 38, 36, barkDark);
        c.drawEllipse(178, 156, 33, 31, barkLight);

        // Arched wooden doorway
        int doorX = 178;
        int doorTopY = 148;
        uint16_t doorFrame = rgb565(98, 64, 42);
        uint16_t doorInside = anim.isSleeping ? rgb565(242, 182, 88) : rgb565(56, 38, 30);
        c.fillCircle(doorX, doorTopY + 12, 21, doorFrame);
        c.fillRect(doorX - 21, doorTopY + 12, 42, 30, doorFrame);
        c.fillCircle(doorX, doorTopY + 13, 18, doorInside);
        c.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);

        // Warm lantern glow halo when asleep
        if (anim.isSleeping) {
            c.fillCircle(doorX, doorTopY + 18, 14, rgb565(254, 214, 124));
        }

        // Round cottage window on the right side of the log
        int winX = 216, winY = 152;
        bool warmLight = anim.isNight || anim.isDusk || anim.isSleeping;
        uint16_t winGlow = warmLight ? rgb565(254, 214, 114) : rgb565(172, 210, 226);
        c.fillCircle(winX, winY, 11, doorFrame);
        c.fillCircle(winX, winY, 8, winGlow);
        c.drawFastVLine(winX, winY - 8, 16, doorFrame);
        c.drawFastHLine(winX - 8, winY, 16, doorFrame);

        // Lush scalloped green moss draped across top of log home!
        c.fillRoundRect(130, 108, 100, 16, 8, pal.mossDark);
        c.fillCircle(138, 118, 10, pal.mossLight);
        c.fillCircle(154, 114, 12, pal.mossLight);
        c.fillCircle(172, 112, 13, pal.mossLight);
        c.fillCircle(192, 114, 12, pal.mossLight);
        c.fillCircle(210, 117, 11, pal.mossLight);
        c.fillCircle(223, 121, 8, pal.mossLight);
        // Cute hanging moss scallops
        c.fillCircle(146, 124, 6, pal.mossLight);
        c.fillCircle(182, 121, 6, pal.mossLight);
        c.fillCircle(206, 124, 5, pal.mossLight);

        // Two tiny decorative mushrooms on the mossy roof!
        c.fillRect(195, 101, 4, 8, pal.stemMain);
        c.fillEllipse(197, 101, 7, 5, pal.capMain);
        c.drawPixel(195, 100, pal.capSpot);
        c.drawPixel(199, 101, pal.capSpot);

        c.fillRect(208, 105, 3, 6, pal.stemMain);
        c.fillEllipse(209, 105, 5, 4, pal.capHighlight);
        c.drawPixel(209, 104, pal.capSpot);

        // Twinkling December fairy lights strung across the mossy log home!
        if (anim.isDecember) {
            static const uint16_t kFairyCols[4] = {
                rgb565(255, 224, 118), rgb565(244, 92, 92),
                rgb565(118, 224, 134), rgb565(126, 206, 255)
            };
            c.drawLine(132, 124, 156, 130, rgb565(56, 62, 54));
            c.drawLine(156, 130, 182, 125, rgb565(56, 62, 54));
            c.drawLine(182, 125, 206, 131, rgb565(56, 62, 54));
            c.drawLine(206, 131, 226, 125, rgb565(56, 62, 54));
            static const int lxs[7] = {136, 150, 165, 180, 195, 210, 223};
            static const int lys[7] = {126, 130, 129, 126, 129, 131, 127};
            for (int i = 0; i < 7; i++) {
                bool twinkle = ((now / 420UL + i) % 3) != 0;
                uint16_t lc = twinkle ? kFairyCols[i % 4] : rgb565(110, 106, 94);
                c.fillCircle(lxs[i], lys[i], twinkle ? 2 : 1, lc);
            }
        }

        // If Sprout is asleep, draw Sprout cozily tucked right inside the log doorway!
        if (anim.isSleeping) {
            drawSleepingSproutInDoor(c, doorX, doorTopY + 26, pal, anim, now);
        }

        // Little wooden doorstep
        c.fillRoundRect(doorX - 18, 189, 36, 5, 2, rgb565(168, 132, 96));
    }

    void drawSleepingSproutInDoor(BandCanvas& c, int cx, int cy, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        int by = cy + anim.bobY;
        // Cozy stem/face peeking up
        c.fillRoundRect(cx - 12, by - 4, 24, 18, 8, pal.stemMain);

        // Sprout's cozy mushroom cap sitting snugly with slim underside gills
        c.fillEllipse(cx, by - 6, 17, 3, pal.capUnder);
        c.fillEllipse(cx, by - 11, 20, 9, pal.capDark);
        c.fillEllipse(cx, by - 12, 19, 8, pal.capMain);
        c.fillCircle(cx - 8, by - 13, 3, pal.capSpot);
        c.fillCircle(cx + 7, by - 14, 3, pal.capSpot);
        c.fillCircle(cx, by - 17, 2, pal.capSpot);

        // Peaceful closed sleeping eyes (u  u)
        c.drawLine(cx - 7, by + 1, cx - 3, by + 1, pal.eyeDark);
        c.drawLine(cx - 6, by + 2, cx - 4, by + 2, pal.eyeDark);
        c.drawLine(cx + 3, by + 1, cx + 7, by + 1, pal.eyeDark);
        c.drawLine(cx + 4, by + 2, cx + 6, by + 2, pal.eyeDark);

        // Rosy cheeks (extra warm if recently petted while sleeping!)
        c.fillEllipse(cx - 9, by + 4, 3, 2, pal.blush);
        c.fillEllipse(cx + 9, by + 4, 3, 2, pal.blush);

        // Cute little leaf blanket tucked over Sprout!
        c.fillRoundRect(cx - 17, by + 6, 34, 12, 6, pal.mossLight);
        c.drawLine(cx - 12, by + 11, cx + 12, by + 11, pal.mossDark);

        // Floating animated "z  Z" bubbles!
        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(rgb565(242, 236, 206));
        for (int i = 0; i < 2; i++) {
            float p = fmodf(anim.tSec * 0.45f + i * 0.5f, 1.0f);
            int zx = cx + 10 + (int)(p * 14.0f) + (int)(sinf(p * 6.0f) * 3.0f);
            int zy = by - 22 - (int)(p * 28.0f);
            c.drawString((i == 0) ? "z" : "Z", zx, zy, (i == 0) ? 2 : 2);
        }
    }

    // --- Swirling Background Tornado Funnel ---
    void drawTornadoFunnel(BandCanvas& c, const FrameAnim& anim) {
        int baseX = 114 + (int)(sinf(anim.tSec * 1.6f) * 14.0f);
        uint16_t funDark = rgb565(64, 78, 76);
        uint16_t funMid = rgb565(102, 118, 114);
        uint16_t funHi = rgb565(146, 162, 156);

        for (int i = 0; i < 11; i++) {
            float frac = i / 10.0f;
            int y = 50 + i * 10;
            int wobble = (int)(sinf(anim.tSec * 7.5f - i * 0.65f) * (3.0f + frac * 7.0f));
            int rx = (int)(32.0f * (1.0f - frac * 0.80f));
            int cx = baseX + wobble;
            c.fillEllipse(cx, y, rx, 5, (i % 2 == 0) ? funDark : funMid);
            if (rx > 8) {
                int sw = (int)(sinf(anim.tSec * 11.0f + i) * (rx * 0.45f));
                c.drawFastHLine(cx + sw - rx / 3, y, rx / 2, funHi);
            }
        }
        int dustX = baseX + (int)(sinf(anim.tSec * 7.5f - 6.5f) * 9.0f);
        c.fillEllipse(dustX - 10, 154, 14, 6, funMid);
        c.fillEllipse(dustX + 10, 155, 13, 5, funDark);
        c.fillEllipse(dustX, 152, 12, 5, funHi);

        for (int i = 0; i < 6; i++) {
            float ang = anim.tSec * 5.2f + i * 1.15f;
            float hFrac = (i % 3) * 0.3f + 0.2f;
            int orbitR = (int)(26.0f - hFrac * 10.0f);
            int lx = baseX + (int)(cosf(ang) * orbitR);
            int ly = 68 + (int)(hFrac * 78.0f) + (int)(sinf(ang) * 4.0f);
            c.fillEllipse(lx, ly, 3, 2, (i % 2 == 0) ? rgb565(94, 156, 84) : rgb565(132, 108, 82));
        }
    }

    // --- Dramatic Jagged Lightning Bolt ---
    void drawLightningBolt(BandCanvas& c, int topX, int topY) {
        uint16_t glow = rgb565(255, 240, 150);
        uint16_t core = rgb565(255, 255, 236);
        int pts[6][2] = {
            {topX, topY},
            {topX - 12, topY + 28},
            {topX + 4, topY + 34},
            {topX - 16, topY + 72},
            {topX - 2, topY + 76},
            {topX - 20, topY + 112}
        };
        for (int i = 0; i < 5; i++) {
            for (int dx = -2; dx <= 2; dx++) {
                c.drawLine(pts[i][0] + dx, pts[i][1], pts[i + 1][0] + dx, pts[i + 1][1], glow);
            }
            c.drawLine(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], core);
            c.drawLine(pts[i][0] + 1, pts[i][1], pts[i + 1][0] + 1, pts[i + 1][1], core);
        }
        c.drawLine(pts[2][0], pts[2][1], pts[2][0] + 14, pts[2][1] + 24, glow);
        c.drawLine(pts[2][0] + 1, pts[2][1], pts[2][0] + 15, pts[2][1] + 24, core);
    }

    void drawSproutArm(BandCanvas& c, int shX, int shY, int hx, int hy, int r, const ThemePalette& pal) {
        const int steps = 5;
        for (int i = 0; i <= steps; i++) {
            int px = shX + ((hx - shX) * i) / steps;
            int py = shY + ((hy - shY) * i) / steps;
            c.fillCircle(px, py + 1, r + 1, pal.stemShadow);
        }
        for (int i = 0; i <= steps; i++) {
            int px = shX + ((hx - shX) * i) / steps;
            int py = shY + ((hy - shY) * i) / steps;
            c.fillCircle(px, py, r, pal.stemMain);
        }
    }

    // --- Scaled Silly Sprout (used during Windy fly-away & waddle-run-back skit!) ---
    void drawSproutScaled(BandCanvas& c, int cx, int cy, float sc, const ThemePalette& pal, bool panicked, bool running, float tSec) {
        auto S = [sc](float v) -> int { return max(1, (int)roundf(v * sc)); };
        int x = cx;
        int y = cy;

        if (!panicked) {
            c.fillEllipse(x, y + S(32), S(24), S(6), pal.mossDark);
        }

        int kick = (int)(sinf(tSec * (running ? 26.0f : 20.0f)) * S(5));
        c.fillEllipse(x - S(10), y + S(29) + kick, S(6), S(4), pal.stemShadow);
        c.fillEllipse(x + S(10), y + S(29) - kick, S(6), S(4), pal.stemShadow);

        int sw = S(42), sh = S(38);
        c.fillRoundRect(x - sw / 2, y - S(14), sw, sh, S(15), pal.stemMain);

        int armY = panicked ? (y - S(6) + kick) : (y + S(8) - kick / 2);
        int armY2 = panicked ? (y - S(6) - kick) : (y + S(8) + kick / 2);
        int shOff = sw / 2 - S(5);
        int handOff = sw / 2 + S(3);
        int shY = y + S(10);
        int ar = max(2, S(4));
        // Left & right connected arms
        for (int i = 0; i <= 4; i++) {
            c.fillCircle((x - shOff) + ((-(handOff - shOff)) * i) / 4, shY + ((armY - shY) * i) / 4, ar, pal.stemMain);
            c.fillCircle((x + shOff) + ((handOff - shOff) * i) / 4, shY + ((armY2 - shY) * i) / 4, ar, pal.stemMain);
        }

        int capTilt = panicked ? S(4) : (running ? -S(3) : 0);
        int capY = y - S(27);
        c.fillEllipse(x + capTilt, y - S(8), S(36), S(5), pal.capUnder);
        c.fillEllipse(x + capTilt, capY + S(2), S(45), S(20), pal.capDark);
        c.fillEllipse(x + capTilt, capY, S(43), S(19), pal.capMain);
        c.fillEllipse(x + capTilt - S(19), capY - S(2), S(7), S(5), pal.capSpot);
        c.fillEllipse(x + capTilt + S(18), capY - S(3), S(8), S(6), pal.capSpot);
        c.fillEllipse(x + capTilt, capY - S(11), S(8), S(5), pal.capSpot);

        int fy = y + S(7);
        int ex = S(8);
        c.fillEllipse(x - S(14), fy + S(5), S(4), S(2), pal.blush);
        c.fillEllipse(x + S(14), fy + S(5), S(4), S(2), pal.blush);

        if (panicked) {
            c.drawLine(x - ex - S(3), fy - S(3), x - ex + S(2), fy, pal.eyeDark);
            c.drawLine(x - ex + S(2), fy, x - ex - S(3), fy + S(3), pal.eyeDark);
            c.drawLine(x + ex + S(3), fy - S(3), x + ex - S(2), fy, pal.eyeDark);
            c.drawLine(x + ex - S(2), fy, x + ex + S(3), fy + S(3), pal.eyeDark);
            c.drawCircle(x, fy + S(7), max(2, S(3)), pal.eyeDark);
        } else {
            int er = max(2, S(4));
            c.fillCircle(x - ex, fy, er, pal.eyeDark);
            c.fillCircle(x + ex, fy, er, pal.eyeDark);
            c.drawPixel(x - ex - 1, fy - 1, 0xFFFF);
            c.drawPixel(x + ex - 1, fy - 1, 0xFFFF);
            c.drawFastHLine(x - S(3), fy + S(7), S(6), pal.eyeDark);
        }
    }

    // --- Cute Accessories & Seasonal Hats on Sprout's Cap ---
    void drawAccessory(BandCanvas& c, int x, int capY, AccessoryPref acc, const ThemePalette& pal, float tSec) {
        if (acc == AccessoryPref::None) return;

        if (acc == AccessoryPref::Leaf) {
            // Adorable bouncing sprout stem & two bright green leaves on top of cap!
            int wiggle = (int)(sinf(tSec * 3.5f) * 2.0f);
            int topY = capY - 24;
            c.drawLine(x, topY + 3, x + wiggle, topY - 12, rgb565(82, 148, 72));
            c.drawLine(x + 1, topY + 3, x + 1 + wiggle, topY - 12, rgb565(82, 148, 72));
            c.fillEllipse(x - 7 + wiggle, topY - 11, 7, 4, rgb565(122, 198, 96));
            c.fillEllipse(x + 8 + wiggle, topY - 13, 8, 4, rgb565(142, 214, 108));
        } else if (acc == AccessoryPref::Flower) {
            // Pastel cottagecore flower crown curving across Sprout's cap!
            int fy = capY - 16;
            c.drawLine(x - 24, fy + 5, x + 24, fy + 5, rgb565(94, 158, 86));
            c.drawLine(x - 24, fy + 6, x + 24, fy + 6, rgb565(74, 128, 68));
            static const int fxs[4] = {-18, -6, 6, 18};
            static const int fys[4] = {4, 1, 1, 4};
            uint16_t cols[4] = {
                rgb565(254, 192, 210), rgb565(254, 232, 134),
                rgb565(212, 186, 250), rgb565(255, 246, 232)
            };
            for (int i = 0; i < 4; i++) {
                int px = x + fxs[i], py = fy + fys[i];
                c.fillCircle(px - 3, py, 3, cols[i]);
                c.fillCircle(px + 3, py, 3, cols[i]);
                c.fillCircle(px, py - 3, 3, cols[i]);
                c.fillCircle(px, py + 3, 3, cols[i]);
                c.fillCircle(px, py, 2, rgb565(248, 196, 76));
            }
        } else if (acc == AccessoryPref::Bow) {
            // Sweet kawaii ribbon bow perched jauntily on the right side of the cap
            int bx = x + 20, by = capY - 17;
            uint16_t bowCol = rgb565(252, 224, 132);
            uint16_t bowDark = rgb565(222, 178, 76);
            c.fillEllipse(bx - 8, by - 1, 8, 5, bowDark);
            c.fillEllipse(bx + 8, by + 2, 8, 5, bowDark);
            c.fillEllipse(bx - 8, by - 2, 7, 4, bowCol);
            c.fillEllipse(bx + 8, by + 1, 7, 4, bowCol);
            c.fillCircle(bx, by, 4, bowDark);
            c.fillCircle(bx, by, 3, rgb565(255, 242, 184));
        } else if (acc == AccessoryPref::Witch) {
            // Cozy little plum-charcoal witch hat with golden band & buckle!
            int wy = capY - 17;
            uint16_t hatDark = rgb565(56, 42, 74);
            uint16_t hatMid = rgb565(78, 58, 102);
            c.fillEllipse(x, wy + 2, 34, 7, hatDark);
            c.fillTriangle(x - 20, wy + 1, x + 20, wy + 1, x + 4, wy - 30, hatMid);
            c.fillTriangle(x + 4, wy - 30, x + 15, wy - 24, x + 8, wy - 16, hatDark);
            // Gold band & tiny buckle
            c.fillRect(x - 16, wy - 4, 32, 4, rgb565(238, 194, 82));
            c.drawRect(x - 4, wy - 5, 8, 6, rgb565(255, 236, 152));
        } else if (acc == AccessoryPref::Beanie) {
            // Cozy winter knit beanie / festive Santa cap with cream cuff & bouncy pom-pom!
            int by = capY - 17;
            uint16_t knit = rgb565(198, 56, 62);
            uint16_t knitHi = rgb565(228, 86, 92);
            uint16_t fluff = rgb565(254, 248, 238);
            c.fillTriangle(x - 22, by, x + 20, by, x + 6, by - 25, knit);
            c.fillCircle(x, by - 8, 16, knit);
            c.fillCircle(x - 4, by - 12, 9, knitHi);
            // Fluffy cream trim cuff
            c.fillRoundRect(x - 25, by - 3, 50, 9, 5, fluff);
            // Cute drooping pom-pom!
            int pomX = x + 16 + (int)(sinf(tSec * 2.6f) * 1.5f);
            c.fillCircle(pomX, by - 21, 6, fluff);
        } else if (acc == AccessoryPref::Crown) {
            // Golden Friendship Crown (unlocked at 100 pats!)
            int cy = capY - 21;
            uint16_t gold = rgb565(250, 206, 78);
            uint16_t goldDark = rgb565(204, 154, 44);
            c.fillRect(x - 16, cy - 2, 32, 9, goldDark);
            c.fillRect(x - 15, cy - 1, 30, 7, gold);
            c.fillTriangle(x - 16, cy - 2, x - 6, cy - 2, x - 14, cy - 15, gold);
            c.fillTriangle(x - 6, cy - 2, x + 6, cy - 2, x, cy - 18, gold);
            c.fillTriangle(x + 6, cy - 2, x + 16, cy - 2, x + 14, cy - 15, gold);
            c.fillCircle(x, cy + 2, 2, rgb565(244, 88, 108));
            c.fillCircle(x - 9, cy + 2, 1, rgb565(104, 212, 248));
            c.fillCircle(x + 9, cy + 2, 1, rgb565(132, 224, 146));
            c.fillCircle(x, cy - 18, 2, rgb565(255, 242, 174));
        } else if (acc == AccessoryPref::Frog) {
            // Adorable tiny green froggy friend perched right on top!
            int bob = (int)(sinf(tSec * 2.8f) * 1.2f);
            int fy = capY - 22 + bob;
            uint16_t frogMain = rgb565(108, 186, 94);
            uint16_t frogDark = rgb565(72, 134, 64);
            uint16_t frogHi = rgb565(146, 214, 122);
            // Tiny frog eye bumps
            c.fillCircle(x - 7, fy - 7, 5, frogDark);
            c.fillCircle(x + 7, fy - 7, 5, frogDark);
            c.fillCircle(x - 7, fy - 7, 4, frogMain);
            c.fillCircle(x + 7, fy - 7, 4, frogMain);
            // Plump little frog body
            c.fillEllipse(x, fy + 1, 13, 8, frogDark);
            c.fillEllipse(x, fy, 12, 7, frogMain);
            c.fillEllipse(x, fy - 3, 7, 3, frogHi);
            // Cute blinking frog eyes
            bool fBlink = (sinf(tSec * 1.7f) > 0.94f);
            if (fBlink) {
                c.drawFastHLine(x - 9, fy - 7, 4, 0xFFFF);
                c.drawFastHLine(x + 5, fy - 7, 4, 0xFFFF);
            } else {
                c.fillCircle(x - 7, fy - 7, 2, 0xFFFF);
                c.fillCircle(x + 7, fy - 7, 2, 0xFFFF);
                c.drawPixel(x - 7, fy - 7, pal.eyeDark);
                c.drawPixel(x + 7, fy - 7, pal.eyeDark);
            }
            // Rosy cheeks & tiny frog smile
            c.fillEllipse(x - 7, fy + 1, 2, 1, rgb565(248, 152, 174));
            c.fillEllipse(x + 7, fy + 1, 2, 1, rgb565(248, 152, 174));
            c.drawFastHLine(x - 2, fy + 2, 5, frogDark);
        } else if (acc == AccessoryPref::Beret) {
            // Cozy tilted cottagecore artist beret with tiny stem
            int by = capY - 19;
            uint16_t beretDark = rgb565(168, 84, 96);
            uint16_t beretMain = rgb565(222, 124, 134);
            uint16_t beretHi = rgb565(246, 168, 176);
            c.fillRoundRect(x - 17, by, 34, 6, 3, beretDark);
            c.fillEllipse(x - 2, by - 4, 22, 9, beretDark);
            c.fillEllipse(x - 2, by - 5, 21, 8, beretMain);
            c.fillEllipse(x - 7, by - 8, 9, 3, beretHi);
            // Tiny beret top nub/stem
            c.drawLine(x - 2, by - 12, x + 2, by - 18, beretDark);
            c.drawLine(x - 1, by - 12, x + 3, by - 18, beretDark);
        } else if (acc == AccessoryPref::Halo) {
            // Soft floating golden angel halo with gentle sparkles
            int hy = capY - 30 + (int)(sinf(tSec * 3.0f) * 2.0f);
            uint16_t glow = rgb565(254, 236, 152);
            uint16_t core = rgb565(255, 214, 72);
            c.drawEllipse(x, hy, 18, 6, glow);
            c.drawEllipse(x, hy, 17, 5, core);
            c.drawEllipse(x, hy + 1, 16, 4, glow);
            if (((int)(tSec * 4.0f) % 2) == 0) {
                c.drawPixel(x - 20, hy - 2, 0xFFFF);
                c.drawPixel(x + 20, hy + 1, 0xFFFF);
            } else {
                c.drawPixel(x - 16, hy + 5, 0xFFFF);
                c.drawPixel(x + 17, hy - 4, 0xFFFF);
            }
        } else if (acc == AccessoryPref::Cowboy) {
            // Cute woodland-suede cowboy hat with golden band
            int cy = capY - 17;
            uint16_t hatDark = rgb565(122, 76, 44);
            uint16_t hatBrim = rgb565(162, 108, 66);
            uint16_t hatCrown = rgb565(188, 132, 82);
            uint16_t band = rgb565(242, 198, 86);
            c.fillEllipse(x, cy + 1, 31, 6, hatDark);
            c.fillEllipse(x, cy, 29, 5, hatBrim);
            // Curled brim sides
            c.fillEllipse(x - 24, cy - 3, 6, 4, hatBrim);
            c.fillEllipse(x + 24, cy - 3, 6, 4, hatBrim);
            // Dented crown
            c.fillRoundRect(x - 15, cy - 17, 30, 18, 6, hatDark);
            c.fillRoundRect(x - 14, cy - 16, 28, 17, 5, hatCrown);
            c.fillEllipse(x, cy - 16, 7, 3, hatDark);
            // Golden hatband + tiny star badge
            c.fillRect(x - 14, cy - 4, 28, 4, band);
            c.fillCircle(x, cy - 2, 2, 0xFFFF);
        }
    }

    void drawMusicNote(BandCanvas& c, int cx, int cy, uint16_t col) {
        c.fillEllipse(cx, cy + 4, 3, 2, col);
        c.drawFastVLine(cx + 2, cy - 5, 9, col);
        c.drawFastVLine(cx + 3, cy - 5, 9, col);
        c.drawLine(cx + 3, cy - 5, cx + 7, cy - 3, col);
        c.drawLine(cx + 3, cy - 4, cx + 7, cy - 2, col);
    }

    // --- Cute Wild Forest Strawberry Treat ---
    void drawTreatBerry(BandCanvas& c, int bx, int by) {
        uint16_t berry = rgb565(236, 72, 92);
        uint16_t berryHi = rgb565(252, 134, 146);
        uint16_t leaf = rgb565(94, 186, 88);
        c.fillCircle(bx, by, 5, berry);
        c.fillTriangle(bx - 5, by + 1, bx + 5, by + 1, bx, by + 8, berry);
        c.fillEllipse(bx - 2, by - 4, 3, 2, leaf);
        c.fillEllipse(bx + 2, by - 4, 3, 2, leaf);
        c.drawPixel(bx - 2, by - 1, berryHi);
        c.drawPixel(bx - 2, by + 2, rgb565(254, 244, 210));
        c.drawPixel(bx + 2, by + 1, rgb565(254, 244, 210));
        c.drawPixel(bx, by + 4, rgb565(254, 244, 210));
    }

    // --- Cozy Headset & Boom Mic for "On Air" / Discord & Call Mode ---
    void drawHeadphones(BandCanvas& c, int x, int capX, int capY, int faceY, bool mini) {
        uint16_t bandCol = rgb565(46, 48, 58);
        uint16_t cupOuter = rgb565(40, 42, 52);
        uint16_t cupPad = rgb565(82, 86, 98);
        uint16_t accent = rgb565(228, 72, 78);

        if (mini) {
            // Upper headband arc hugging mini Sprout's smooth plump cap
            int prevX = capX - 22, prevY = capY + 2;
            for (int i = 1; i <= 14; i++) {
                float a = 3.1415926f + (3.1415926f * i) / 14.0f;
                int px = capX + (int)roundf(cosf(a) * 22.0f);
                int py = capY + 2 + (int)roundf(sinf(a) * 12.0f);
                c.drawLine(prevX, prevY, px, py, bandCol);
                c.drawLine(prevX, prevY - 1, px, py - 1, bandCol);
                prevX = px;
                prevY = py;
            }
            c.fillRoundRect(capX - 25, capY - 3, 5, 9, 2, cupOuter);
            c.fillRoundRect(capX + 20, capY - 3, 5, 9, 2, cupOuter);
            c.fillRect(capX - 24, capY - 1, 2, 5, accent);
            c.fillRect(capX + 22, capY - 1, 2, 5, accent);
            // Tiny boom mic
            c.drawLine(capX - 22, capY + 5, x - 5, faceY + 3, bandCol);
            c.fillCircle(x - 4, faceY + 3, 1, accent);
            return;
        }

        // Upper headband arch hugging the smooth mushroom cap dome (never crosses face)
        int cy = capY + 2;
        for (int t = 0; t < 4; t++) {
            int prevX = capX - (46 + (t == 3 ? 1 : 0));
            int prevY = cy;
            for (int i = 1; i <= 18; i++) {
                float a = 3.1415926f + (3.1415926f * i) / 18.0f;
                int px = capX + (int)roundf(cosf(a) * (46.0f + (t == 3 ? 1.0f : 0.0f)));
                int py = cy + (int)roundf(sinf(a) * (23.0f + t * 0.8f));
                c.drawLine(prevX, prevY, px, py, (t == 2) ? cupPad : bandCol);
                prevX = px;
                prevY = py;
            }
        }
        // Soft padded top cushion on headband
        c.fillRoundRect(capX - 14, capY - 24, 28, 5, 2, cupOuter);
        c.fillRoundRect(capX - 11, capY - 23, 22, 2, 1, cupPad);

        // Left & right plush earcups perched on the sides of Sprout's cap
        c.fillRoundRect(capX - 51, capY - 6, 10, 19, 4, cupOuter);
        c.fillRoundRect(capX - 44, capY - 4, 4, 15, 2, cupPad);
        c.fillRoundRect(capX - 49, capY - 1, 3, 9, 1, accent);

        c.fillRoundRect(capX + 41, capY - 6, 10, 19, 4, cupOuter);
        c.fillRoundRect(capX + 40, capY - 4, 4, 15, 2, cupPad);
        c.fillRoundRect(capX + 46, capY - 1, 3, 9, 1, accent);

        // Curved boom microphone reaching near Sprout's smile with glowing tip
        c.drawLine(capX - 46, capY + 10, capX - 34, faceY + 8, bandCol);
        c.drawLine(capX - 45, capY + 10, capX - 33, faceY + 8, bandCol);
        c.drawLine(capX - 34, faceY + 8, x - 11, faceY + 10, bandCol);
        c.drawLine(capX - 34, faceY + 9, x - 11, faceY + 11, bandCol);
        c.fillCircle(x - 9, faceY + 10, 2, accent);
    }

    // --- Sprout the Kawaii Mushroom Sprite (Awake in Meadow) ---
    void drawSproutAwake(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, const FrameAnim& anim, const SproutRuntime& rt, bool mini = false) {
        if (mini) {
            // Compact mini Sprout for Clock & Potions modes (eyes cleanly below sculpted cap)
            int x = cx + anim.shiverX + anim.danceSwayX;
            int y = baseY + anim.bobY;
            c.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
            // Stem with subtle shadow
            c.fillRoundRect(x - 12, y - 5, 24, 19, 7, pal.stemShadow);
            c.fillRoundRect(x - 11, y - 6, 22, 19, 7, pal.stemMain);
            // Feet
            bool beatSide = sinf(anim.tSec * 6.5f) > 0.0f;
            int mLiftL = anim.isDancing ? (beatSide ? -2 : 0) : 0;
            int mLiftR = anim.isDancing ? (beatSide ? 0 : -2) : 0;
            c.fillCircle(x - 6, y + 12 + mLiftL, 3, pal.stemShadow);
            c.fillCircle(x + 6, y + 12 + mLiftR, 3, pal.stemShadow);
            // Slim tucked-in underside gills separating cap and face
            int mCapX = x + (anim.isDancing ? (anim.danceSwayX / 2) : 0);
            int mCapY = y - 15;
            c.fillEllipse(mCapX, y - 6, 18, 3, pal.capUnder);
            // Smooth plump mini mushroom cap dome
            c.fillEllipse(mCapX, mCapY + 1, 23, 11, pal.capDark);
            c.fillEllipse(mCapX, mCapY, 22, 10, pal.capMain);
            c.fillCircle(mCapX - 10, mCapY - 2, 3, pal.capSpot);
            c.fillCircle(mCapX + 9, mCapY - 2, 3, pal.capSpot);
            c.fillCircle(mCapX, mCapY - 6, 2, pal.capSpot);
            if (anim.isDancing) {
                uint16_t nCols[2] = {rgb565(254, 216, 118), rgb565(248, 134, 168)};
                for (int i = 0; i < 2; i++) {
                    float p = fmodf(anim.tSec * 0.85f + i * 0.5f, 1.0f);
                    int nx = cx + (i == 0 ? -28 : 24) + (int)(sinf(anim.tSec * 4.0f + i * 2.0f) * 4.0f);
                    int ny = baseY - 12 - (int)(p * 22.0f);
                    drawMusicNote(c, nx, ny, nCols[i]);
                }
            }
            // Face cleanly centered below gills and above base
            int mFaceY = y + 3;
            if (anim.isSleeping) {
                c.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
                c.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
                c.s.setTextDatum(MC_DATUM);
                c.s.setTextColor(pal.clockSubtext);
                c.drawString("z", x + 18, mCapY - 9 - (int)(fmodf(anim.tSec * 8.0f, 10.0f)), 2);
            } else if (anim.isHappy) {
                c.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, pal.eyeDark);
                c.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, pal.eyeDark);
                c.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, pal.eyeDark);
                c.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, pal.eyeDark);
            } else if (anim.isBlinking) {
                c.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
                c.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
            } else {
                c.fillCircle(x - 5, mFaceY, 2, pal.eyeDark);
                c.fillCircle(x + 5, mFaceY, 2, pal.eyeDark);
                c.drawPixel(x - 6, mFaceY - 1, 0xFFFF);
                c.drawPixel(x + 4, mFaceY - 1, 0xFFFF);
            }
            c.fillEllipse(x - 8, mFaceY + 3, 2, 1, pal.blush);
            c.fillEllipse(x + 8, mFaceY + 3, 2, 1, pal.blush);
            c.drawFastHLine(x - 1, mFaceY + 4, 3, pal.eyeDark);
            if (anim.isOnAir) {
                drawHeadphones(c, x, mCapX, mCapY, mFaceY, true);
            }
            return;
        }

        // Full-size kawaii Sprout!
        int x = cx + anim.shiverX + anim.danceSwayX;
        int y = baseY + anim.bobY;
        int sx = anim.squashX;

        // Ground shadow on meadow
        c.fillEllipse(cx, baseY + 34, 28 - abs(anim.bobY) / 2, 7, pal.mossDark);

        // Tiny stubby feet
        int footLiftL = anim.isHappy ? -3 : 0;
        int footLiftR = anim.isHappy ? -2 : 0;
        if (anim.isDancing) {
            bool beatSide = sinf(anim.tSec * 6.5f) > 0.0f;
            footLiftL = beatSide ? -4 : 0;
            footLiftR = beatSide ? 0 : -4;
        }
        c.fillEllipse(x - 11, y + 30 + footLiftL, 7, 5, pal.stemShadow);
        c.fillEllipse(x + 11, y + 30 + footLiftR, 7, 5, pal.stemShadow);

        // Plump sculpted kawaii cream stem body
        c.fillRoundRect(x - 22 - sx, y - 12, 44 + sx * 2, 41, 16, pal.stemShadow);
        c.fillRoundRect(x - 20 - sx, y - 13, 40 + sx * 2, 38, 15, pal.stemMain);

        // Connected stubby kawaii arms anchored inside Sprout's stem body!
        int shL = x - 15 - sx;
        int shR = x + 15 + sx;
        int shY = y + 11;
        if (anim.isTornado) {
            drawSproutArm(c, shL, shY - 3, x - 26 - sx, y - 9, 5, pal);
            drawSproutArm(c, shR, shY - 3, x + 26 + sx, y - 9, 5, pal);
        } else if (anim.isHappy) {
            drawSproutArm(c, shL, shY - 2, x - 28 - sx, y + 1, 5, pal);
            drawSproutArm(c, shR, shY - 2, x + 28 + sx, y + 1, 5, pal);
        } else if (anim.hasBubble && rt.bubbleKind == BubbleKind::Hydrate) {
            drawSproutArm(c, shL, shY, x - 25 - sx, y + 14, 5, pal);
            drawSproutArm(c, shR, shY - 1, x + 29 + sx, y + 5, 5, pal);
            // Cute water droplet
            int dx = x + 34, dy = y - 2;
            c.fillCircle(dx, dy + 3, 6, rgb565(92, 194, 248));
            c.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, rgb565(92, 194, 248));
            c.fillCircle(dx - 2, dy + 2, 2, rgb565(214, 244, 255));
        } else if (anim.isDancing) {
            int wave = (int)(sinf(anim.tSec * 6.5f) * 8.0f);
            drawSproutArm(c, shL, shY - 1, x - 28 - sx, y + 7 - wave, 5, pal);
            drawSproutArm(c, shR, shY - 1, x + 28 + sx, y + 7 + wave, 5, pal);
        } else {
            drawSproutArm(c, shL, shY, x - 25 - sx, y + 15, 5, pal);
            drawSproutArm(c, shR, shY, x + 25 + sx, y + 15, 5, pal);
        }

        // Cozy knit scarf when chilly or snowy! (sits cleanly below smile and above feet)
        if (anim.isChilly) {
            c.fillRoundRect(x - 22 - sx, y + 19, 44 + sx * 2, 7, 3, pal.scarfA);
            for (int rx = x - 15; rx <= x + 15; rx += 8) {
                c.fillRect(rx, y + 19, 3, 7, pal.scarfB);
            }
            // Dangling scarf tail
            c.fillRoundRect(x + 8, y + 22, 9, 11, 3, pal.scarfA);
            c.fillRect(x + 8, y + 27, 9, 3, pal.scarfB);
        }

        // Slim tucked-in underside gills with subtle rib ticks
        int capX = x + (anim.isDancing ? (anim.danceSwayX / 2) : 0);
        c.fillEllipse(capX, y - 8, 38 + sx, 6, pal.capUnder);
        for (int gi = -24; gi <= 24; gi += 12) {
            c.drawLine(capX + gi, y - 6, capX + (gi * 4) / 5, y - 11, pal.stemShadow);
        }

        // Smooth plump single-curve mushroom cap dome (sits snugly above eyes)
        int capY = y - 27;
        c.fillEllipse(capX, capY + 2, 47 + sx, 22, pal.capDark);
        c.fillEllipse(capX, capY, 45 + sx, 21, pal.capMain);
        // Top soft highlight
        c.fillEllipse(capX - 7, capY - 10, 22, 8, pal.capHighlight);

        // Cute cream toadstool spots!
        c.fillEllipse(capX - 24, capY - 2, 8, 6, pal.capSpot);
        c.fillEllipse(capX + 22, capY - 3, 9, 6, pal.capSpot);
        c.fillEllipse(capX - 1, capY - 12, 9, 6, pal.capSpot);
        c.fillCircle(capX + 34, capY + 5, 4, pal.capSpot);
        c.fillCircle(capX - 35, capY + 5, 4, pal.capSpot);

        // Seasonal / Custom Accessory perched atop Sprout's cap!
        if (!anim.isRainy) {
            if (anim.isBirthday) {
                int py = capY - 19;
                c.fillTriangle(capX - 13, py, capX + 13, py, capX, py - 24, rgb565(248, 134, 172));
                c.drawLine(capX - 9, py - 7, capX + 8, py - 7, rgb565(254, 232, 126));
                c.drawLine(capX - 5, py - 14, capX + 4, py - 14, rgb565(138, 222, 248));
                c.fillCircle(capX, py - 25, 3, rgb565(255, 238, 134));
            } else {
                drawAccessory(c, capX, capY, anim.activeAcc, pal, anim.tSec);
            }
        }

        // Expressive Kawaii Face (cleanly below mushroom cap gills & above base!)
        int faceY = y + 7;
        int gx = anim.glanceX;

        // Rosy blush cheeks
        c.fillEllipse(x - 15, faceY + 6, 5, 3, pal.blush);
        c.fillEllipse(x + 15, faceY + 6, 5, 3, pal.blush);

        if (anim.isTornado || anim.lightningActive) {
            // Cute startled wide O_O eyes during tornado or lightning strike!
            c.fillCircle(x - 9, faceY, 6, 0xFFFF);
            c.fillCircle(x + 9, faceY, 6, 0xFFFF);
            c.drawCircle(x - 9, faceY, 6, pal.eyeDark);
            c.drawCircle(x + 9, faceY, 6, pal.eyeDark);
            c.fillCircle(x - 8, faceY, 3, pal.eyeDark);
            c.fillCircle(x + 10, faceY, 3, pal.eyeDark);
            c.drawPixel(x - 10, faceY - 2, 0xFFFF);
            c.drawPixel(x + 8, faceY - 2, 0xFFFF);
            c.drawCircle(x, faceY + 9, 3, pal.eyeDark);
        } else if (anim.isHappy) {
            // Joyful ^  ^ eyes
            for (int t = 0; t < 2; t++) {
                c.drawLine(x - 14, faceY + 2 + t, x - 9, faceY - 4 + t, pal.eyeDark);
                c.drawLine(x - 9, faceY - 4 + t, x - 4, faceY + 2 + t, pal.eyeDark);
                c.drawLine(x + 4, faceY + 2 + t, x + 9, faceY - 4 + t, pal.eyeDark);
                c.drawLine(x + 9, faceY - 4 + t, x + 14, faceY + 2 + t, pal.eyeDark);
            }
            // Big happy open smile
            c.fillCircle(x, faceY + 8, 4, pal.blush);
            c.drawCircle(x, faceY + 8, 4, pal.eyeDark);
            c.fillRect(x - 5, faceY + 3, 11, 5, pal.stemMain);
            c.drawFastHLine(x - 4, faceY + 7, 9, pal.eyeDark);
        } else if (anim.isSunnyWarm) {
            // Cool kawaii round sunglasses!
            uint16_t lens = rgb565(36, 36, 44);
            uint16_t frame = rgb565(250, 214, 96);
            c.fillCircle(x - 9, faceY, 7, frame);
            c.fillCircle(x + 9, faceY, 7, frame);
            c.fillCircle(x - 9, faceY, 5, lens);
            c.fillCircle(x + 9, faceY, 5, lens);
            c.drawFastHLine(x - 3, faceY - 1, 7, frame);
            c.drawFastHLine(x - 3, faceY, 7, frame);
            // Lens shine
            c.drawLine(x - 12, faceY - 2, x - 9, faceY - 4, 0xFFFF);
            c.drawLine(x + 6, faceY - 2, x + 9, faceY - 4, 0xFFFF);
            // Confident sweet smile
            c.drawLine(x - 4, faceY + 9, x, faceY + 11, pal.eyeDark);
            c.drawLine(x, faceY + 11, x + 4, faceY + 9, pal.eyeDark);
        } else {
            // Classic big glossy kawaii eyes
            if (anim.isBlinking) {
                c.drawFastHLine(x - 14, faceY, 9, pal.eyeDark);
                c.drawFastHLine(x - 13, faceY + 1, 7, pal.eyeDark);
                c.drawFastHLine(x + 5, faceY, 9, pal.eyeDark);
                c.drawFastHLine(x + 6, faceY + 1, 7, pal.eyeDark);
            } else {
                c.fillCircle(x - 9 + gx, faceY, 5, pal.eyeDark);
                c.fillCircle(x + 9 + gx, faceY, 5, pal.eyeDark);
                // Glossy white catchlights
                c.fillCircle(x - 11 + gx, faceY - 2, 1, 0xFFFF);
                c.fillCircle(x + 7 + gx, faceY - 2, 1, 0xFFFF);
                c.drawPixel(x - 7 + gx, faceY + 2, 0xFFFF);
                c.drawPixel(x + 11 + gx, faceY + 2, 0xFFFF);
            }
            // Sweet tiny "w" smile
            c.drawPixel(x - 3, faceY + 8, pal.eyeDark);
            c.drawPixel(x - 2, faceY + 9, pal.eyeDark);
            c.drawPixel(x - 1, faceY + 9, pal.eyeDark);
            c.drawPixel(x, faceY + 8, pal.eyeDark);
            c.drawPixel(x + 1, faceY + 9, pal.eyeDark);
            c.drawPixel(x + 2, faceY + 9, pal.eyeDark);
            c.drawPixel(x + 3, faceY + 8, pal.eyeDark);

            // Cute tiny wire-rimmed reading glasses during Focus Timer!
            if (anim.isFocusing) {
                uint16_t rim = rgb565(222, 178, 86);
                c.drawCircle(x - 9, faceY, 7, rim);
                c.drawCircle(x + 9, faceY, 7, rim);
                c.drawFastHLine(x - 2, faceY, 5, rim);
            }
        }

        // Cozy gaming headset & boom mic during "On Air" / Discord & Call Mode!
        if (anim.isOnAir) {
            drawHeadphones(c, x, capX, capY, faceY, false);
        }

        // Wild strawberry treat held while munching!
        if (anim.treatMunching) {
            int tx = x + 28, ty = y + 2 + (int)(sinf(anim.tSec * 14.0f) * 2.0f);
            drawTreatBerry(c, tx, ty);
        }

        // Idle Mini-Activities (tea, tiny book, watering wildflowers)
        if (anim.idleActivity == 1) {
            int mx = x + 28, my = y + 6;
            c.fillRoundRect(mx, my, 12, 12, 2, rgb565(246, 236, 214));
            c.drawRoundRect(mx + 10, my + 2, 5, 7, 2, rgb565(246, 236, 214));
            c.fillRect(mx + 2, my + 1, 8, 3, rgb565(168, 114, 72));
            for (int i = 0; i < 2; i++) {
                float p = fmodf(anim.tSec * 0.65f + i * 0.5f, 1.0f);
                int sx2 = mx + 4 + i * 4 + (int)(sinf(p * 6.0f + i) * 2.0f);
                int sy2 = my - 2 - (int)(p * 12.0f);
                c.fillCircle(sx2, sy2, 1, rgb565(244, 244, 240));
            }
        } else if (anim.idleActivity == 2) {
            int bx = x - 14, by = y + 16;
            c.fillRoundRect(bx - 1, by - 1, 30, 14, 2, rgb565(138, 86, 62));
            c.fillRect(bx + 1, by + 1, 12, 10, rgb565(254, 248, 232));
            c.fillRect(bx + 15, by + 1, 12, 10, rgb565(250, 242, 224));
            c.drawFastVLine(bx + 14, by + 1, 10, rgb565(164, 134, 108));
            c.drawFastHLine(bx + 3, by + 4, 8, rgb565(142, 128, 112));
            c.drawFastHLine(bx + 3, by + 7, 7, rgb565(142, 128, 112));
            c.drawFastHLine(bx + 17, by + 4, 8, rgb565(142, 128, 112));
        } else if (anim.idleActivity == 3) {
            int wx = x + 28, wy = y + 9;
            c.fillRoundRect(wx, wy, 12, 10, 2, rgb565(136, 178, 168));
            c.drawLine(wx + 11, wy + 5, wx + 18, wy + 1, rgb565(136, 178, 168));
            c.drawLine(wx + 11, wy + 6, wx + 18, wy + 2, rgb565(136, 178, 168));
            c.drawLine(wx + 18, wy + 1, wx + 20, wy + 4, rgb565(104, 148, 138));
            int dOff = (int)(fmodf(anim.tSec * 2.5f, 1.0f) * 14.0f);
            c.fillCircle(wx + 20, wy + 6 + dOff, 1, rgb565(120, 206, 250));
            c.fillCircle(wx + 23, wy + 9 + (dOff / 2), 1, rgb565(120, 206, 250));
        }

        // Cute green forest leaf umbrella when rainy!
        if (anim.isRainy) {
            int ux = x - 26;
            int uy = y - 64;
            // Wooden twig handle held by left hand
            c.drawLine(x - 24, y + 10, ux + 10, uy + 4, rgb565(126, 86, 52));
            c.drawLine(x - 23, y + 10, ux + 11, uy + 4, rgb565(126, 86, 52));
            // Big lush green umbrella leaf sheltering Sprout
            c.fillEllipse(x - 6, uy + 2, 34, 12, rgb565(64, 136, 72));
            c.fillEllipse(x - 6, uy, 32, 10, rgb565(98, 178, 96));
            c.drawLine(x - 34, uy + 1, x + 22, uy - 1, rgb565(146, 212, 134));
        }
    }

    // --- Speech Bubble / Hydration Overlay ---
    void drawSpeechBubble(BandCanvas& c, const SproutRuntime& rt, const ThemePalette& pal) {
        uint16_t bg = rgb565(254, 248, 236);
        uint16_t border = rgb565(132, 106, 84);
        uint16_t txtCol = rgb565(52, 40, 34);

        c.fillRoundRect(10, 8, 220, 48, 12, bg);
        c.drawRoundRect(10, 8, 220, 48, 12, border);
        c.drawRoundRect(11, 9, 218, 46, 11, border);
        // Speech tail pointing down toward Sprout
        c.fillTriangle(72, 55, 86, 55, 78, 65, bg);
        c.drawLine(72, 56, 78, 65, border);
        c.drawLine(86, 56, 78, 65, border);

        int textStartX = 20;
        if (rt.bubbleKind == BubbleKind::Hydrate) {
            c.fillCircle(26, 34, 6, rgb565(88, 190, 248));
            c.fillTriangle(21, 32, 31, 32, 26, 22, rgb565(88, 190, 248));
            c.fillCircle(24, 33, 2, rgb565(222, 246, 255));
            textStartX = 40;
        } else if (rt.bubbleKind == BubbleKind::Stretch) {
            c.fillCircle(26, 32, 6, pal.mossLight);
            c.fillCircle(26, 32, 3, rgb565(254, 236, 146));
            textStartX = 40;
        } else if (rt.bubbleKind == BubbleKind::Love) {
            drawHeart(c, 26, 30, 4, pal.heartColor);
            textStartX = 40;
        }

        // Zero-heap 2-line word wrap on stack buffers
        const char* src = rt.bubbleText;
        int len = (int)strlen(src);
        int maxChars = (textStartX > 30) ? 23 : 27;
        char line1[32] = "";
        char line2[32] = "";

        if (len <= maxChars) {
            memcpy(line1, src, len);
            line1[len] = '\0';
        } else {
            int split = -1;
            for (int i = maxChars; i > 0; i--) {
                if (src[i] == ' ') {
                    split = i;
                    break;
                }
            }
            if (split <= 0) split = maxChars;
            memcpy(line1, src, split);
            line1[split] = '\0';

            const char* rest = src + split;
            while (*rest == ' ') rest++;
            int restLen = (int)strlen(rest);
            if (restLen <= maxChars) {
                memcpy(line2, rest, restLen);
                line2[restLen] = '\0';
            } else {
                memcpy(line2, rest, maxChars - 2);
                line2[maxChars - 2] = '.';
                line2[maxChars - 1] = '.';
                line2[maxChars] = '\0';
            }
        }

        c.s.setTextDatum(ML_DATUM);
        c.s.setTextColor(txtCol);
        if (line2[0] == '\0') {
            c.drawString(line1, textStartX, 32, 2);
        } else {
            c.drawString(line1, textStartX, 23, 2);
            c.drawString(line2, textStartX, 41, 2);
        }
    }

    // --- Helper: format "<myName> & <peerName>" cleanly to fit 240px header in Font 2 ---
    static void formatHostingHeader(const char* myName, const char* peerName, char* out, size_t outSize) {
        const char* a = (myName && myName[0]) ? myName : "Sprout";
        const char* b = (peerName && peerName[0]) ? peerName : "Friend";
        size_t la = strlen(a);
        size_t lb = strlen(b);
        if (la + lb + 3 <= 28) {
            snprintf(out, outSize, "%s & %s", a, b);
        } else {
            snprintf(out, outSize, "%.12s & %.12s", a, b);
        }
    }

    // --- Helper: persistent nickname pill under visiting buddy sprite ---
    void drawVisitorNamePill(BandCanvas& c, int cx, int cy, const char* name, const ThemePalette& vPal) {
        char nm[19];
        const char* src = (name && name[0]) ? name : "Friend";
        strncpy(nm, src, sizeof(nm) - 1);
        nm[sizeof(nm) - 1] = '\0';
        int len = (int)strlen(nm);
        int w = constrain(len * 7 + 16, 46, 152);
        int x = constrain(cx - w / 2, 6, SCREEN_W - w - 6);
        int y = cy - 9;
        c.fillRoundRect(x, y, w, 18, 9, rgb565(30, 42, 36));
        c.drawRoundRect(x, y, w, 18, 9, vPal.capHighlight);
        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(rgb565(254, 248, 232));
        c.drawString(nm, x + w / 2, cy, 2);
    }

    // --- SCENE 1: Sprout's Cozy Cottagecore Log-Home Scene ---
    // --- Visiting Signpost (when Sprout is away visiting a buddy) ---
    void drawVisitSignpost(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, const SproutRuntime& rt, const FrameAnim& anim, bool mini = false) {
        if (mini) {
            char buf[34];
            snprintf(buf, sizeof(buf), "Visiting %s", rt.peerName[0] ? rt.peerName : "friend");
            int w = constrain((int)strlen(buf) * 7 + 20, 120, 218);
            c.fillRoundRect(cx - w / 2, baseY - 12, w, 24, 10, rgb565(98, 66, 44));
            c.drawRoundRect(cx - w / 2, baseY - 12, w, 24, 10, rgb565(204, 166, 122));
            c.s.setTextDatum(MC_DATUM);
            c.s.setTextColor(rgb565(254, 244, 222));
            c.drawString(buf, cx, baseY, 2);
            return;
        }
        // Wooden post planted in meadow grass (shifted slightly left to stay clear of log home at x=128)
        c.fillEllipse(cx, baseY + 34, 18, 5, pal.mossDark);
        c.fillRoundRect(cx - 4, baseY - 12, 8, 46, 2, rgb565(126, 86, 56));
        c.drawFastVLine(cx - 2, baseY - 10, 42, rgb565(156, 114, 78));
        // Pointed wooden sign board (fits up to 16 chars cleanly)
        uint16_t boardDark = rgb565(96, 64, 42);
        uint16_t boardMain = rgb565(168, 122, 82);
        uint16_t boardTrim = rgb565(214, 178, 136);
        int bx = cx - 54;
        int bw = 104;
        c.fillRoundRect(bx, baseY - 22, bw, 34, 6, boardDark);
        c.fillRoundRect(bx + 2, baseY - 20, bw - 4, 30, 5, boardMain);
        c.fillTriangle(bx + bw - 4, baseY - 18, bx + bw + 8, baseY - 5, bx + bw - 4, baseY + 8, boardDark);
        c.fillTriangle(bx + bw - 5, baseY - 16, bx + bw + 4, baseY - 5, bx + bw - 5, baseY + 6, boardMain);
        c.drawFastHLine(bx + 8, baseY - 18, bw - 20, boardTrim);
        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(rgb565(254, 246, 226));
        c.drawString("Visiting", bx + bw / 2, baseY - 11, 2);
        c.s.setTextColor(rgb565(254, 226, 142));
        char nm[19];
        const char* src = rt.peerName[0] ? rt.peerName : "friend";
        size_t slen = strlen(src);
        if (slen > 16) {
            memcpy(nm, src, 14);
            nm[14] = '.';
            nm[15] = '.';
            nm[16] = '\0';
        } else {
            memcpy(nm, src, slen + 1);
        }
        c.drawString(nm, bx + bw / 2, baseY + 2, 2);
        // Tiny bobbing heart above signpost
        int hy = baseY - 34 + (int)(sinf(anim.tSec * 3.0f) * 3.0f);
        drawHeart(c, cx, hy, 4, pal.heartColor);
    }

    // Track active theme for character coat lookup inside renderFrame
    ThemeId _activeTheme = ThemeId::Classic;

    void drawTintedArm(BandCanvas& c, int shX, int shY, int hx, int hy, int r, uint16_t col) {
        const int steps = 5;
        for (int i = 0; i <= steps; i++) {
            int px = shX + ((hx - shX) * i) / steps;
            int py = shY + ((hy - shY) * i) / steps;
            c.fillCircle(px, py, r, col);
        }
    }

    void drawTreatProp(BandCanvas& c, CharacterId ch, int bx, int by) {
        if (ch == CharacterId::Bunny) {
            // Crisp little orange carrot with leafy green top
            c.fillTriangle(bx - 5, by - 3, bx + 5, by - 3, bx, by + 9, rgb565(244, 142, 54));
            c.fillEllipse(bx, by - 3, 5, 3, rgb565(244, 142, 54));
            c.drawFastHLine(bx - 3, by, 4, rgb565(204, 106, 36));
            c.drawFastHLine(bx - 1, by + 4, 3, rgb565(204, 106, 36));
            c.fillEllipse(bx - 2, by - 7, 2, 4, rgb565(96, 186, 86));
            c.fillEllipse(bx + 2, by - 7, 2, 4, rgb565(124, 210, 106));
        } else if (ch == CharacterId::Raccoon) {
            // Cozy golden chocolate-chip cookie
            c.fillCircle(bx, by + 1, 6, rgb565(214, 162, 98));
            c.fillCircle(bx, by, 6, rgb565(236, 186, 118));
            c.drawPixel(bx - 2, by - 2, rgb565(92, 54, 32));
            c.drawPixel(bx + 2, by - 1, rgb565(92, 54, 32));
            c.drawPixel(bx - 1, by + 2, rgb565(92, 54, 32));
            c.drawPixel(bx + 3, by + 3, rgb565(92, 54, 32));
            c.drawPixel(bx, by - 3, rgb565(254, 224, 168));
        } else if (ch == CharacterId::Dog) {
            // Cute cream dog bone treat
            uint16_t boneDark = rgb565(214, 198, 168);
            uint16_t boneMain = rgb565(252, 246, 232);
            c.fillCircle(bx - 6, by - 2, 3, boneDark);
            c.fillCircle(bx - 6, by + 3, 3, boneDark);
            c.fillCircle(bx + 6, by - 2, 3, boneDark);
            c.fillCircle(bx + 6, by + 3, 3, boneDark);
            c.fillRect(bx - 6, by - 2, 12, 6, boneDark);
            c.fillCircle(bx - 6, by - 3, 3, boneMain);
            c.fillCircle(bx - 6, by + 2, 3, boneMain);
            c.fillCircle(bx + 6, by - 3, 3, boneMain);
            c.fillCircle(bx + 6, by + 2, 3, boneMain);
            c.fillRect(bx - 6, by - 3, 12, 5, boneMain);
        } else if (ch == CharacterId::Kitty) {
            // Cute crispy golden fish-cracker treat!
            uint16_t fishMain = rgb565(244, 164, 88);
            uint16_t fishDark = rgb565(198, 118, 52);
            c.fillTriangle(bx + 4, by, bx + 11, by - 5, bx + 11, by + 5, fishDark);
            c.fillEllipse(bx - 1, by + 1, 7, 4, fishDark);
            c.fillEllipse(bx - 1, by, 7, 4, fishMain);
            c.drawPixel(bx - 4, by - 1, rgb565(58, 38, 28));
            c.drawFastVLine(bx + 1, by - 2, 4, fishDark);
        } else {
            drawTreatBerry(c, bx, by);
        }
    }

    void drawFairyLightsArc(BandCanvas& c, unsigned long now, int yOff) {
        static const uint16_t kFairyCols[4] = {
            rgb565(255, 224, 118), rgb565(244, 92, 92),
            rgb565(118, 224, 134), rgb565(126, 206, 255)
        };
        c.drawLine(132, 124 + yOff, 156, 130 + yOff, rgb565(56, 62, 54));
        c.drawLine(156, 130 + yOff, 182, 125 + yOff, rgb565(56, 62, 54));
        c.drawLine(182, 125 + yOff, 206, 131 + yOff, rgb565(56, 62, 54));
        c.drawLine(206, 131 + yOff, 226, 125 + yOff, rgb565(56, 62, 54));
        static const int lxs[7] = {136, 150, 165, 180, 195, 210, 223};
        static const int lys[7] = {126, 130, 129, 126, 129, 131, 127};
        for (int i = 0; i < 7; i++) {
            bool twinkle = ((now / 420UL + i) % 3) != 0;
            uint16_t lc = twinkle ? kFairyCols[i % 4] : rgb565(110, 106, 94);
            c.fillCircle(lxs[i], lys[i] + yOff, twinkle ? 2 : 1, lc);
        }
    }

    void drawSleepingCharacterInDoor(BandCanvas& c, CharacterId ch, int cx, int cy, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        if (ch == CharacterId::Sprout) {
            drawSleepingSproutInDoor(c, cx, cy, pal, anim, now);
            return;
        }
        int by = cy + anim.bobY;
        if (ch == CharacterId::Bunny) {
            const CharacterCoat& coat = getBunnyCoat(_activeTheme);
            // Tall bunny ears peeking out of burrow doorway
            c.fillEllipse(cx - 7, by - 21, 4, 10, coat.furShadow);
            c.fillEllipse(cx - 7, by - 21, 3, 9, coat.furMain);
            c.fillEllipse(cx - 7, by - 20, 2, 6, coat.earInner);
            c.fillEllipse(cx + 7, by - 21, 4, 10, coat.furShadow);
            c.fillEllipse(cx + 7, by - 21, 3, 9, coat.furMain);
            c.fillEllipse(cx + 7, by - 20, 2, 6, coat.earInner);
            // Cozy bunny head
            c.fillEllipse(cx, by - 3, 14, 12, coat.furShadow);
            c.fillEllipse(cx, by - 4, 13, 11, coat.furMain);
            // Peaceful closed eyes & pink nose
            c.drawLine(cx - 7, by - 2, cx - 3, by - 2, pal.eyeDark);
            c.drawLine(cx + 3, by - 2, cx + 7, by - 2, pal.eyeDark);
            c.fillEllipse(cx - 8, by + 2, 3, 2, pal.blush);
            c.fillEllipse(cx + 8, by + 2, 3, 2, pal.blush);
            c.fillCircle(cx, by + 1, 1, coat.earInner);
        } else if (ch == CharacterId::Raccoon) {
            const CharacterCoat& coat = getRaccoonCoat(_activeTheme);
            // Round raccoon ears peeking out
            c.fillCircle(cx - 10, by - 13, 5, coat.accentDark);
            c.fillCircle(cx - 10, by - 13, 3, coat.earInner);
            c.fillCircle(cx + 10, by - 13, 5, coat.accentDark);
            c.fillCircle(cx + 10, by - 13, 3, coat.earInner);
            // Fluffy raccoon head & bandit mask
            c.fillEllipse(cx, by - 3, 14, 11, coat.furShadow);
            c.fillEllipse(cx, by - 4, 13, 10, coat.furMain);
            c.fillEllipse(cx - 6, by - 3, 5, 3, coat.accentDark);
            c.fillEllipse(cx + 6, by - 3, 5, 3, coat.accentDark);
            c.fillEllipse(cx, by + 1, 6, 4, coat.belly);
            c.drawLine(cx - 8, by - 3, cx - 4, by - 3, coat.belly);
            c.drawLine(cx + 4, by - 3, cx + 8, by - 3, coat.belly);
            c.fillCircle(cx, by, 1, coat.accentDark);
        } else if (ch == CharacterId::Kitty) {
            const CharacterCoat& coat = getKittyCoat(_activeTheme);
            // Cute pointy kitty ears + calico patch peeking inside cat cottage
            c.fillTriangle(cx - 12, by - 8, cx - 3, by - 12, cx - 11, by - 22, coat.furShadow);
            c.fillTriangle(cx - 11, by - 9, cx - 4, by - 12, cx - 10, by - 20, coat.furMain);
            c.fillTriangle(cx - 10, by - 10, cx - 6, by - 12, cx - 10, by - 17, coat.earInner);
            c.fillTriangle(cx + 12, by - 8, cx + 3, by - 12, cx + 11, by - 22, coat.accentDark);
            c.fillTriangle(cx + 10, by - 10, cx + 6, by - 12, cx + 10, by - 17, coat.earInner);
            c.fillEllipse(cx, by - 3, 14, 11, coat.furShadow);
            c.fillEllipse(cx, by - 4, 13, 10, coat.furMain);
            c.fillEllipse(cx + 6, by - 9, 5, 4, coat.accentDark);
            c.drawLine(cx - 7, by - 3, cx - 3, by - 3, pal.eyeDark);
            c.drawLine(cx + 3, by - 3, cx + 7, by - 3, pal.eyeDark);
            c.fillCircle(cx, by, 1, coat.earInner);
            c.drawLine(cx - 14, by - 1, cx - 10, by, coat.furShadow);
            c.drawLine(cx + 10, by, cx + 14, by - 1, coat.furShadow);
        } else {
            const CharacterCoat& coat = getDogCoat(_activeTheme);
            // Smooth tall shepherd-styled dog ears peeking inside doghouse
            c.fillTriangle(cx - 13, by - 7, cx - 3, by - 12, cx - 11, by - 24, coat.accentDark);
            c.fillTriangle(cx - 11, by - 9, cx - 5, by - 12, cx - 10, by - 20, coat.earInner);
            c.fillTriangle(cx + 13, by - 7, cx + 3, by - 12, cx + 11, by - 24, coat.accentDark);
            c.fillTriangle(cx + 11, by - 9, cx + 5, by - 12, cx + 10, by - 20, coat.earInner);
            c.fillEllipse(cx, by - 3, 14, 11, coat.furShadow);
            c.fillEllipse(cx, by - 4, 13, 10, coat.furMain);
            c.fillTriangle(cx - 6, by - 13, cx + 6, by - 13, cx, by - 8, coat.accentDark);
            c.fillEllipse(cx, by + 1, 6, 4, coat.belly);
            c.fillCircle(cx, by, 2, rgb565(46, 34, 32));
            c.drawLine(cx - 7, by - 3, cx - 3, by - 3, pal.eyeDark);
            c.drawLine(cx + 3, by - 3, cx + 7, by - 3, pal.eyeDark);
            c.fillEllipse(cx - 8, by + 1, 2, 1, pal.blush);
            c.fillEllipse(cx + 8, by + 1, 2, 1, pal.blush);
        }
        // Cozy leaf blanket tucked over buddy
        c.fillRoundRect(cx - 17, by + 6, 34, 12, 6, pal.mossLight);
        c.drawLine(cx - 12, by + 11, cx + 12, by + 11, pal.mossDark);
        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(rgb565(242, 236, 206));
        for (int i = 0; i < 2; i++) {
            float p = fmodf(anim.tSec * 0.45f + i * 0.5f, 1.0f);
            int zx = cx + 10 + (int)(p * 14.0f) + (int)(sinf(p * 6.0f) * 3.0f);
            int zy = by - 22 - (int)(p * 28.0f);
            c.drawString((i == 0) ? "z" : "Z", zx, zy, 2);
        }
    }

    void drawBunnyBurrow(BandCanvas& c, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        c.fillEllipse(182, 194, 54, 10, pal.mossDark);

        // Cozy little stone chimney poking out of hillside
        c.fillRoundRect(150, 92, 16, 26, 3, rgb565(146, 138, 126));
        c.fillRoundRect(147, 90, 22, 6, 2, rgb565(112, 104, 96));
        if (anim.isSleeping || anim.isChilly || anim.isRainy || anim.isNight) {
            for (int i = 0; i < 3; i++) {
                float phase = fmodf(anim.tSec * 0.45f + i * 0.33f, 1.0f);
                int sx = 158 + (int)(sinf(phase * 5.0f + i) * 5.0f) + (int)(phase * 8.0f);
                int sy = 86 - (int)(phase * 36.0f);
                int sr = 3 + (int)(phase * 4.0f);
                c.fillCircle(sx, sy, sr, anim.isNight ? rgb565(120, 132, 152) : rgb565(236, 234, 228));
            }
        }

        // Grassy domed burrow hillside
        uint16_t earthDark = rgb565(122, 92, 66);
        uint16_t earthMid = rgb565(154, 118, 86);
        c.fillEllipse(180, 166, 56, 52, pal.mossDark);
        c.fillEllipse(180, 164, 54, 49, pal.mossLight);
        c.fillRect(126, 164, 108, 30, pal.mossDark);
        c.fillEllipse(180, 168, 48, 34, pal.hillFront);
        // Earthy hobbit-style front face framing the round burrow door
        c.fillEllipse(178, 168, 38, 30, earthMid);
        c.drawEllipse(178, 168, 38, 30, earthDark);

        // Arched wooden burrow doorway
        int doorX = 178, doorTopY = 148;
        uint16_t doorFrame = rgb565(108, 72, 46);
        uint16_t doorInside = anim.isSleeping ? rgb565(242, 182, 88) : rgb565(58, 40, 30);
        c.fillCircle(doorX, doorTopY + 12, 21, doorFrame);
        c.fillRect(doorX - 21, doorTopY + 12, 42, 30, doorFrame);
        c.fillCircle(doorX, doorTopY + 13, 18, doorInside);
        c.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);
        if (anim.isSleeping) {
            c.fillCircle(doorX, doorTopY + 18, 14, rgb565(254, 214, 124));
        }

        // Flower-trimmed round window on the right slope
        int winX = 214, winY = 154;
        bool warmLight = anim.isNight || anim.isDusk || anim.isSleeping;
        c.fillCircle(winX, winY, 10, doorFrame);
        c.fillCircle(winX, winY, 7, warmLight ? rgb565(254, 214, 114) : rgb565(172, 210, 226));
        c.drawFastVLine(winX, winY - 7, 14, doorFrame);
        c.drawFastHLine(winX - 7, winY, 14, doorFrame);

        // Lush flowering meadow crown on top of burrow hill
        c.fillCircle(146, 124, 4, pal.flowerA);
        c.fillCircle(146, 124, 1, rgb565(252, 182, 74));
        c.fillCircle(176, 117, 5, pal.flowerB);
        c.fillCircle(176, 117, 2, rgb565(250, 198, 86));
        c.fillCircle(198, 120, 4, rgb565(248, 152, 178));
        c.fillCircle(198, 120, 1, rgb565(254, 236, 146));
        c.fillCircle(214, 130, 3, pal.flowerA);

        // Cute little carrot sprout peeking out of soil by doorway
        c.fillEllipse(142, 190, 4, 3, rgb565(242, 138, 52));
        c.drawLine(142, 188, 139, 181, pal.mossLight);
        c.drawLine(142, 188, 145, 181, pal.mossLight);

        if (anim.isDecember) {
            drawFairyLightsArc(c, now, 2);
        }
        if (anim.isSleeping) {
            drawSleepingCharacterInDoor(c, CharacterId::Bunny, doorX, doorTopY + 26, pal, anim, now);
        }
        // Cobblestone-and-wood burrow doorstep
        c.fillRoundRect(doorX - 18, 189, 36, 5, 2, rgb565(178, 156, 128));
    }

    void drawRaccoonDen(BandCanvas& c, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        c.fillEllipse(180, 195, 56, 10, pal.mossDark);

        uint16_t barkDark = rgb565(82, 58, 44);
        uint16_t barkMain = rgb565(118, 84, 62);
        uint16_t barkLight = rgb565(152, 114, 84);
        uint16_t cutWood = rgb565(198, 162, 122);

        // Cozy stovepipe vent on stump back
        c.fillRoundRect(146, 86, 14, 24, 2, rgb565(108, 104, 108));
        c.fillRoundRect(143, 84, 20, 5, 2, rgb565(74, 72, 78));
        if (anim.isSleeping || anim.isChilly || anim.isRainy || anim.isNight) {
            for (int i = 0; i < 3; i++) {
                float phase = fmodf(anim.tSec * 0.45f + i * 0.33f, 1.0f);
                int sx = 153 + (int)(sinf(phase * 5.0f + i) * 5.0f) + (int)(phase * 8.0f);
                int sy = 80 - (int)(phase * 34.0f);
                int sr = 3 + (int)(phase * 4.0f);
                c.fillCircle(sx, sy, sr, anim.isNight ? rgb565(120, 132, 152) : rgb565(236, 234, 228));
            }
        }

        // Flared tree-stump roots at bottom
        c.fillTriangle(120, 194, 142, 154, 148, 194, barkDark);
        c.fillTriangle(210, 194, 218, 154, 238, 194, barkDark);

        // Main wide hollow tree-stump trunk
        c.fillRoundRect(130, 106, 98, 88, 18, barkDark);
        c.fillRoundRect(132, 108, 94, 84, 16, barkMain);
        // Vertical bark grain furrows
        c.drawFastVLine(142, 122, 58, barkDark);
        c.drawFastVLine(144, 124, 48, barkLight);
        c.drawFastVLine(206, 126, 54, barkDark);
        c.drawFastVLine(216, 134, 44, barkLight);

        // Flat cut tree-stump top with wood rings
        c.fillEllipse(179, 109, 50, 11, barkDark);
        c.fillEllipse(179, 108, 47, 9, cutWood);
        c.drawEllipse(179, 108, 34, 6, barkLight);
        c.drawEllipse(179, 108, 19, 3, barkMain);

        // Cozy moss draped on the left edge of the stump top + tiny shelf mushrooms
        c.fillCircle(138, 112, 9, pal.mossDark);
        c.fillCircle(142, 110, 8, pal.mossLight);
        c.fillCircle(155, 114, 7, pal.mossLight);
        c.fillEllipse(223, 134, 8, 4, rgb565(222, 194, 154));
        c.fillEllipse(225, 142, 6, 3, rgb565(204, 174, 134));

        // Hollow den doorway
        int doorX = 178, doorTopY = 148;
        uint16_t doorInside = anim.isSleeping ? rgb565(242, 182, 88) : rgb565(46, 32, 26);
        c.fillCircle(doorX, doorTopY + 12, 21, barkDark);
        c.fillRect(doorX - 21, doorTopY + 12, 42, 30, barkDark);
        c.fillCircle(doorX, doorTopY + 13, 18, doorInside);
        c.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);
        if (anim.isSleeping) {
            c.fillCircle(doorX, doorTopY + 18, 14, rgb565(254, 214, 124));
        }

        // Round knot-hole window on upper-right side
        int winX = 212, winY = 152;
        bool warmLight = anim.isNight || anim.isDusk || anim.isSleeping;
        c.fillCircle(winX, winY, 9, barkDark);
        c.fillCircle(winX, winY, 6, warmLight ? rgb565(254, 214, 114) : rgb565(172, 210, 226));

        // Shiny little acorns tucked by stump roots
        c.fillCircle(141, 190, 3, rgb565(186, 134, 78));
        c.fillEllipse(141, 188, 4, 2, barkDark);
        c.fillCircle(149, 192, 3, rgb565(172, 118, 66));
        c.fillEllipse(149, 190, 4, 2, barkDark);

        if (anim.isDecember) {
            drawFairyLightsArc(c, now, 0);
        }
        if (anim.isSleeping) {
            drawSleepingCharacterInDoor(c, CharacterId::Raccoon, doorX, doorTopY + 26, pal, anim, now);
        }
        c.fillRoundRect(doorX - 18, 189, 36, 5, 2, rgb565(152, 114, 82));
    }

    void drawDoghouseHome(BandCanvas& c, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        c.fillEllipse(180, 195, 55, 10, pal.mossDark);

        uint16_t wallDark = rgb565(126, 86, 56);
        uint16_t wallMain = rgb565(178, 128, 86);
        uint16_t wallHi = rgb565(208, 160, 114);
        uint16_t roofDark = rgb565(84, 58, 44);
        uint16_t roofMain = rgb565(118, 82, 60);

        // Cozy brick chimney behind pitched roof
        c.fillRoundRect(198, 92, 16, 26, 3, rgb565(146, 98, 84));
        c.fillRoundRect(195, 90, 22, 6, 2, rgb565(112, 72, 62));
        if (anim.isSleeping || anim.isChilly || anim.isRainy || anim.isNight) {
            for (int i = 0; i < 3; i++) {
                float phase = fmodf(anim.tSec * 0.45f + i * 0.33f, 1.0f);
                int sx = 206 + (int)(sinf(phase * 5.0f + i) * 5.0f) + (int)(phase * 7.0f);
                int sy = 86 - (int)(phase * 34.0f);
                int sr = 3 + (int)(phase * 4.0f);
                c.fillCircle(sx, sy, sr, anim.isNight ? rgb565(120, 132, 152) : rgb565(236, 234, 228));
            }
        }

        // Main wooden cottage doghouse walls
        c.fillRoundRect(132, 126, 94, 68, 6, wallDark);
        c.fillRect(135, 129, 88, 62, wallMain);
        // Vertical timber planks
        for (int px = 148; px <= 212; px += 14) {
            c.drawFastVLine(px, 129, 62, wallDark);
            c.drawFastVLine(px + 1, 129, 62, wallHi);
        }

        // Pitched cottage roof with lush moss scallops
        c.fillTriangle(120, 130, 238, 130, 179, 84, roofDark);
        c.fillTriangle(126, 128, 232, 128, 179, 88, roofMain);
        c.fillRect(126, 126, 106, 5, roofDark);
        // Soft moss tufts draped along roof ridge & eaves
        c.fillCircle(142, 122, 8, pal.mossDark);
        c.fillCircle(146, 120, 7, pal.mossLight);
        c.fillCircle(164, 108, 7, pal.mossLight);
        c.fillCircle(179, 92, 7, pal.mossLight);
        c.fillCircle(198, 110, 6, pal.mossLight);
        c.fillCircle(216, 122, 7, pal.mossDark);
        c.fillCircle(218, 120, 6, pal.mossLight);

        // Cream dog-bone nameplate mounted above doorway
        int bx = 179, by = 135;
        uint16_t boneMain = rgb565(252, 246, 230);
        c.fillCircle(bx - 9, by - 2, 3, boneMain);
        c.fillCircle(bx - 9, by + 2, 3, boneMain);
        c.fillCircle(bx + 9, by - 2, 3, boneMain);
        c.fillCircle(bx + 9, by + 2, 3, boneMain);
        c.fillRect(bx - 9, by - 2, 18, 5, boneMain);
        c.drawFastHLine(bx - 6, by, 12, wallDark);

        // Warm arched doorway
        int doorX = 178, doorTopY = 148;
        uint16_t doorInside = anim.isSleeping ? rgb565(242, 182, 88) : rgb565(50, 34, 28);
        c.fillCircle(doorX, doorTopY + 12, 21, wallDark);
        c.fillRect(doorX - 21, doorTopY + 12, 42, 30, wallDark);
        c.fillCircle(doorX, doorTopY + 13, 18, doorInside);
        c.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);
        if (anim.isSleeping) {
            c.fillCircle(doorX, doorTopY + 18, 14, rgb565(254, 214, 124));
        }

        // Cute hanging porch lantern on the right eave
        bool warmLight = anim.isNight || anim.isDusk || anim.isSleeping;
        c.drawFastVLine(218, 131, 9, rgb565(64, 54, 48));
        c.fillRoundRect(214, 140, 8, 10, 2, warmLight ? rgb565(255, 224, 118) : rgb565(176, 208, 222));
        c.drawRoundRect(214, 140, 8, 10, 2, rgb565(64, 54, 48));

        if (anim.isDecember) {
            drawFairyLightsArc(c, now, 4);
        }
        if (anim.isSleeping) {
            drawSleepingCharacterInDoor(c, CharacterId::Dog, doorX, doorTopY + 26, pal, anim, now);
        }
        // Wooden porch step
        c.fillRoundRect(doorX - 19, 189, 38, 5, 2, rgb565(168, 132, 96));
    }

    // --- Cozy Woven Yarn-Basket / Cat-Ear Cottage Home for Kitty ---
    void drawKittyCottageHome(BandCanvas& c, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        uint16_t wickerMain = anim.isNight ? rgb565(124, 96, 72) : rgb565(204, 166, 122);
        uint16_t wickerDark = anim.isNight ? rgb565(84, 62, 46)  : rgb565(156, 118, 82);
        uint16_t wickerHi   = anim.isNight ? rgb565(146, 116, 88) : rgb565(232, 198, 152);
        uint16_t roofMain   = anim.isNight ? lerp565(pal.capMain, rgb565(24, 28, 42), 110) : pal.capMain;
        uint16_t roofDark   = anim.isNight ? lerp565(pal.capDark, rgb565(18, 22, 34), 110) : pal.capDark;

        // Soft ground shadow
        c.fillEllipse(180, 194, 46, 10, pal.mossDark);

        // Cute woven cat-basket cottage walls
        c.fillRoundRect(142, 136, 76, 56, 16, wickerDark);
        c.fillRoundRect(145, 138, 70, 52, 14, wickerMain);
        for (int wy = 148; wy <= 182; wy += 9) {
            c.drawFastHLine(148, wy, 64, wickerDark);
            c.drawFastHLine(148, wy + 1, 64, wickerHi);
        }

        // Cute cat-ear arched roof cap
        c.fillTriangle(146, 140, 164, 134, 150, 108, roofDark);
        c.fillTriangle(149, 138, 162, 134, 152, 114, roofMain);
        c.fillTriangle(214, 140, 196, 134, 210, 108, roofDark);
        c.fillTriangle(211, 138, 198, 134, 208, 114, roofMain);
        c.fillEllipse(180, 137, 42, 15, roofDark);
        c.fillEllipse(180, 135, 40, 14, roofMain);

        // Arched cozy cushion doorway
        int doorX = 180, doorTopY = 148;
        uint16_t doorInside = anim.isSleeping ? rgb565(242, 182, 88) : rgb565(50, 36, 34);
        c.fillCircle(doorX, doorTopY + 12, 21, wickerDark);
        c.fillRect(doorX - 21, doorTopY + 12, 42, 30, wickerDark);
        c.fillCircle(doorX, doorTopY + 13, 18, doorInside);
        c.fillRect(doorX - 18, doorTopY + 13, 36, 28, doorInside);
        if (anim.isSleeping) {
            c.fillCircle(doorX, doorTopY + 18, 14, rgb565(254, 214, 124));
        }

        // Cute pink yarn ball resting by the doorstep
        c.fillCircle(142, 191, 6, rgb565(238, 116, 148));
        c.drawLine(138, 189, 146, 193, rgb565(254, 178, 198));
        c.drawLine(140, 195, 145, 187, rgb565(198, 82, 114));
        c.drawLine(136, 194, 129, 196, rgb565(238, 116, 148));

        if (anim.isDecember) {
            drawFairyLightsArc(c, now, 2);
        }
        if (anim.isSleeping) {
            drawSleepingCharacterInDoor(c, CharacterId::Kitty, doorX, doorTopY + 26, pal, anim, now);
        }
        // Soft plush threshold cushion
        c.fillRoundRect(doorX - 20, 188, 40, 6, 3, rgb565(246, 172, 184));
    }

    void drawCharacterHome(BandCanvas& c, CharacterId ch, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        if (ch == CharacterId::Bunny) drawBunnyBurrow(c, pal, anim, now);
        else if (ch == CharacterId::Raccoon) drawRaccoonDen(c, pal, anim, now);
        else if (ch == CharacterId::Dog) drawDoghouseHome(c, pal, anim, now);
        else if (ch == CharacterId::Kitty) drawKittyCottageHome(c, pal, anim, now);
        else drawLogHome(c, pal, anim, now);
    }

    // Shared expressive accessories/weather overlays for Bunny & Raccoon
    void drawCritterFaceExpr(BandCanvas& c, int x, int faceY, const ThemePalette& pal, const FrameAnim& anim, uint16_t maskBg, uint16_t noseCol, bool isRaccoon) {
        int gx = anim.glanceX;
        c.fillEllipse(x - 15, faceY + 6, 4, 2, pal.blush);
        c.fillEllipse(x + 15, faceY + 6, 4, 2, pal.blush);

        if (anim.isTornado || anim.lightningActive) {
            c.fillCircle(x - 9, faceY, 5, 0xFFFF);
            c.fillCircle(x + 9, faceY, 5, 0xFFFF);
            c.drawCircle(x - 9, faceY, 5, pal.eyeDark);
            c.drawCircle(x + 9, faceY, 5, pal.eyeDark);
            c.fillCircle(x - 8, faceY, 2, pal.eyeDark);
            c.fillCircle(x + 10, faceY, 2, pal.eyeDark);
            c.drawCircle(x, faceY + 9, 3, pal.eyeDark);
        } else if (anim.isHappy) {
            uint16_t ec = isRaccoon ? 0xFFFF : pal.eyeDark;
            for (int t = 0; t < 2; t++) {
                c.drawLine(x - 13, faceY + 2 + t, x - 9, faceY - 3 + t, ec);
                c.drawLine(x - 9, faceY - 3 + t, x - 5, faceY + 2 + t, ec);
                c.drawLine(x + 5, faceY + 2 + t, x + 9, faceY - 3 + t, ec);
                c.drawLine(x + 9, faceY - 3 + t, x + 13, faceY + 2 + t, ec);
            }
            c.fillCircle(x, faceY + 8, 3, pal.blush);
            c.drawCircle(x, faceY + 8, 3, pal.eyeDark);
            c.fillRect(x - 4, faceY + 4, 9, 4, maskBg);
            c.drawFastHLine(x - 3, faceY + 7, 7, pal.eyeDark);
        } else if (anim.isSunnyWarm) {
            uint16_t lens = rgb565(36, 36, 44);
            uint16_t frame = rgb565(250, 214, 96);
            c.fillCircle(x - 9, faceY, 6, frame);
            c.fillCircle(x + 9, faceY, 6, frame);
            c.fillCircle(x - 9, faceY, 4, lens);
            c.fillCircle(x + 9, faceY, 4, lens);
            c.drawFastHLine(x - 3, faceY - 1, 7, frame);
            c.drawLine(x - 11, faceY - 2, x - 9, faceY - 3, 0xFFFF);
            c.drawLine(x + 7, faceY - 2, x + 9, faceY - 3, 0xFFFF);
            c.drawLine(x - 3, faceY + 9, x, faceY + 11, pal.eyeDark);
            c.drawLine(x, faceY + 11, x + 3, faceY + 9, pal.eyeDark);
        } else {
            if (anim.isBlinking) {
                uint16_t bc = isRaccoon ? 0xFFFF : pal.eyeDark;
                c.drawFastHLine(x - 13, faceY, 8, bc);
                c.drawFastHLine(x + 5, faceY, 8, bc);
            } else if (isRaccoon) {
                // Bright glossy eyes popping cleanly against the dark bandit mask
                c.fillCircle(x - 9 + gx, faceY, 5, 0xFFFF);
                c.fillCircle(x + 9 + gx, faceY, 5, 0xFFFF);
                c.fillCircle(x - 9 + gx, faceY, 3, pal.eyeDark);
                c.fillCircle(x + 9 + gx, faceY, 3, pal.eyeDark);
                c.drawPixel(x - 10 + gx, faceY - 1, 0xFFFF);
                c.drawPixel(x + 8 + gx, faceY - 1, 0xFFFF);
            } else {
                c.fillCircle(x - 9 + gx, faceY, 4, pal.eyeDark);
                c.fillCircle(x + 9 + gx, faceY, 4, pal.eyeDark);
                c.fillCircle(x - 10 + gx, faceY - 2, 1, 0xFFFF);
                c.fillCircle(x + 8 + gx, faceY - 2, 1, 0xFFFF);
                c.drawPixel(x - 7 + gx, faceY + 2, 0xFFFF);
                c.drawPixel(x + 11 + gx, faceY + 2, 0xFFFF);
            }
            // Cute tiny nose & sweet w smile
            c.fillEllipse(x, faceY + 5, 2, 1, noseCol);
            c.drawPixel(x - 3, faceY + 8, pal.eyeDark);
            c.drawPixel(x - 2, faceY + 9, pal.eyeDark);
            c.drawPixel(x - 1, faceY + 9, pal.eyeDark);
            c.drawPixel(x, faceY + 7, pal.eyeDark);
            c.drawPixel(x + 1, faceY + 9, pal.eyeDark);
            c.drawPixel(x + 2, faceY + 9, pal.eyeDark);
            c.drawPixel(x + 3, faceY + 8, pal.eyeDark);

            if (anim.isFocusing) {
                uint16_t rim = rgb565(222, 178, 86);
                c.drawCircle(x - 9, faceY, 6, rim);
                c.drawCircle(x + 9, faceY, 6, rim);
                c.drawFastHLine(x - 3, faceY, 6, rim);
            }
        }
    }

    void drawCritterHeadphones(BandCanvas& c, int x, int headY, int faceY, bool mini) {
        uint16_t bandCol = rgb565(46, 48, 58);
        uint16_t cupOuter = rgb565(40, 42, 52);
        uint16_t cupPad = rgb565(82, 86, 98);
        uint16_t accent = rgb565(228, 72, 78);
        if (mini) {
            int prevX = x - 14, prevY = headY + 3;
            for (int i = 1; i <= 10; i++) {
                float a = 3.1415926f + (3.1415926f * i) / 10.0f;
                int px = x + (int)roundf(cosf(a) * 14.0f);
                int py = headY + 3 + (int)roundf(sinf(a) * 12.0f);
                c.drawLine(prevX, prevY, px, py, bandCol);
                prevX = px; prevY = py;
            }
            c.fillRoundRect(x - 16, faceY - 3, 4, 8, 2, cupOuter);
            c.fillRoundRect(x + 12, faceY - 3, 4, 8, 2, cupOuter);
            c.fillRect(x - 15, faceY - 1, 2, 4, accent);
            c.fillRect(x + 13, faceY - 1, 2, 4, accent);
            c.drawLine(x - 13, faceY + 4, x - 4, faceY + 4, bandCol);
            c.fillCircle(x - 3, faceY + 4, 1, accent);
            return;
        }
        int prevX = x - 29, prevY = faceY - 2;
        for (int i = 1; i <= 16; i++) {
            float a = 3.1415926f + (3.1415926f * i) / 16.0f;
            int px = x + (int)roundf(cosf(a) * 29.0f);
            int py = faceY - 2 + (int)roundf(sinf(a) * 28.0f);
            c.drawLine(prevX, prevY, px, py, bandCol);
            c.drawLine(prevX, prevY - 1, px, py - 1, bandCol);
            prevX = px; prevY = py;
        }
        c.fillRoundRect(x - 33, faceY - 8, 8, 16, 3, cupOuter);
        c.fillRoundRect(x - 27, faceY - 6, 3, 12, 1, cupPad);
        c.fillRoundRect(x - 31, faceY - 3, 2, 6, 1, accent);
        c.fillRoundRect(x + 25, faceY - 8, 8, 16, 3, cupOuter);
        c.fillRoundRect(x + 24, faceY - 6, 3, 12, 1, cupPad);
        c.fillRoundRect(x + 29, faceY - 3, 2, 6, 1, accent);
        c.drawLine(x - 28, faceY + 6, x - 10, faceY + 9, bandCol);
        c.drawLine(x - 28, faceY + 7, x - 10, faceY + 10, bandCol);
        c.fillCircle(x - 8, faceY + 9, 2, accent);
    }

    void drawCritterProps(BandCanvas& c, CharacterId ch, int x, int y, int headY, int faceY, const ThemePalette& pal, const FrameAnim& anim) {
        if (anim.isOnAir) {
            drawCritterHeadphones(c, x, headY, faceY, false);
        }
        if (anim.treatMunching) {
            drawTreatProp(c, ch, x + 28, y + 2 + (int)(sinf(anim.tSec * 14.0f) * 2.0f));
        }
        if (anim.idleActivity == 1) {
            int mx = x + 28, my = y + 6;
            c.fillRoundRect(mx, my, 12, 12, 2, rgb565(246, 236, 214));
            c.drawRoundRect(mx + 10, my + 2, 5, 7, 2, rgb565(246, 236, 214));
            c.fillRect(mx + 2, my + 1, 8, 3, rgb565(168, 114, 72));
            for (int i = 0; i < 2; i++) {
                float p = fmodf(anim.tSec * 0.65f + i * 0.5f, 1.0f);
                c.fillCircle(mx + 4 + i * 4 + (int)(sinf(p * 6.0f + i) * 2.0f), my - 2 - (int)(p * 12.0f), 1, rgb565(244, 244, 240));
            }
        } else if (anim.idleActivity == 2) {
            int bx = x - 14, by = y + 16;
            c.fillRoundRect(bx - 1, by - 1, 30, 14, 2, rgb565(138, 86, 62));
            c.fillRect(bx + 1, by + 1, 12, 10, rgb565(254, 248, 232));
            c.fillRect(bx + 15, by + 1, 12, 10, rgb565(250, 242, 224));
            c.drawFastVLine(bx + 14, by + 1, 10, rgb565(164, 134, 108));
            c.drawFastHLine(bx + 3, by + 4, 8, rgb565(142, 128, 112));
            c.drawFastHLine(bx + 3, by + 7, 7, rgb565(142, 128, 112));
            c.drawFastHLine(bx + 17, by + 4, 8, rgb565(142, 128, 112));
        } else if (anim.idleActivity == 3) {
            int wx = x + 28, wy = y + 9;
            c.fillRoundRect(wx, wy, 12, 10, 2, rgb565(136, 178, 168));
            c.drawLine(wx + 11, wy + 5, wx + 18, wy + 1, rgb565(136, 178, 168));
            c.drawLine(wx + 11, wy + 6, wx + 18, wy + 2, rgb565(136, 178, 168));
            c.drawLine(wx + 18, wy + 1, wx + 20, wy + 4, rgb565(104, 148, 138));
            int dOff = (int)(fmodf(anim.tSec * 2.5f, 1.0f) * 14.0f);
            c.fillCircle(wx + 20, wy + 6 + dOff, 1, rgb565(120, 206, 250));
            c.fillCircle(wx + 23, wy + 9 + (dOff / 2), 1, rgb565(120, 206, 250));
        }
        if (anim.isRainy) {
            int ux = x - 26, uy = y - 64;
            c.drawLine(x - 24, y + 10, ux + 10, uy + 4, rgb565(126, 86, 52));
            c.drawLine(x - 23, y + 10, ux + 11, uy + 4, rgb565(126, 86, 52));
            c.fillEllipse(x - 6, uy + 2, 34, 12, rgb565(64, 136, 72));
            c.fillEllipse(x - 6, uy, 32, 10, rgb565(98, 178, 96));
            c.drawLine(x - 34, uy + 1, x + 22, uy - 1, rgb565(146, 212, 134));
        }
    }

    void drawEasterBasket(BandCanvas& c, int bx, int by) {
        uint16_t wickerDark = rgb565(138, 92, 50);
        uint16_t wickerMain = rgb565(188, 134, 78);
        uint16_t wickerHi = rgb565(222, 174, 114);
        int prevX = bx - 10, prevY = by;
        for (int i = 1; i <= 10; i++) {
            float ang = 3.1415926f + (3.1415926f * i) / 10.0f;
            int px = bx + (int)roundf(cosf(ang) * 10.0f);
            int py = by + (int)roundf(sinf(ang) * 11.0f);
            c.drawLine(prevX, prevY, px, py, wickerDark);
            c.drawLine(prevX, prevY - 1, px, py - 1, wickerMain);
            prevX = px; prevY = py;
        }
        c.fillEllipse(bx - 7, by - 3, 4, 5, rgb565(248, 152, 188));
        c.drawFastHLine(bx - 10, by - 3, 7, 0xFFFF);
        c.fillEllipse(bx - 2, by - 5, 4, 5, rgb565(254, 228, 124));
        c.drawFastHLine(bx - 5, by - 5, 7, rgb565(244, 138, 168));
        c.fillEllipse(bx + 3, by - 4, 4, 5, rgb565(146, 226, 178));
        c.drawPixel(bx + 2, by - 5, 0xFFFF);
        c.fillEllipse(bx + 7, by - 2, 4, 5, rgb565(198, 168, 246));
        c.fillRect(bx - 12, by - 1, 24, 3, rgb565(112, 188, 92));
        c.fillRoundRect(bx - 13, by + 1, 26, 13, 5, wickerDark);
        c.fillRoundRect(bx - 12, by + 1, 24, 11, 4, wickerMain);
        c.fillRoundRect(bx - 13, by, 26, 4, 2, wickerHi);
        for (int wx = bx - 8; wx <= bx + 8; wx += 5) {
            c.drawFastVLine(wx, by + 4, 8, wickerDark);
        }
        c.drawFastHLine(bx - 11, by + 7, 22, wickerDark);
    }

    void drawMiniCarrot(BandCanvas& c, int cx, int cy, int tilt) {
        uint16_t org = rgb565(244, 142, 54);
        uint16_t orgDark = rgb565(204, 104, 34);
        uint16_t leaf = rgb565(96, 188, 86);
        uint16_t leafHi = rgb565(136, 214, 112);
        int topX = cx + tilt * 3, topY = cy - 6;
        int tipX = cx - tilt * 4, tipY = cy + 9;
        c.fillTriangle(topX - 4, topY, topX + 4, topY, tipX, tipY, org);
        c.fillEllipse(topX, topY, 4, 3, org);
        c.drawLine(topX - 2, topY + 4, topX + 2, topY + 4, orgDark);
        c.fillEllipse(topX + tilt, topY - 4, 2, 4, leaf);
        c.fillEllipse(topX + tilt + 3, topY - 3, 2, 3, leafHi);
        c.fillEllipse(topX + tilt - 3, topY - 3, 2, 3, leaf);
    }

    void drawAngledCarrot(BandCanvas& c, int x0, int y0, int x1, int y1, int halfW) {
        uint16_t org = rgb565(244, 142, 54);
        uint16_t orgDark = rgb565(198, 96, 30);
        uint16_t orgHi = rgb565(254, 178, 92);
        uint16_t leaf = rgb565(88, 178, 78);
        uint16_t leafHi = rgb565(132, 214, 108);

        float dx = (float)(x1 - x0);
        float dy = (float)(y1 - y0);
        float len = sqrtf(dx * dx + dy * dy);
        if (len < 1.0f) len = 1.0f;
        float ux = dx / len, uy = dy / len;
        float nx = -uy, ny = dx / len;

        // 3 feathery green leafy fronds fanning back from the crown
        int lx = x0 - (int)roundf(ux * 9.0f);
        int ly = y0 - (int)roundf(uy * 9.0f);
        c.fillEllipse(lx, ly, 4, 4, leaf);
        c.drawLine(x0, y0, lx - (int)roundf(nx * 5.0f), ly - (int)roundf(ny * 5.0f), leafHi);
        c.fillCircle(lx - (int)roundf(nx * 4.0f), ly - (int)roundf(ny * 4.0f), 2, leafHi);
        c.drawLine(x0, y0, lx + (int)roundf(nx * 5.0f), ly + (int)roundf(ny * 5.0f), leaf);
        c.fillCircle(lx + (int)roundf(nx * 4.0f), ly + (int)roundf(ny * 4.0f), 2, leaf);

        // Tapered orange carrot body + rounded crown + subtle highlight & ribs
        int bx0 = x0 + (int)roundf(nx * (float)halfW);
        int by0 = y0 + (int)roundf(ny * (float)halfW);
        int bx1 = x0 - (int)roundf(nx * (float)halfW);
        int by1 = y0 - (int)roundf(ny * (float)halfW);
        c.fillTriangle(bx0, by0, bx1, by1, x1, y1, org);
        c.fillCircle(x0, y0, halfW, org);
        c.drawLine(x0 + (int)roundf(nx * (halfW * 0.4f)), y0 + (int)roundf(ny * (halfW * 0.4f)), x1, y1, orgHi);

        int r1x = x0 + (int)roundf(dx * 0.32f), r1y = y0 + (int)roundf(dy * 0.32f);
        int r1w = max(2, (int)roundf(halfW * 0.65f));
        c.drawLine(r1x - (int)roundf(nx * r1w), r1y - (int)roundf(ny * r1w), r1x + (int)roundf(nx * r1w), r1y + (int)roundf(ny * r1w), orgDark);
        int r2x = x0 + (int)roundf(dx * 0.62f), r2y = y0 + (int)roundf(dy * 0.62f);
        int r2w = max(1, (int)roundf(halfW * 0.38f));
        c.drawLine(r2x - (int)roundf(nx * r2w), r2y - (int)roundf(ny * r2w), r2x + (int)roundf(nx * r2w), r2y + (int)roundf(ny * r2w), orgDark);
    }

    void drawCarrotMountainTiers(BandCanvas& c, int cx, int baseY, int maxTier, int wob, bool withSummit) {
        if (maxTier <= 0) return;
        uint16_t deep = rgb565(178, 86, 24);
        uint16_t mid = rgb565(214, 112, 38);

        // Tall conical backing pyramid matching active tier so there is zero flat "puddle" silhouette
        int topY = baseY + 12;
        int halfBase = 34;
        if (maxTier == 2) { topY = baseY - 2; halfBase = 38; }
        else if (maxTier == 3) { topY = baseY - 14; halfBase = 41; }
        else if (maxTier >= 4) { topY = baseY - 24; halfBase = 43; }

        c.fillTriangle(cx - halfBase + wob, baseY + 33, cx + halfBase + wob, baseY + 33, cx + wob, topY, deep);
        c.fillTriangle(cx - halfBase + 5 + wob, baseY + 32, cx + halfBase - 5 + wob, baseY + 32, cx + wob, topY + 6, mid);

        // Tier 1: wide bottom base of 5 fanned carrots
        drawAngledCarrot(c, cx - 32 + wob, baseY + 26, cx - 10 + wob, baseY + 32, 5);
        drawAngledCarrot(c, cx + 32 + wob, baseY + 26, cx + 10 + wob, baseY + 32, 5);
        drawAngledCarrot(c, cx - 16 + wob, baseY + 21, cx + 6 + wob, baseY + 31, 5);
        drawAngledCarrot(c, cx + 18 + wob, baseY + 22, cx - 4 + wob, baseY + 32, 5);
        drawAngledCarrot(c, cx - 2 + wob, baseY + 16, cx + 2 + wob, baseY + 34, 5);

        if (maxTier >= 2) {
            // Tier 2: mid-lower conical slope (4 carrots angled upward/inward)
            drawAngledCarrot(c, cx - 28 + wob, baseY + 10, cx - 4 + wob, baseY + 22, 5);
            drawAngledCarrot(c, cx + 28 + wob, baseY + 10, cx + 4 + wob, baseY + 22, 5);
            drawAngledCarrot(c, cx - 12 + wob, baseY + 6, cx + 12 + wob, baseY + 18, 5);
            drawAngledCarrot(c, cx + 12 + wob, baseY + 8, cx - 10 + wob, baseY + 20, 5);
        }
        if (maxTier >= 3) {
            // Tier 3: upper steep slope (3 carrots converging into the peak)
            drawAngledCarrot(c, cx - 21 + wob, baseY - 4, cx + 3 + wob, baseY + 10, 5);
            drawAngledCarrot(c, cx + 21 + wob, baseY - 4, cx - 3 + wob, baseY + 10, 5);
            drawAngledCarrot(c, cx + wob, baseY - 10, cx + wob, baseY + 12, 5);
        }
        if (maxTier >= 4 && withSummit) {
            // Tier 4: pointed leafy carrot summit cone!
            drawAngledCarrot(c, cx - 11 + wob, baseY - 17, cx + 8 + wob, baseY - 2, 4);
            drawAngledCarrot(c, cx + 11 + wob, baseY - 17, cx - 8 + wob, baseY - 2, 4);
        }
    }

    void drawBunnyCarrotAvalanche(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, ThemeId themeId, const FrameAnim& anim, const SproutRuntime& rt) {
        float te = anim.treatElapsedSec;
        const CharacterCoat& coat = getBunnyCoat(themeId);
        static const int kDropX[12] = { -30, 22, -6, 30, -18, 10, -24, 16, -2, 26, -12, 4 };
        static const int kDropDelay[12] = { 0, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17 };
        static const int kDropTilt[12] = { -1, 1, 0, 1, -1, 0, 1, -1, 0, 1, -1, 1 };

        if (te < 2.5f) {
            // Phase 1: Excited Bunny while 12 carrots rain down & mini-mountain stacks up tier by tier
            FrameAnim bAnim = anim;
            bAnim.isHappy = true;
            bAnim.treatMunching = false;
            bAnim.isRainy = false;
            drawBunnyAwake(c, cx, baseY, pal, themeId, bAnim, rt, false);

            int curTier = 0;
            if (te > 1.85f) curTier = 4;
            else if (te > 1.35f) curTier = 3;
            else if (te > 0.90f) curTier = 2;
            else if (te > 0.45f) curTier = 1;
            if (curTier > 0) {
                c.fillEllipse(cx, baseY + 34, 34 + curTier * 3, 8, pal.mossDark);
                drawCarrotMountainTiers(c, cx, baseY, curTier, 0, true);
            }
            for (int i = 0; i < 12; i++) {
                float u = te - kDropDelay[i] * 0.1f;
                if (u >= 0.0f && u < 0.95f) {
                    int dy = -16 + (int)(u * 210.0f);
                    drawMiniCarrot(c, cx + kDropX[i], dy, kDropTilt[i]);
                }
            }
        } else if (te < 3.9f) {
            // Phase 2: Tall 4-tier rustling Carrot Mini-Mountain covering Bunny!
            int wob = (int)(sinf(te * 20.0f) * 2.0f);
            c.fillEllipse(cx, baseY + 34, 46, 9, pal.mossDark);
            if (te > 3.3f) {
                int peek = (int)((te - 3.3f) * 20.0f);
                c.fillEllipse(cx - 11 + wob, baseY - 14 - peek, 6, 12, coat.furShadow);
                c.fillEllipse(cx - 11 + wob, baseY - 14 - peek, 5, 11, coat.furMain);
                c.fillEllipse(cx + 11 + wob, baseY - 14 - peek, 6, 12, coat.furShadow);
                c.fillEllipse(cx + 11 + wob, baseY - 14 - peek, 5, 11, coat.furMain);
            }
            drawCarrotMountainTiers(c, cx, baseY, 4, wob, true);
        } else {
            // Phase 3: Bunny pops happily right out of the summit of the Carrot Mini-Mountain!
            float pop = min(1.0f, (te - 3.9f) / 0.45f);
            int popY = baseY + 4 - (int)(pop * 26.0f);
            int earWig = (int)(sinf(anim.tSec * 8.0f) * 3.0f);
            c.fillEllipse(cx, baseY + 34, 46, 9, pal.mossDark);

            // Back cone slope behind Bunny's neck
            c.fillTriangle(cx - 42, baseY + 33, cx + 42, baseY + 33, cx, baseY - 18, rgb565(178, 86, 24));

            // Happy wiggling bunny ears & head popping above the peak
            int earY = popY - 28;
            c.fillEllipse(cx - 13 - earWig / 2, earY + 1, 8, 20, coat.furShadow);
            c.fillEllipse(cx - 13 - earWig / 2, earY, 7, 19, coat.furMain);
            c.fillEllipse(cx - 13 - earWig / 2, earY + 2, 4, 12, coat.earInner);
            c.fillEllipse(cx + 13 + earWig / 2, earY + 1, 8, 20, coat.furShadow);
            c.fillEllipse(cx + 13 + earWig / 2, earY, 7, 19, coat.furMain);
            c.fillEllipse(cx + 13 + earWig / 2, earY + 2, 4, 12, coat.earInner);
            c.fillEllipse(cx, popY + 1, 25, 20, coat.furShadow);
            c.fillEllipse(cx, popY, 23, 19, coat.furMain);
            for (int t = 0; t < 2; t++) {
                c.drawLine(cx - 12, popY + 1 + t, cx - 8, popY - 4 + t, pal.eyeDark);
                c.drawLine(cx - 8, popY - 4 + t, cx - 4, popY + 1 + t, pal.eyeDark);
                c.drawLine(cx + 4, popY + 1 + t, cx + 8, popY - 4 + t, pal.eyeDark);
                c.drawLine(cx + 8, popY - 4 + t, cx + 12, popY + 1 + t, pal.eyeDark);
            }
            c.fillEllipse(cx - 14, popY + 5, 4, 2, pal.blush);
            c.fillEllipse(cx + 14, popY + 5, 4, 2, pal.blush);
            c.fillEllipse(cx, popY + 5, 2, 1, coat.earInner);

            // Front sculpted 3-tier Carrot Mini-Mountain collar right beneath Bunny's chin!
            drawCarrotMountainTiers(c, cx, baseY, 3, 0, false);
            drawAngledCarrot(c, cx - 18, baseY - 2, cx - 2, baseY + 6, 4);
            drawAngledCarrot(c, cx + 18, baseY - 2, cx + 2, baseY + 6, 4);

            uint16_t hCols[2] = { pal.heartColor, rgb565(255, 168, 206) };
            for (int i = 0; i < 5; i++) {
                float p = fmodf((te - 3.9f) * 0.65f + i * 0.2f, 1.0f);
                int hx = cx + (int)(sinf(i * 1.4f + anim.tSec * 2.2f) * 30.0f);
                int hy = popY - 12 - (int)(p * 34.0f);
                drawHeart(c, hx, hy, (i % 2 == 0) ? 4 : 3, hCols[i % 2]);
            }
        }
    }

    void drawTrashcan(BandCanvas& c, int canX, int canBaseY, int shakeX) {
        int x = canX + shakeX;
        uint16_t metDark = rgb565(78, 86, 94);
        uint16_t metMid = rgb565(128, 136, 146);
        uint16_t metHi = rgb565(178, 188, 198);
        c.fillEllipse(canX, canBaseY + 2, 26, 6, rgb565(48, 72, 46));
        c.fillEllipse(canX - 30, canBaseY - 1, 14, 5, metDark);
        c.fillEllipse(canX - 30, canBaseY - 3, 13, 4, metMid);
        c.drawRoundRect(canX - 34, canBaseY - 7, 8, 4, 1, metHi);
        c.fillRoundRect(x - 21, canBaseY - 46, 42, 46, 4, metDark);
        c.fillRect(x - 19, canBaseY - 44, 38, 42, metMid);
        for (int fx = x - 13; fx <= x + 13; fx += 6) {
            c.drawFastVLine(fx, canBaseY - 40, 34, metDark);
            c.drawFastVLine(fx + 1, canBaseY - 40, 34, metHi);
        }
        c.fillRoundRect(x - 24, canBaseY - 50, 48, 7, 3, metDark);
        c.fillRoundRect(x - 23, canBaseY - 49, 46, 4, 2, metHi);
    }

    void drawAppleCore(BandCanvas& c, int ax, int ay) {
        uint16_t red = rgb565(228, 68, 72);
        uint16_t redHi = rgb565(252, 132, 136);
        uint16_t cream = rgb565(252, 240, 206);
        uint16_t stem = rgb565(112, 74, 42);
        c.drawLine(ax, ay - 9, ax + 1, ay - 14, stem);
        c.fillEllipse(ax + 4, ay - 13, 3, 2, rgb565(98, 186, 86));
        c.fillRect(ax - 2, ay - 5, 5, 10, cream);
        c.drawPixel(ax - 1, ay - 1, rgb565(64, 42, 30));
        c.drawPixel(ax + 1, ay + 1, rgb565(64, 42, 30));
        c.fillEllipse(ax, ay - 7, 6, 4, red);
        c.drawPixel(ax - 3, ay - 8, redHi);
        c.fillEllipse(ax, ay + 6, 6, 3, red);
    }

    void drawRaccoonTrashcanDive(BandCanvas& c, int canX, int canBaseY, const ThemePalette& pal, ThemeId themeId, const FrameAnim& anim, const SproutRuntime& rt) {
        float te = anim.treatElapsedSec;
        const CharacterCoat& coat = getRaccoonCoat(themeId);
        int rimY = canBaseY - 48;

        if (te < 4.2f) {
            int shakeX = ((int)(te * 14.0f) % 2 == 0) ? -1 : 1;
            int kick = (int)(sinf(te * 14.0f) * 6.0f);
            int rx = canX + shakeX;
            int tailWig = (int)(sinf(te * 9.0f) * 5.0f);
            c.fillEllipse(rx - 14, rimY - 12 + tailWig / 3, 9, 6, coat.furMain);
            c.fillEllipse(rx - 22, rimY - 20 + tailWig / 2, 9, 6, coat.accentDark);
            c.fillEllipse(rx - 28, rimY - 28 + tailWig, 8, 6, coat.furMain);
            c.fillEllipse(rx - 32, rimY - 35 + tailWig, 6, 5, coat.accentDark);
            c.fillEllipse(rx, rimY - 4, 18, 15, coat.furShadow);
            c.fillEllipse(rx, rimY - 6, 16, 13, coat.furMain);
            c.fillRoundRect(rx - 12, rimY - 28 - kick / 2, 8, 18, 4, coat.furMain);
            c.fillEllipse(rx - 8, rimY - 30 - kick / 2, 6, 4, coat.accentDark);
            c.fillRoundRect(rx + 4, rimY - 28 + kick / 2, 8, 18, 4, coat.furMain);
            c.fillEllipse(rx + 8, rimY - 30 + kick / 2, 6, 4, coat.accentDark);
            drawTrashcan(c, canX, canBaseY, shakeX);
            int puffOff = (int)(fmodf(te * 2.0f, 1.0f) * 14.0f);
            c.fillCircle(canX + 26 + puffOff / 2, rimY - 6 - puffOff, 3, rgb565(228, 224, 212));
            c.fillCircle(canX - 26, rimY - 14 - puffOff / 2, 2, rgb565(214, 210, 198));
        } else if (te < 5.2f) {
            drawTrashcan(c, canX, canBaseY, 0);
            float u = (te - 4.2f) / 1.0f;
            int hx = canX + (int)(u * 48.0f);
            int hy = (rimY + 4) + (int)(u * 16.0f) - (int)(sinf(u * 3.1415926f) * 34.0f);
            FrameAnim hopAnim = anim;
            hopAnim.isHappy = true;
            hopAnim.treatMunching = false;
            hopAnim.isRainy = false;
            hopAnim.bobY = 0;
            drawRaccoonAwake(c, hx, hy, pal, themeId, hopAnim, rt, false);
        } else {
            drawTrashcan(c, canX, canBaseY, 0);
            int rx = 108, ry = 172;
            FrameAnim proudAnim = anim;
            proudAnim.isHappy = true;
            proudAnim.treatMunching = false;
            proudAnim.isRainy = false;
            drawRaccoonAwake(c, rx, ry, pal, themeId, proudAnim, rt, false);
            int ax = rx + 29 + proudAnim.danceSwayX;
            int ay = ry - 8 + proudAnim.bobY;
            drawAppleCore(c, ax, ay);
            uint16_t hCols[2] = { pal.heartColor, rgb565(254, 216, 118) };
            for (int i = 0; i < 5; i++) {
                float p = fmodf((te - 5.2f) * 0.65f + i * 0.2f, 1.0f);
                int hx = rx + (int)(sinf(i * 1.4f + anim.tSec * 2.2f) * 28.0f);
                int hy = ry - 36 - (int)(p * 32.0f);
                drawHeart(c, hx, hy, (i % 2 == 0) ? 4 : 3, hCols[i % 2]);
            }
        }
    }

    void drawBunnyAwake(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, ThemeId themeId, const FrameAnim& anim, const SproutRuntime& rt, bool mini = false) {
        const CharacterCoat& coat = getBunnyCoat(themeId);
        int earWig = (int)(sinf(anim.tSec * (anim.isHappy || anim.isDancing ? 7.5f : 2.2f)) * (anim.isHappy || anim.isDancing ? 4.0f : 1.5f));
        if (mini) {
            int x = cx + anim.shiverX + anim.danceSwayX;
            int y = baseY + anim.bobY;
            c.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
            // Tiny cotton tail
            c.fillCircle(x + 12, y + 7, 4, coat.belly);
            // Tall perked mini ears
            c.fillEllipse(x - 7, y - 20 + earWig / 2, 4, 10, coat.furShadow);
            c.fillEllipse(x - 7, y - 20 + earWig / 2, 3, 9, coat.furMain);
            c.fillEllipse(x - 7, y - 19 + earWig / 2, 2, 6, coat.earInner);
            c.fillEllipse(x + 7, y - 20 - earWig / 2, 4, 10, coat.furShadow);
            c.fillEllipse(x + 7, y - 20 - earWig / 2, 3, 9, coat.furMain);
            c.fillEllipse(x + 7, y - 19 - earWig / 2, 2, 6, coat.earInner);
            // Body & head
            c.fillRoundRect(x - 12, y - 10, 24, 24, 10, coat.furShadow);
            c.fillRoundRect(x - 11, y - 11, 22, 23, 9, coat.furMain);
            c.fillEllipse(x, y + 8, 7, 5, coat.belly);
            int mFaceY = y - 1;
            if (anim.isSleeping || anim.isBlinking) {
                c.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
                c.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
            } else if (anim.isHappy) {
                c.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, pal.eyeDark);
                c.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, pal.eyeDark);
                c.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, pal.eyeDark);
                c.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, pal.eyeDark);
            } else {
                c.fillCircle(x - 5, mFaceY, 2, pal.eyeDark);
                c.fillCircle(x + 5, mFaceY, 2, pal.eyeDark);
                c.drawPixel(x - 6, mFaceY - 1, 0xFFFF);
                c.drawPixel(x + 4, mFaceY - 1, 0xFFFF);
            }
            c.fillEllipse(x - 8, mFaceY + 3, 2, 1, pal.blush);
            c.fillEllipse(x + 8, mFaceY + 3, 2, 1, pal.blush);
            c.drawPixel(x, mFaceY + 3, coat.earInner);
            if (anim.isDancing) {
                uint16_t nCols[2] = {rgb565(254, 216, 118), rgb565(248, 134, 168)};
                for (int i = 0; i < 2; i++) {
                    float p = fmodf(anim.tSec * 0.85f + i * 0.5f, 1.0f);
                    drawMusicNote(c, cx + (i == 0 ? -28 : 24), baseY - 12 - (int)(p * 22.0f), nCols[i]);
                }
            }
            if (anim.isEaster) {
                c.fillEllipse(x + 15, y + 9, 4, 5, rgb565(248, 152, 188));
                c.drawFastHLine(x + 12, y + 9, 7, 0xFFFF);
            }
            if (anim.isOnAir) drawCritterHeadphones(c, x, y - 4, mFaceY, true);
            return;
        }

        int x = cx + anim.shiverX + anim.danceSwayX;
        int y = baseY + anim.bobY;
        int sx = anim.squashX;

        c.fillEllipse(cx, baseY + 34, 28 - abs(anim.bobY) / 2, 7, pal.mossDark);
        // Fluffy cotton tail behind right side
        c.fillCircle(x + 22 + sx, y + 18, 9, coat.furShadow);
        c.fillCircle(x + 22 + sx, y + 17, 8, coat.belly);

        // Stubby bunny feet
        int footLiftL = anim.isHappy ? -3 : 0, footLiftR = anim.isHappy ? -2 : 0;
        if (anim.isDancing) {
            bool beatSide = sinf(anim.tSec * 6.5f) > 0.0f;
            footLiftL = beatSide ? -4 : 0; footLiftR = beatSide ? 0 : -4;
        }
        c.fillEllipse(x - 11, y + 30 + footLiftL, 8, 5, coat.furShadow);
        c.fillEllipse(x + 11, y + 30 + footLiftR, 8, 5, coat.furShadow);

        // Plump bunny body & cream belly
        c.fillRoundRect(x - 21 - sx, y - 10, 42 + sx * 2, 39, 17, coat.furShadow);
        c.fillRoundRect(x - 19 - sx, y - 11, 38 + sx * 2, 36, 16, coat.furMain);
        c.fillEllipse(x, y + 17, 13, 10, coat.belly);

        // Connected bunny arms
        int shL = x - 15 - sx, shR = x + 15 + sx, shY = y + 11;
        if (anim.isTornado) {
            drawTintedArm(c, shL, shY - 3, x - 26 - sx, y - 9, 5, coat.furMain);
            drawTintedArm(c, shR, shY - 3, x + 26 + sx, y - 9, 5, coat.furMain);
        } else if (anim.isHappy) {
            drawTintedArm(c, shL, shY - 2, x - 28 - sx, y + 1, 5, coat.furMain);
            drawTintedArm(c, shR, shY - 2, x + 28 + sx, y + 1, 5, coat.furMain);
        } else if (anim.hasBubble && rt.bubbleKind == BubbleKind::Hydrate) {
            drawTintedArm(c, shL, shY, x - 24 - sx, y + 15, 5, coat.furMain);
            drawTintedArm(c, shR, shY - 1, x + 28 + sx, y + 5, 5, coat.furMain);
            int dx = x + 34, dy = y - 2;
            c.fillCircle(dx, dy + 3, 6, rgb565(92, 194, 248));
            c.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, rgb565(92, 194, 248));
            c.fillCircle(dx - 2, dy + 2, 2, rgb565(214, 244, 255));
        } else if (anim.isDancing) {
            int wave = (int)(sinf(anim.tSec * 6.5f) * 8.0f);
            drawTintedArm(c, shL, shY - 1, x - 28 - sx, y + 7 - wave, 5, coat.furMain);
            drawTintedArm(c, shR, shY - 1, x + 28 + sx, y + 7 + wave, 5, coat.furMain);
        } else {
            drawTintedArm(c, shL, shY, x - 24 - sx, y + 15, 5, coat.furMain);
            drawTintedArm(c, shR, shY, x + 24 + sx, y + 15, 5, coat.furMain);
        }

        if (anim.isChilly) {
            c.fillRoundRect(x - 21 - sx, y + 15, 42 + sx * 2, 7, 3, pal.scarfA);
            for (int rx = x - 14; rx <= x + 14; rx += 8) c.fillRect(rx, y + 15, 3, 7, pal.scarfB);
            c.fillRoundRect(x + 8, y + 19, 9, 10, 3, pal.scarfA);
            c.fillRect(x + 8, y + 24, 9, 3, pal.scarfB);
        }

        // Tall perked bunny ears (wiggle softly on idle/happy/dance)
        int earY = y - 42;
        c.fillEllipse(x - 14 - earWig / 2, earY + 1, 9, 22, coat.furShadow);
        c.fillEllipse(x - 14 - earWig / 2, earY, 8, 21, coat.furMain);
        c.fillEllipse(x - 14 - earWig / 2, earY + 2, 4, 14, coat.earInner);
        c.fillEllipse(x + 14 + earWig / 2, earY + 1, 9, 22, coat.furShadow);
        c.fillEllipse(x + 14 + earWig / 2, earY, 8, 21, coat.furMain);
        c.fillEllipse(x + 14 + earWig / 2, earY + 2, 4, 14, coat.earInner);

        // Round bunny head
        int headY = y - 10;
        c.fillEllipse(x, headY + 1, 28 + sx, 22, coat.furShadow);
        c.fillEllipse(x, headY, 26 + sx, 21, coat.furMain);

        // Hat / accessory perched cleanly between ears
        if (!anim.isRainy) {
            if (anim.isBirthday) {
                int py = headY - 19;
                c.fillTriangle(x - 12, py, x + 12, py, x, py - 22, rgb565(248, 134, 172));
                c.drawLine(x - 8, py - 7, x + 7, py - 7, rgb565(254, 232, 126));
                c.fillCircle(x, py - 23, 3, rgb565(255, 238, 134));
            } else {
                drawAccessory(c, x, headY + 1, anim.activeAcc, pal, anim.tSec);
            }
        }

        int faceY = headY + 2;
        drawCritterFaceExpr(c, x, faceY, pal, anim, coat.furMain, coat.earInner, false);
        if (anim.isEaster) {
            int bx = x - 14 - earWig / 2, by = headY - 20;
            c.fillEllipse(bx - 5, by, 4, 3, rgb565(248, 152, 188));
            c.fillEllipse(bx + 5, by, 4, 3, rgb565(248, 152, 188));
            c.fillCircle(bx, by, 2, rgb565(254, 232, 134));
            drawEasterBasket(c, x - 26, y + 14);
        }
        drawCritterProps(c, CharacterId::Bunny, x, y, headY - 4, faceY, pal, anim);
    }

    void drawRaccoonAwake(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, ThemeId themeId, const FrameAnim& anim, const SproutRuntime& rt, bool mini = false) {
        const CharacterCoat& coat = getRaccoonCoat(themeId);
        int swish = (int)(sinf(anim.tSec * (anim.isHappy || anim.isDancing ? 6.5f : 2.6f)) * 4.0f);
        if (mini) {
            int x = cx + anim.shiverX + anim.danceSwayX;
            int y = baseY + anim.bobY;
            c.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
            // Striped tail peeking left
            c.fillEllipse(x - 15, y + 6 + swish / 2, 7, 4, coat.accentDark);
            c.fillEllipse(x - 11, y + 8 + swish / 3, 5, 4, coat.furMain);
            // Round ears
            c.fillCircle(x - 10, y - 13, 5, coat.accentDark);
            c.fillCircle(x - 10, y - 13, 3, coat.earInner);
            c.fillCircle(x + 10, y - 13, 5, coat.accentDark);
            c.fillCircle(x + 10, y - 13, 3, coat.earInner);
            // Body & head
            c.fillRoundRect(x - 12, y - 10, 24, 24, 10, coat.furShadow);
            c.fillRoundRect(x - 11, y - 11, 22, 23, 9, coat.furMain);
            c.fillEllipse(x, y + 8, 7, 5, coat.belly);
            int mFaceY = y - 1;
            // Bandit mask + cream muzzle
            c.fillEllipse(x - 5, mFaceY, 5, 3, coat.accentDark);
            c.fillEllipse(x + 5, mFaceY, 5, 3, coat.accentDark);
            c.fillEllipse(x, mFaceY + 4, 6, 4, coat.belly);
            if (anim.isSleeping || anim.isBlinking) {
                c.drawFastHLine(x - 7, mFaceY, 4, 0xFFFF);
                c.drawFastHLine(x + 3, mFaceY, 4, 0xFFFF);
            } else if (anim.isHappy) {
                c.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, 0xFFFF);
                c.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, 0xFFFF);
                c.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, 0xFFFF);
                c.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, 0xFFFF);
            } else {
                c.fillCircle(x - 5, mFaceY, 2, 0xFFFF);
                c.fillCircle(x + 5, mFaceY, 2, 0xFFFF);
                c.fillCircle(x - 5, mFaceY, 1, pal.eyeDark);
                c.fillCircle(x + 5, mFaceY, 1, pal.eyeDark);
            }
            c.drawPixel(x, mFaceY + 3, coat.accentDark);
            if (anim.isDancing) {
                uint16_t nCols[2] = {rgb565(254, 216, 118), rgb565(248, 134, 168)};
                for (int i = 0; i < 2; i++) {
                    float p = fmodf(anim.tSec * 0.85f + i * 0.5f, 1.0f);
                    drawMusicNote(c, cx + (i == 0 ? -28 : 24), baseY - 12 - (int)(p * 22.0f), nCols[i]);
                }
            }
            if (anim.isOnAir) drawCritterHeadphones(c, x, y - 4, mFaceY, true);
            return;
        }

        int x = cx + anim.shiverX + anim.danceSwayX;
        int y = baseY + anim.bobY;
        int sx = anim.squashX;

        c.fillEllipse(cx, baseY + 34, 28 - abs(anim.bobY) / 2, 7, pal.mossDark);

        // Fluffy striped raccoon tail swishing behind to the left (clear of the den!)
        c.fillEllipse(x - 23, y + 18 + swish / 3, 10, 7, coat.furMain);
        c.fillEllipse(x - 30, y + 14 + swish / 2, 10, 7, coat.accentDark);
        c.fillEllipse(x - 36, y + 10 + swish, 9, 7, coat.furMain);
        c.fillEllipse(x - 41, y + 6 + swish, 8, 6, coat.accentDark);

        // Stubby dark raccoon feet
        int footLiftL = anim.isHappy ? -3 : 0, footLiftR = anim.isHappy ? -2 : 0;
        if (anim.isDancing) {
            bool beatSide = sinf(anim.tSec * 6.5f) > 0.0f;
            footLiftL = beatSide ? -4 : 0; footLiftR = beatSide ? 0 : -4;
        }
        c.fillEllipse(x - 11, y + 30 + footLiftL, 8, 5, coat.accentDark);
        c.fillEllipse(x + 11, y + 30 + footLiftR, 8, 5, coat.accentDark);

        // Plump raccoon body & belly
        c.fillRoundRect(x - 21 - sx, y - 10, 42 + sx * 2, 39, 17, coat.furShadow);
        c.fillRoundRect(x - 19 - sx, y - 11, 38 + sx * 2, 36, 16, coat.furMain);
        c.fillEllipse(x, y + 17, 13, 10, coat.belly);

        // Connected dark-furred raccoon arms
        int shL = x - 15 - sx, shR = x + 15 + sx, shY = y + 11;
        if (anim.isTornado) {
            drawTintedArm(c, shL, shY - 3, x - 26 - sx, y - 9, 5, coat.accentDark);
            drawTintedArm(c, shR, shY - 3, x + 26 + sx, y - 9, 5, coat.accentDark);
        } else if (anim.isHappy) {
            drawTintedArm(c, shL, shY - 2, x - 28 - sx, y + 1, 5, coat.accentDark);
            drawTintedArm(c, shR, shY - 2, x + 28 + sx, y + 1, 5, coat.accentDark);
        } else if (anim.hasBubble && rt.bubbleKind == BubbleKind::Hydrate) {
            drawTintedArm(c, shL, shY, x - 24 - sx, y + 15, 5, coat.accentDark);
            drawTintedArm(c, shR, shY - 1, x + 28 + sx, y + 5, 5, coat.accentDark);
            int dx = x + 34, dy = y - 2;
            c.fillCircle(dx, dy + 3, 6, rgb565(92, 194, 248));
            c.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, rgb565(92, 194, 248));
            c.fillCircle(dx - 2, dy + 2, 2, rgb565(214, 244, 255));
        } else if (anim.isDancing) {
            int wave = (int)(sinf(anim.tSec * 6.5f) * 8.0f);
            drawTintedArm(c, shL, shY - 1, x - 28 - sx, y + 7 - wave, 5, coat.accentDark);
            drawTintedArm(c, shR, shY - 1, x + 28 + sx, y + 7 + wave, 5, coat.accentDark);
        } else {
            drawTintedArm(c, shL, shY, x - 24 - sx, y + 15, 5, coat.accentDark);
            drawTintedArm(c, shR, shY, x + 24 + sx, y + 15, 5, coat.accentDark);
        }

        if (anim.isChilly) {
            c.fillRoundRect(x - 21 - sx, y + 15, 42 + sx * 2, 7, 3, pal.scarfA);
            for (int rx = x - 14; rx <= x + 14; rx += 8) c.fillRect(rx, y + 15, 3, 7, pal.scarfB);
            c.fillRoundRect(x + 8, y + 19, 9, 10, 3, pal.scarfA);
            c.fillRect(x + 8, y + 24, 9, 3, pal.scarfB);
        }

        // Rounded raccoon ears with dark trim
        int headY = y - 10;
        c.fillCircle(x - 19, headY - 18, 9, coat.accentDark);
        c.fillCircle(x - 19, headY - 18, 6, coat.earInner);
        c.fillCircle(x + 19, headY - 18, 9, coat.accentDark);
        c.fillCircle(x + 19, headY - 18, 6, coat.earInner);

        // Chubby round raccoon head with subtle cheek fluff
        c.fillEllipse(x, headY + 1, 29 + sx, 22, coat.furShadow);
        c.fillEllipse(x, headY, 27 + sx, 21, coat.furMain);
        c.fillEllipse(x - 22, headY + 6, 8, 6, coat.belly);
        c.fillEllipse(x + 22, headY + 6, 8, 6, coat.belly);

        // Classic bandit eye mask & light snout oval
        int faceY = headY + 2;
        c.fillEllipse(x - 10, faceY, 11, 8, coat.accentDark);
        c.fillEllipse(x + 10, faceY, 11, 8, coat.accentDark);
        c.fillRect(x - 6, faceY - 4, 12, 7, coat.accentDark);
        c.fillEllipse(x, faceY + 8, 10, 6, coat.belly);

        // Hat / accessory perched cleanly between ears
        if (!anim.isRainy) {
            if (anim.isBirthday) {
                int py = headY - 19;
                c.fillTriangle(x - 12, py, x + 12, py, x, py - 22, rgb565(248, 134, 172));
                c.drawLine(x - 8, py - 7, x + 7, py - 7, rgb565(254, 232, 126));
                c.fillCircle(x, py - 23, 3, rgb565(255, 238, 134));
            } else {
                drawAccessory(c, x, headY + 1, anim.activeAcc, pal, anim.tSec);
            }
        }

        drawCritterFaceExpr(c, x, faceY, pal, anim, coat.belly, coat.accentDark, true);
        drawCritterProps(c, CharacterId::Raccoon, x, y, headY - 4, faceY, pal, anim);
    }

    void drawSproutFairyRing(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, const FrameAnim& anim, const SproutRuntime& rt) {
        // 3 back glowing pastel mini mushrooms framing Sprout
        static const uint16_t kCapCols[6] = {
            rgb565(252, 168, 204), rgb565(152, 228, 194), rgb565(254, 224, 128),
            rgb565(156, 206, 252), rgb565(216, 174, 252), rgb565(252, 192, 146)
        };
        static const int kBackX[3] = { -40, 0, 42 };
        static const int kBackY[3] = { 16, 8, 16 };
        static const int kFrontX[3] = { -32, 4, 34 };
        static const int kFrontY[3] = { 34, 40, 34 };
        bool pulse = ((int)(anim.tSec * 4.0f) % 2) == 0;
        uint16_t auraCol = pulse ? rgb565(254, 246, 196) : rgb565(218, 248, 224);

        for (int i = 0; i < 3; i++) {
            int mx = cx + kBackX[i], my = baseY + kBackY[i];
            c.fillCircle(mx, my - 2, 10, auraCol);
            c.fillRect(mx - 2, my, 4, 8, rgb565(252, 244, 228));
            c.fillEllipse(mx, my, 8, 5, kCapCols[i]);
            c.drawPixel(mx - 3, my - 1, 0xFFFF);
            c.drawPixel(mx + 2, my - 2, 0xFFFF);
        }

        // Joyful Sprout dancing right in the heart of the fairy ring
        FrameAnim fAnim = anim;
        fAnim.isHappy = true;
        fAnim.treatMunching = false;
        fAnim.isRainy = false;
        drawSproutAwake(c, cx, baseY, pal, fAnim, rt, false);

        // 3 front glowing pastel mini mushrooms closing the fairy ring
        for (int i = 0; i < 3; i++) {
            int mx = cx + kFrontX[i], my = baseY + kFrontY[i];
            c.fillCircle(mx, my - 2, 11, auraCol);
            c.fillRect(mx - 2, my, 5, 8, rgb565(252, 244, 228));
            c.fillEllipse(mx, my, 9, 5, kCapCols[i + 3]);
            c.drawPixel(mx - 3, my - 1, 0xFFFF);
            c.drawPixel(mx + 3, my - 2, 0xFFFF);
        }

        // Rising sparkly fairy-ring spores
        for (int i = 0; i < 10; i++) {
            float p = fmodf(anim.tSec * (0.45f + (i % 3) * 0.14f) + i * 0.11f, 1.0f);
            int sx = cx + (int)(sinf(anim.tSec * 2.2f + i * 1.1f) * 44.0f);
            int sy = (baseY + 34) - (int)(p * 86.0f);
            c.fillCircle(sx, sy, (i % 3 == 0) ? 2 : 1, (i % 2 == 0) ? rgb565(255, 244, 152) : rgb565(255, 198, 226));
        }
    }

    void drawTennisBall(BandCanvas& c, int bx, int by) {
        c.fillCircle(bx, by, 6, rgb565(132, 178, 42));
        c.fillCircle(bx, by, 5, rgb565(198, 246, 78));
        c.drawLine(bx - 4, by - 2, bx + 4, by + 2, 0xFFFF);
        c.drawPixel(bx - 2, by - 2, rgb565(238, 255, 176));
    }

    // --- Option B: Adorable Sitting Fluffy Shepherd-Styled Dog ---
    void drawDogAwake(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, ThemeId themeId, const FrameAnim& anim, const SproutRuntime& rt, bool mini = false) {
        const CharacterCoat& coat = getDogCoat(themeId);
        uint16_t collarCol = rgb565(222, 76, 70);
        uint16_t goldTag   = rgb565(254, 216, 98);
        uint16_t tongueCol = rgb565(246, 124, 142);
        int wag = (int)(sinf(anim.tSec * (anim.isHappy || anim.isDancing ? 11.0f : 4.0f)) * (anim.isHappy || anim.isDancing ? 6.0f : 2.5f));
        if (mini) {
            int x = cx + anim.shiverX + anim.danceSwayX;
            int y = baseY + anim.bobY;
            c.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
            c.fillEllipse(x - 14, y + 6 + wag / 2, 6, 3, coat.accentDark);
            c.fillEllipse(x - 16, y + 2 + wag / 2, 4, 3, coat.furMain);
            c.fillTriangle(x - 12, y - 8, x - 3, y - 11, x - 10, y - 24, coat.accentDark);
            c.fillTriangle(x - 10, y - 9, x - 5, y - 11, x - 9, y - 19, coat.earInner);
            c.fillTriangle(x + 12, y - 8, x + 3, y - 11, x + 10, y - 24, coat.accentDark);
            c.fillTriangle(x + 10, y - 9, x + 5, y - 11, x + 9, y - 19, coat.earInner);
            c.fillEllipse(x - 10, y + 9, 6, 5, coat.accentDark);
            c.fillEllipse(x + 10, y + 9, 6, 5, coat.accentDark);
            c.fillRoundRect(x - 12, y - 10, 24, 24, 10, coat.furShadow);
            c.fillRoundRect(x - 11, y - 11, 22, 23, 9, coat.furMain);
            c.fillEllipse(x, y + 8, 7, 5, coat.belly);
            c.drawFastHLine(x - 9, y + 3, 18, collarCol);
            c.drawFastHLine(x - 9, y + 4, 18, collarCol);
            c.fillCircle(x, y + 6, 2, goldTag);
            int mFaceY = y - 2;
            c.fillTriangle(x - 5, y - 11, x + 5, y - 11, x, y - 7, coat.accentDark);
            c.fillEllipse(x, mFaceY + 4, 6, 4, coat.belly);
            if (anim.isSleeping || anim.isBlinking) {
                c.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
                c.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
            } else if (anim.isHappy) {
                c.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, pal.eyeDark);
                c.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, pal.eyeDark);
                c.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, pal.eyeDark);
                c.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, pal.eyeDark);
            } else {
                c.fillCircle(x - 5, mFaceY, 2, pal.eyeDark);
                c.fillCircle(x + 5, mFaceY, 2, pal.eyeDark);
                c.drawPixel(x - 6, mFaceY - 1, 0xFFFF);
                c.drawPixel(x + 4, mFaceY - 1, 0xFFFF);
            }
            c.fillCircle(x, mFaceY + 3, 1, rgb565(46, 34, 32));
            c.drawPixel(x, mFaceY + 5, tongueCol);
            if (anim.isDancing) {
                uint16_t nCols[2] = {rgb565(254, 216, 118), rgb565(248, 134, 168)};
                for (int i = 0; i < 2; i++) {
                    float p = fmodf(anim.tSec * 0.85f + i * 0.5f, 1.0f);
                    drawMusicNote(c, cx + (i == 0 ? -28 : 24), baseY - 12 - (int)(p * 22.0f), nCols[i]);
                }
            }
            if (anim.isOnAir) drawCritterHeadphones(c, x, y - 4, mFaceY, true);
            return;
        }

        int x = cx + anim.shiverX + anim.danceSwayX;
        int y = baseY + anim.bobY;
        int sx = anim.squashX;

        c.fillEllipse(cx, baseY + 32, 31 - abs(anim.bobY) / 2, 7, pal.mossDark);

        // Plush curled shepherd tail wagging behind left
        c.fillEllipse(x - 25, y + 20 + wag / 3, 10, 6, coat.accentDark);
        c.fillEllipse(x - 32, y + 12 + wag / 2, 9, 6, coat.accentDark);
        c.fillEllipse(x - 34, y + 6 + wag, 6, 4, coat.furMain);

        // Seated dark haunches tucked neatly at the sides
        c.fillEllipse(x - 17 - sx, y + 19, 12, 11, coat.accentDark);
        c.fillEllipse(x + 17 + sx, y + 19, 12, 11, coat.accentDark);
        c.fillEllipse(x - 19 - sx, y + 27, 7, 4, coat.furMain);
        c.fillEllipse(x + 19 + sx, y + 27, 7, 4, coat.furMain);

        // Plump seated puppy chest & fluffy cream chest ruff
        c.fillEllipse(x, y + 11, 19 + sx, 18, coat.furShadow);
        c.fillEllipse(x, y + 10, 17 + sx, 17, coat.furMain);
        c.fillEllipse(x, y + 10, 12, 11, coat.belly);

        // Neat sitting front legs & cream paws
        int pawLiftL = anim.isHappy ? -4 : 0;
        int pawLiftR = anim.isHappy ? -2 : 0;
        if (anim.isDancing) {
            bool beatSide = sinf(anim.tSec * 6.5f) > 0.0f;
            pawLiftL = beatSide ? -5 : 0;
            pawLiftR = beatSide ? 0 : -5;
        }
        if (anim.isTornado) {
            drawTintedArm(c, x - 12, y + 8, x - 26 - sx, y - 8, 4, coat.furMain);
            drawTintedArm(c, x + 12, y + 8, x + 26 + sx, y - 8, 4, coat.furMain);
        } else if (anim.hasBubble && rt.bubbleKind == BubbleKind::Hydrate) {
            c.fillRoundRect(x - 11, y + 12, 8, 18, 4, coat.furMain);
            c.fillEllipse(x - 7, y + 29, 5, 4, coat.belly);
            drawTintedArm(c, x + 11, y + 10, x + 26 + sx, y + 3, 4, coat.furMain);
            int dx = x + 33, dy = y - 4;
            c.fillCircle(dx, dy + 3, 6, rgb565(92, 194, 248));
            c.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, rgb565(92, 194, 248));
            c.fillCircle(dx - 2, dy + 2, 2, rgb565(214, 244, 255));
        } else {
            c.fillRoundRect(x - 11, y + 12 + pawLiftL, 8, 18, 4, coat.furMain);
            c.fillRoundRect(x + 3,  y + 12 + pawLiftR, 8, 18, 4, coat.furMain);
            c.fillEllipse(x - 7, y + 29 + pawLiftL, 5, 4, coat.belly);
            c.fillEllipse(x + 7, y + 29 + pawLiftR, 5, 4, coat.belly);
        }

        // Cozy red collar + shiny gold dog tag (or warm knit scarf when chilly)
        if (anim.isChilly) {
            c.fillRoundRect(x - 19 - sx, y - 4, 38 + sx * 2, 7, 3, pal.scarfA);
            for (int rx = x - 12; rx <= x + 12; rx += 8) c.fillRect(rx, y - 4, 3, 7, pal.scarfB);
            c.fillRoundRect(x + 7, y + 1, 8, 10, 3, pal.scarfA);
            c.fillRect(x + 7, y + 6, 8, 3, pal.scarfB);
        } else {
            c.fillRoundRect(x - 15, y - 3, 30, 6, 3, collarCol);
            c.fillCircle(x, y + 4, 4, goldTag);
            c.drawPixel(x - 1, y + 3, 0xFFFF);
        }

        // Fluffy shepherd puppy head
        int headY = y - 18;
        int ew = (int)(sinf(anim.tSec * (anim.isHappy ? 7.5f : 2.2f)) * 2.0f);
        c.fillTriangle(x - 21, headY - 4, x - 5, headY - 15, x - 18 - ew / 2, headY - 42, coat.accentDark);
        c.fillTriangle(x - 18, headY - 8, x - 8, headY - 14, x - 17 - ew / 2, headY - 33, coat.earInner);
        c.fillTriangle(x + 21, headY - 4, x + 5, headY - 15, x + 18 + ew / 2, headY - 42, coat.accentDark);
        c.fillTriangle(x + 18, headY - 8, x + 8, headY - 14, x + 17 + ew / 2, headY - 33, coat.earInner);

        c.fillEllipse(x, headY + 1, 26 + sx, 21, coat.furShadow);
        c.fillEllipse(x, headY, 25 + sx, 20, coat.furMain);
        c.fillEllipse(x - 20, headY + 6, 7, 6, coat.furMain);
        c.fillEllipse(x + 20, headY + 6, 7, 6, coat.furMain);
        c.fillTriangle(x - 11, headY - 18, x + 11, headY - 18, x, headY - 9, coat.accentDark);
        c.fillEllipse(x, headY - 17, 11, 4, coat.accentDark);
        c.fillEllipse(x - 10, headY - 8, 2, 1, coat.accentDark);
        c.fillEllipse(x + 10, headY - 8, 2, 1, coat.accentDark);

        int faceY = headY + 1;
        c.fillEllipse(x, faceY + 7, 12, 8, coat.belly);

        if (!anim.isRainy) {
            if (anim.isBirthday) {
                int py = headY - 19;
                c.fillTriangle(x - 12, py, x + 12, py, x, py - 22, rgb565(248, 134, 172));
                c.drawLine(x - 8, py - 7, x + 7, py - 7, rgb565(254, 232, 126));
                c.fillCircle(x, py - 23, 3, rgb565(255, 238, 134));
            } else {
                drawAccessory(c, x, headY + 1, anim.activeAcc, pal, anim.tSec);
            }
        }

        drawCritterFaceExpr(c, x, faceY, pal, anim, coat.belly, rgb565(46, 34, 32), false);
        if (!anim.isTornado && !anim.lightningActive && !anim.isSleeping) {
            c.fillEllipse(x, faceY + 12, 3, 3, tongueCol);
        }
        drawCritterProps(c, CharacterId::Dog, x, y, headY - 4, faceY, pal, anim);
    }

    // --- Cozy Seated Calico / Tabby Kitty (5th Buddy!) ---
    void drawKittyAwake(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, ThemeId themeId, const FrameAnim& anim, const SproutRuntime& rt, bool mini = false) {
        const CharacterCoat& coat = getKittyCoat(themeId);
        uint16_t collarCol = rgb565(238, 114, 152);
        uint16_t goldBell  = rgb565(254, 218, 96);
        int swish = (int)(sinf(anim.tSec * (anim.isHappy || anim.isDancing ? 7.0f : 2.6f)) * (anim.isHappy ? 5.0f : 3.0f));
        if (mini) {
            int x = cx + anim.shiverX + anim.danceSwayX;
            int y = baseY + anim.bobY;
            c.fillEllipse(x, baseY + 14, 16, 4, pal.mossDark);
            c.fillEllipse(x - 14, y + 6 + swish / 2, 5, 3, coat.furShadow);
            c.fillCircle(x - 17, y + 1 + swish / 2, 3, coat.accentDark);
            c.fillTriangle(x - 11, y - 8, x - 3, y - 11, x - 10, y - 21, coat.furShadow);
            c.fillTriangle(x - 10, y - 9, x - 4, y - 11, x - 9, y - 19, coat.furMain);
            c.fillTriangle(x - 9, y - 10, x - 5, y - 11, x - 9, y - 16, coat.earInner);
            c.fillTriangle(x + 11, y - 8, x + 3, y - 11, x + 10, y - 21, coat.accentDark);
            c.fillTriangle(x + 9, y - 10, x + 5, y - 11, x + 9, y - 16, coat.earInner);
            c.fillRoundRect(x - 12, y - 10, 24, 24, 10, coat.furShadow);
            c.fillRoundRect(x - 11, y - 11, 22, 23, 9, coat.furMain);
            c.fillEllipse(x + 5, y - 8, 5, 4, coat.accentDark);
            c.fillEllipse(x, y + 8, 7, 5, coat.belly);
            c.drawFastHLine(x - 8, y + 3, 16, collarCol);
            c.drawFastHLine(x - 8, y + 4, 16, collarCol);
            c.fillCircle(x, y + 6, 2, goldBell);
            int mFaceY = y - 2;
            if (anim.isSleeping || anim.isBlinking) {
                c.drawFastHLine(x - 7, mFaceY, 4, pal.eyeDark);
                c.drawFastHLine(x + 3, mFaceY, 4, pal.eyeDark);
            } else if (anim.isHappy) {
                c.drawLine(x - 7, mFaceY + 1, x - 5, mFaceY - 1, pal.eyeDark);
                c.drawLine(x - 5, mFaceY - 1, x - 3, mFaceY + 1, pal.eyeDark);
                c.drawLine(x + 3, mFaceY + 1, x + 5, mFaceY - 1, pal.eyeDark);
                c.drawLine(x + 5, mFaceY - 1, x + 7, mFaceY + 1, pal.eyeDark);
            } else {
                c.fillCircle(x - 5, mFaceY, 2, pal.eyeDark);
                c.fillCircle(x + 5, mFaceY, 2, pal.eyeDark);
                c.drawPixel(x - 6, mFaceY - 1, 0xFFFF);
                c.drawPixel(x + 4, mFaceY - 1, 0xFFFF);
            }
            c.drawPixel(x, mFaceY + 3, coat.earInner);
            c.drawFastHLine(x - 13, mFaceY + 2, 4, coat.furShadow);
            c.drawFastHLine(x + 9,  mFaceY + 2, 4, coat.furShadow);
            if (anim.isDancing) {
                uint16_t nCols[2] = {rgb565(254, 216, 118), rgb565(248, 134, 168)};
                for (int i = 0; i < 2; i++) {
                    float p = fmodf(anim.tSec * 0.85f + i * 0.5f, 1.0f);
                    drawMusicNote(c, cx + (i == 0 ? -28 : 24), baseY - 12 - (int)(p * 22.0f), nCols[i]);
                }
            }
            if (anim.isOnAir) drawCritterHeadphones(c, x, y - 4, mFaceY, true);
            return;
        }

        int x = cx + anim.shiverX + anim.danceSwayX;
        int y = baseY + anim.bobY;
        int sx = anim.squashX;

        c.fillEllipse(cx, baseY + 32, 30 - abs(anim.bobY) / 2, 7, pal.mossDark);

        // Graceful curled S-curve swishing kitty tail on left
        c.fillEllipse(x - 24, y + 20 + swish / 4, 8, 5, coat.furShadow);
        c.fillEllipse(x - 31, y + 12 + swish / 2, 6, 7, coat.furMain);
        c.fillCircle(x - 30 + swish / 2, y + 3 + swish / 2, 5, coat.accentDark);

        // Seated cat haunches tucked at sides
        c.fillEllipse(x - 16 - sx, y + 19, 11, 10, coat.accentDark);
        c.fillEllipse(x + 16 + sx, y + 19, 11, 10, coat.furShadow);
        c.fillEllipse(x - 18 - sx, y + 27, 6, 4, coat.belly);
        c.fillEllipse(x + 18 + sx, y + 27, 6, 4, coat.belly);

        // Soft seated kitty chest + snowy belly fluff
        c.fillEllipse(x, y + 11, 18 + sx, 17, coat.furShadow);
        c.fillEllipse(x, y + 10, 16 + sx, 16, coat.furMain);
        c.fillEllipse(x, y + 11, 11, 11, coat.belly);

        int pawLiftL = anim.isHappy ? -4 : 0;
        int pawLiftR = anim.isHappy ? -2 : 0;
        if (anim.isDancing) {
            bool beatSide = sinf(anim.tSec * 6.5f) > 0.0f;
            pawLiftL = beatSide ? -5 : 0;
            pawLiftR = beatSide ? 0 : -5;
        }
        if (anim.isTornado) {
            drawTintedArm(c, x - 11, y + 8, x - 25 - sx, y - 8, 4, coat.furMain);
            drawTintedArm(c, x + 11, y + 8, x + 25 + sx, y - 8, 4, coat.furMain);
        } else if (anim.hasBubble && rt.bubbleKind == BubbleKind::Hydrate) {
            c.fillRoundRect(x - 10, y + 12, 7, 17, 3, coat.furMain);
            c.fillEllipse(x - 6, y + 29, 5, 3, coat.belly);
            drawTintedArm(c, x + 10, y + 10, x + 25 + sx, y + 3, 4, coat.furMain);
            int dx = x + 32, dy = y - 4;
            c.fillCircle(dx, dy + 3, 6, rgb565(92, 194, 248));
            c.fillTriangle(dx - 5, dy + 1, dx + 5, dy + 1, dx, dy - 8, rgb565(92, 194, 248));
            c.fillCircle(dx - 2, dy + 2, 2, rgb565(214, 244, 255));
        } else {
            c.fillRoundRect(x - 10, y + 12 + pawLiftL, 7, 17, 3, coat.furMain);
            c.fillRoundRect(x + 3,  y + 12 + pawLiftR, 7, 17, 3, coat.furMain);
            c.fillEllipse(x - 6, y + 29 + pawLiftL, 5, 3, coat.belly);
            c.fillEllipse(x + 6, y + 29 + pawLiftR, 5, 3, coat.belly);
        }

        if (anim.isChilly) {
            c.fillRoundRect(x - 18 - sx, y - 4, 36 + sx * 2, 7, 3, pal.scarfA);
            for (int rx = x - 12; rx <= x + 12; rx += 8) c.fillRect(rx, y - 4, 3, 7, pal.scarfB);
            c.fillRoundRect(x + 7, y + 1, 8, 10, 3, pal.scarfA);
            c.fillRect(x + 7, y + 6, 8, 3, pal.scarfB);
        } else {
            c.fillRoundRect(x - 14, y - 3, 28, 5, 2, collarCol);
            c.fillCircle(x, y + 4, 4, goldBell);
            c.drawFastHLine(x - 2, y + 5, 4, rgb565(178, 134, 42));
            c.drawPixel(x - 1, y + 2, 0xFFFF);
        }

        int headY = y - 18;
        int tw = (int)(sinf(anim.tSec * (anim.isHappy ? 6.5f : 1.8f)) * 1.5f);
        c.fillTriangle(x - 22, headY - 3, x - 5, headY - 14, x - 20 - tw / 2, headY - 36, coat.furShadow);
        c.fillTriangle(x - 20, headY - 5, x - 7, headY - 14, x - 19 - tw / 2, headY - 33, coat.furMain);
        c.fillTriangle(x - 18, headY - 7, x - 9, headY - 13, x - 17 - tw / 2, headY - 26, coat.earInner);
        c.fillTriangle(x + 22, headY - 3, x + 5, headY - 14, x + 20 + tw / 2, headY - 36, coat.accentDark);
        c.fillTriangle(x + 18, headY - 7, x + 9, headY - 13, x + 17 + tw / 2, headY - 26, coat.earInner);

        c.fillEllipse(x, headY + 1, 26 + sx, 21, coat.furShadow);
        c.fillEllipse(x, headY, 25 + sx, 20, coat.furMain);
        c.fillEllipse(x + 12, headY - 11, 10, 8, coat.accentDark);
        c.drawFastVLine(x - 3, headY - 18, 5, coat.furShadow);
        c.drawFastVLine(x,     headY - 19, 6, coat.furShadow);
        c.drawFastVLine(x + 3, headY - 18, 5, coat.furShadow);

        int faceY = headY + 2;
        c.drawLine(x - 27, faceY + 2, x - 18, faceY + 4, coat.furShadow);
        c.drawLine(x - 28, faceY + 7, x - 18, faceY + 7, coat.furShadow);
        c.drawLine(x + 18, faceY + 4, x + 27, faceY + 2, coat.furShadow);
        c.drawLine(x + 18, faceY + 7, x + 28, faceY + 7, coat.furShadow);

        if (!anim.isRainy) {
            if (anim.isBirthday) {
                int py = headY - 19;
                c.fillTriangle(x - 12, py, x + 12, py, x, py - 22, rgb565(248, 134, 172));
                c.drawLine(x - 8, py - 7, x + 7, py - 7, rgb565(254, 232, 126));
                c.fillCircle(x, py - 23, 3, rgb565(255, 238, 134));
            } else {
                drawAccessory(c, x, headY + 1, anim.activeAcc, pal, anim.tSec);
            }
        }

        drawCritterFaceExpr(c, x, faceY, pal, anim, coat.furMain, coat.earInner, false);
        drawCritterProps(c, CharacterId::Kitty, x, y, headY - 4, faceY, pal, anim);
    }

    void drawYarnBall(BandCanvas& c, int bx, int by) {
        c.fillCircle(bx, by, 7, rgb565(238, 108, 146));
        c.drawCircle(bx, by, 7, rgb565(184, 68, 104));
        c.drawLine(bx - 5, by - 2, bx + 5, by + 2, rgb565(255, 176, 198));
        c.drawLine(bx - 4, by + 4, bx + 4, by - 4, rgb565(255, 176, 198));
        c.drawLine(bx - 2, by - 5, bx + 2, by + 5, rgb565(184, 68, 104));
    }

    void drawKittyYarnChase(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, ThemeId themeId, const FrameAnim& anim, const SproutRuntime& rt) {
        float te = anim.treatElapsedSec;
        if (te < 7.2f) {
            float bxF = 80.0f + sinf(te * 2.4f) * 54.0f;
            int bx = (int)bxF;
            int by = 196 - (int)(fabsf(sinf(te * 5.2f)) * 28.0f);
            float catX = 80.0f + sinf(max(0.0f, te - 0.28f) * 2.4f) * 44.0f;
            int prevX = 142, prevY = 192;
            for (int i = 1; i <= 5; i++) {
                float u = (float)i / 5.0f;
                int tx = prevX + (int)((bx - prevX) * u);
                int ty = 196 - (int)(sinf(u * 3.14159f + te * 3.0f) * 8.0f);
                c.drawLine(prevX, prevY, tx, ty, rgb565(238, 108, 146));
                prevX = tx; prevY = ty;
            }
            FrameAnim chaseAnim = anim;
            chaseAnim.isHappy = true;
            chaseAnim.treatMunching = false;
            chaseAnim.isRainy = false;
            chaseAnim.bobY = -(int)(fabsf(sinf(te * 10.5f)) * 12.0f);
            chaseAnim.glanceX = (bx > (int)catX) ? 2 : -2;
            drawKittyAwake(c, (int)catX, baseY, pal, themeId, chaseAnim, rt, false);
            c.fillEllipse(bx, 206, 6, 2, pal.mossDark);
            drawYarnBall(c, bx, by);
        } else {
            FrameAnim winAnim = anim;
            winAnim.isHappy = true;
            winAnim.treatMunching = false;
            winAnim.isRainy = false;
            drawKittyAwake(c, cx, baseY, pal, themeId, winAnim, rt, false);
            int bx = cx + 28 + winAnim.danceSwayX;
            int by = baseY + 14 + winAnim.bobY;
            drawYarnBall(c, bx, by);
            for (int i = 0; i < 6; i++) {
                float p = fmodf((te - 7.2f) * 0.8f + i * 0.18f, 1.0f);
                int hx = cx + (int)(sinf(i * 1.4f + anim.tSec * 2.8f) * 32.0f);
                int hy = baseY - 36 - (int)(p * 30.0f);
                drawHeart(c, hx, hy, (i % 2 == 0) ? 4 : 3, (i % 2 == 0) ? pal.heartColor : rgb565(248, 146, 186));
            }
        }
    }

    void drawDogTennisFetch(BandCanvas& c, int cx, int baseY, const ThemePalette& pal, ThemeId themeId, const FrameAnim& anim, const SproutRuntime& rt) {
        float te = anim.treatElapsedSec;
        if (te < 7.2f) {
            float bxF = 78.0f + sinf(te * 2.5f) * 52.0f;
            float bounceH = fabsf(sinf(te * 5.0f)) * 46.0f;
            int bx = (int)bxF;
            int by = 198 - (int)bounceH;
            float pupX = 78.0f + sinf(te * 2.5f - 0.55f) * 46.0f;
            int hop = (int)(fabsf(sinf(te * 9.5f)) * 12.0f);
            c.fillCircle((int)pupX - 18, 204, 4, rgb565(232, 228, 212));
            c.fillCircle((int)pupX - 28, 202, 2, rgb565(218, 214, 198));
            FrameAnim chaseAnim = anim;
            chaseAnim.isHappy = true;
            chaseAnim.treatMunching = false;
            chaseAnim.isRainy = false;
            chaseAnim.bobY = -hop;
            drawDogAwake(c, (int)pupX, baseY, pal, themeId, chaseAnim, rt, false);
            c.fillEllipse(bx, 206, 6, 2, pal.mossDark);
            drawTennisBall(c, bx, by);
        } else {
            FrameAnim winAnim = anim;
            winAnim.isHappy = true;
            winAnim.treatMunching = false;
            winAnim.isRainy = false;
            drawDogAwake(c, cx, baseY, pal, themeId, winAnim, rt, false);
            int bx = cx + 28 + winAnim.danceSwayX;
            int by = baseY + 12 + winAnim.bobY;
            drawTennisBall(c, bx, by);
            for (int i = 0; i < 6; i++) {
                float p = fmodf((te - 7.2f) * 0.8f + i * 0.18f, 1.0f);
                int hx = cx + (int)(sinf(i * 1.4f + anim.tSec * 2.8f) * 32.0f);
                int hy = baseY - 36 - (int)(p * 30.0f);
                drawHeart(c, hx, hy, (i % 2 == 0) ? 4 : 3, (i % 2 == 0) ? pal.heartColor : rgb565(198, 246, 78));
            }
        }
    }

    void drawCharacterAwake(BandCanvas& c, CharacterId ch, int cx, int baseY, const ThemePalette& pal, const FrameAnim& anim, const SproutRuntime& rt, bool mini = false) {
        if (ch == CharacterId::Bunny) drawBunnyAwake(c, cx, baseY, pal, _activeTheme, anim, rt, mini);
        else if (ch == CharacterId::Raccoon) drawRaccoonAwake(c, cx, baseY, pal, _activeTheme, anim, rt, mini);
        else if (ch == CharacterId::Dog) drawDogAwake(c, cx, baseY, pal, _activeTheme, anim, rt, mini);
        else if (ch == CharacterId::Kitty) drawKittyAwake(c, cx, baseY, pal, _activeTheme, anim, rt, mini);
        else drawSproutAwake(c, cx, baseY, pal, anim, rt, mini);
    }

    void drawCharacterScaled(BandCanvas& c, CharacterId ch, ThemeId themeId, int cx, int cy, float sc, const ThemePalette& pal, bool panicked, bool running, float tSec) {
        if (ch == CharacterId::Sprout) {
            drawSproutScaled(c, cx, cy, sc, pal, panicked, running, tSec);
            return;
        }
        auto S = [sc](float v) -> int { return max(1, (int)roundf(v * sc)); };
        const CharacterCoat& coat = (ch == CharacterId::Bunny) ? getBunnyCoat(themeId)
            : (ch == CharacterId::Dog ? getDogCoat(themeId)
            : (ch == CharacterId::Kitty ? getKittyCoat(themeId) : getRaccoonCoat(themeId)));
        int x = cx, y = cy;
        if (!panicked) c.fillEllipse(x, y + S(32), S(24), S(6), pal.mossDark);
        int kick = (int)(sinf(tSec * (running ? 26.0f : 20.0f)) * S(5));
        if (ch == CharacterId::Raccoon) {
            c.fillEllipse(x - S(26), y + S(12) + kick / 2, S(12), S(6), coat.accentDark);
            c.fillEllipse(x - S(20), y + S(15), S(8), S(5), coat.furMain);
        } else if (ch == CharacterId::Dog || ch == CharacterId::Kitty) {
            c.fillEllipse(x - S(26), y + S(10) + kick / 2, S(10), S(5), coat.accentDark);
            c.fillEllipse(x - S(20), y + S(14), S(7), S(4), coat.furMain);
        } else {
            c.fillCircle(x + S(20), y + S(16), S(7), coat.belly);
        }
        c.fillEllipse(x - S(10), y + S(29) + kick, S(7), S(4), ch == CharacterId::Raccoon ? coat.accentDark : coat.furShadow);
        c.fillEllipse(x + S(10), y + S(29) - kick, S(7), S(4), ch == CharacterId::Raccoon ? coat.accentDark : coat.furShadow);
        c.fillRoundRect(x - S(20), y - S(10), S(40), S(36), S(14), coat.furMain);
        if (ch == CharacterId::Dog) {
            c.fillEllipse(x - S(11), y + S(10), S(8), S(9), coat.accentDark);
            c.fillEllipse(x + S(11), y + S(10), S(8), S(9), coat.accentDark);
        }
        c.fillEllipse(x, y + S(15), S(11), S(9), coat.belly);
        int headY = y - S(10);
        if (ch == CharacterId::Bunny) {
            c.fillEllipse(x - S(13), headY - S(28), S(7), S(18), coat.furMain);
            c.fillEllipse(x - S(13), headY - S(26), S(3), S(11), coat.earInner);
            c.fillEllipse(x + S(13), headY - S(28), S(7), S(18), coat.furMain);
            c.fillEllipse(x + S(13), headY - S(26), S(3), S(11), coat.earInner);
        } else if (ch == CharacterId::Dog) {
            c.fillTriangle(x - S(21), headY - S(5), x - S(6), headY - S(15), x - S(18), headY - S(40), coat.accentDark);
            c.fillTriangle(x - S(18), headY - S(8), x - S(9), headY - S(14), x - S(17), headY - S(32), coat.earInner);
            c.fillTriangle(x + S(21), headY - S(5), x + S(6), headY - S(15), x + S(18), headY - S(40), coat.accentDark);
            c.fillTriangle(x + S(18), headY - S(8), x + S(9), headY - S(14), x + S(17), headY - S(32), coat.earInner);
        } else if (ch == CharacterId::Kitty) {
            c.fillTriangle(x - S(20), headY - S(4), x - S(6), headY - S(14), x - S(18), headY - S(34), coat.furShadow);
            c.fillTriangle(x - S(17), headY - S(7), x - S(9), headY - S(13), x - S(16), headY - S(26), coat.earInner);
            c.fillTriangle(x + S(20), headY - S(4), x + S(6), headY - S(14), x + S(18), headY - S(34), coat.accentDark);
            c.fillTriangle(x + S(17), headY - S(7), x + S(9), headY - S(13), x + S(16), headY - S(26), coat.earInner);
        } else {
            c.fillCircle(x - S(18), headY - S(16), S(8), coat.accentDark);
            c.fillCircle(x - S(18), headY - S(16), S(5), coat.earInner);
            c.fillCircle(x + S(18), headY - S(16), S(8), coat.accentDark);
            c.fillCircle(x + S(18), headY - S(16), S(5), coat.earInner);
        }
        c.fillEllipse(x, headY, S(25), S(20), coat.furMain);
        int fy = headY + S(2);
        if (ch == CharacterId::Raccoon) {
            c.fillEllipse(x - S(9), fy, S(9), S(6), coat.accentDark);
            c.fillEllipse(x + S(9), fy, S(9), S(6), coat.accentDark);
        } else if (ch == CharacterId::Dog) {
            c.fillEllipse(x, fy + S(7), S(9), S(6), coat.belly);
        }
        if (panicked) {
            uint16_t ec = ch == CharacterId::Raccoon ? 0xFFFF : pal.eyeDark;
            c.drawLine(x - S(11), fy - S(3), x - S(6), fy, ec);
            c.drawLine(x - S(6), fy, x - S(11), fy + S(3), ec);
            c.drawLine(x + S(11), fy - S(3), x + S(6), fy, ec);
            c.drawLine(x + S(6), fy, x + S(11), fy + S(3), ec);
            c.drawCircle(x, fy + S(7), max(2, S(3)), pal.eyeDark);
        } else {
            int er = max(2, S(4));
            if (ch == CharacterId::Raccoon) {
                c.fillCircle(x - S(8), fy, er, 0xFFFF);
                c.fillCircle(x + S(8), fy, er, 0xFFFF);
                c.fillCircle(x - S(8), fy, max(1, er / 2), pal.eyeDark);
                c.fillCircle(x + S(8), fy, max(1, er / 2), pal.eyeDark);
            } else {
                c.fillCircle(x - S(8), fy, er, pal.eyeDark);
                c.fillCircle(x + S(8), fy, er, pal.eyeDark);
                c.drawPixel(x - S(9), fy - 1, 0xFFFF);
                c.drawPixel(x + S(7), fy - 1, 0xFFFF);
            }
        }
    }

    void drawCharacterVisitor(BandCanvas& c, CharacterId ch, int cx, int baseY, const ThemePalette& vPal, ThemeId vTheme, AccessoryPref vAcc, const FrameAnim& anim, bool mini = false) {
        if (ch == CharacterId::Sprout) {
            drawSproutVisitor(c, cx, baseY, vPal, vAcc, anim, mini);
            return;
        }
        if (mini) {
            SproutRuntime dummyRt{};
            FrameAnim vAnim = anim;
            vAnim.activeAcc = AccessoryPref::None;
            vAnim.shiverX = 0;
            vAnim.danceSwayX = 0;
            vAnim.bobY = (int)(sinf(anim.tSec * 3.1f + 1.4f) * 1.5f);
            vAnim.isRainy = false;
            vAnim.isOnAir = false;
            vAnim.treatMunching = false;
            vAnim.idleActivity = 0;
            vAnim.isBirthday = false;
            vAnim.isEaster = false;
            if (ch == CharacterId::Bunny) drawBunnyAwake(c, cx, baseY, vPal, vTheme, vAnim, dummyRt, true);
            else if (ch == CharacterId::Dog) drawDogAwake(c, cx, baseY, vPal, vTheme, vAnim, dummyRt, true);
            else if (ch == CharacterId::Kitty) drawKittyAwake(c, cx, baseY, vPal, vTheme, vAnim, dummyRt, true);
            else drawRaccoonAwake(c, cx, baseY, vPal, vTheme, vAnim, dummyRt, true);
            return;
        }
        // ~0.78 scale buddy sprite matching drawSproutVisitor proportions (no overlap with host at x=56)
        const CharacterCoat& coat = (ch == CharacterId::Bunny) ? getBunnyCoat(vTheme)
            : (ch == CharacterId::Dog ? getDogCoat(vTheme)
            : (ch == CharacterId::Kitty ? getKittyCoat(vTheme) : getRaccoonCoat(vTheme)));
        int x = cx;
        int hop = (int)(fabsf(sinf(anim.tSec * 3.6f + 1.2f)) * 4.0f);
        int y = baseY - hop;
        c.fillEllipse(cx, baseY + 26, 22, 6, vPal.mossDark);

        if (ch == CharacterId::Raccoon) {
            int sw = (int)(sinf(anim.tSec * 2.8f + 1.1f) * 3.0f);
            c.fillEllipse(x - 16, y + 14 + sw / 3, 7, 5, coat.furMain);
            c.fillEllipse(x - 21, y + 11 + sw / 2, 7, 5, coat.accentDark);
            c.fillEllipse(x - 26, y + 8 + sw, 6, 4, coat.furMain);
        } else if (ch == CharacterId::Dog || ch == CharacterId::Kitty) {
            int sw = (int)(sinf(anim.tSec * 4.2f + 1.1f) * 3.0f);
            c.fillEllipse(x - 17, y + 13 + sw / 3, 6, 4, coat.furMain);
            c.fillEllipse(x - 24, y + 8 + sw, 6, 4, coat.accentDark);
        } else {
            c.fillCircle(x + 17, y + 14, 7, coat.furShadow);
            c.fillCircle(x + 17, y + 13, 6, coat.belly);
        }
        uint16_t pawCol = (ch == CharacterId::Raccoon) ? coat.accentDark : coat.furShadow;
        uint16_t armCol = (ch == CharacterId::Raccoon) ? coat.accentDark : coat.furMain;
        c.fillEllipse(x - 9, y + 23, 5, 4, pawCol);
        c.fillEllipse(x + 9, y + 23, 5, 4, pawCol);
        c.fillRoundRect(x - 16, y - 9, 32, 31, 12, coat.furShadow);
        c.fillRoundRect(x - 15, y - 10, 30, 29, 11, coat.furMain);
        if (ch == CharacterId::Dog) {
            c.fillEllipse(x - 11, y + 12, 8, 8, coat.accentDark);
            c.fillEllipse(x + 11, y + 12, 8, 8, coat.accentDark);
            c.drawFastHLine(x - 11, y + 2, 22, rgb565(222, 76, 70));
            c.drawFastHLine(x - 11, y + 3, 22, rgb565(222, 76, 70));
            c.fillCircle(x, y + 5, 2, rgb565(254, 216, 98));
        } else if (ch == CharacterId::Kitty) {
            c.drawFastHLine(x - 10, y + 2, 20, rgb565(238, 114, 152));
            c.drawFastHLine(x - 10, y + 3, 20, rgb565(238, 114, 152));
            c.fillCircle(x, y + 5, 2, rgb565(254, 218, 96));
        }
        c.fillEllipse(x, y + 13, 9, 7, coat.belly);
        drawTintedArm(c, x - 12, y + 8, x - 19, y + 12, 4, armCol);
        drawTintedArm(c, x + 12, y + 8, x + 19, y + 12, 4, armCol);

        int headY = y - 10;
        if (ch == CharacterId::Bunny) {
            int ew = (int)(sinf(anim.tSec * 3.2f + 1.0f) * 1.5f);
            int earY = y - 34;
            c.fillEllipse(x - 10 - ew, earY + 1, 7, 16, coat.furShadow);
            c.fillEllipse(x - 10 - ew, earY, 6, 15, coat.furMain);
            c.fillEllipse(x - 10 - ew, earY + 2, 3, 10, coat.earInner);
            c.fillEllipse(x + 10 + ew, earY + 1, 7, 16, coat.furShadow);
            c.fillEllipse(x + 10 + ew, earY, 6, 15, coat.furMain);
            c.fillEllipse(x + 10 + ew, earY + 2, 3, 10, coat.earInner);
        } else if (ch == CharacterId::Dog) {
            c.fillTriangle(x - 18, headY - 5, x - 5, headY - 13, x - 15, headY - 34, coat.accentDark);
            c.fillTriangle(x - 16, headY - 7, x - 7, headY - 12, x - 14, headY - 27, coat.earInner);
            c.fillTriangle(x + 18, headY - 5, x + 5, headY - 13, x + 15, headY - 34, coat.accentDark);
            c.fillTriangle(x + 16, headY - 7, x + 7, headY - 12, x + 14, headY - 27, coat.earInner);
        } else if (ch == CharacterId::Kitty) {
            c.fillTriangle(x - 18, headY - 4, x - 5, headY - 12, x - 16, headY - 30, coat.furShadow);
            c.fillTriangle(x - 15, headY - 7, x - 8, headY - 12, x - 14, headY - 23, coat.earInner);
            c.fillTriangle(x + 18, headY - 4, x + 5, headY - 12, x + 16, headY - 30, coat.accentDark);
            c.fillTriangle(x + 15, headY - 7, x + 8, headY - 12, x + 14, headY - 23, coat.earInner);
        } else {
            c.fillCircle(x - 14, headY - 14, 7, coat.accentDark);
            c.fillCircle(x - 14, headY - 14, 4, coat.earInner);
            c.fillCircle(x + 14, headY - 14, 7, coat.accentDark);
            c.fillCircle(x + 14, headY - 14, 4, coat.earInner);
        }
        c.fillEllipse(x, headY + 1, 22, 17, coat.furShadow);
        c.fillEllipse(x, headY, 21, 16, coat.furMain);

        int fy = headY + 2;
        if (ch == CharacterId::Raccoon) {
            c.fillEllipse(x - 8, fy, 8, 6, coat.accentDark);
            c.fillEllipse(x + 8, fy, 8, 6, coat.accentDark);
            c.fillRect(x - 4, fy - 3, 8, 5, coat.accentDark);
            c.fillEllipse(x, fy + 6, 7, 4, coat.belly);
        } else if (ch == CharacterId::Dog) {
            c.fillTriangle(x - 8, headY - 14, x + 8, headY - 14, x, headY - 7, coat.accentDark);
            c.fillEllipse(x, fy + 6, 8, 5, coat.belly);
        } else if (ch == CharacterId::Kitty) {
            c.fillEllipse(x + 9, headY - 8, 7, 6, coat.accentDark);
            c.drawFastHLine(x - 22, fy + 3, 6, coat.furShadow);
            c.drawFastHLine(x + 16, fy + 3, 6, coat.furShadow);
        }
        if (vAcc != AccessoryPref::None) {
            drawAccessory(c, x, headY + 3, vAcc, vPal, anim.tSec);
        }
        c.fillEllipse(x - 11, fy + 4, 3, 2, vPal.blush);
        c.fillEllipse(x + 11, fy + 4, 3, 2, vPal.blush);
        if (anim.isHappy) {
            uint16_t ec = (ch == CharacterId::Raccoon) ? 0xFFFF : vPal.eyeDark;
            c.drawLine(x - 10, fy + 1, x - 7, fy - 2, ec);
            c.drawLine(x - 7, fy - 2, x - 4, fy + 1, ec);
            c.drawLine(x + 4, fy + 1, x + 7, fy - 2, ec);
            c.drawLine(x + 7, fy - 2, x + 10, fy + 1, ec);
        } else if (ch == CharacterId::Raccoon) {
            c.fillCircle(x - 7, fy, 4, 0xFFFF);
            c.fillCircle(x + 7, fy, 4, 0xFFFF);
            c.fillCircle(x - 7, fy, 2, vPal.eyeDark);
            c.fillCircle(x + 7, fy, 2, vPal.eyeDark);
        } else {
            c.fillCircle(x - 7, fy, 3, vPal.eyeDark);
            c.fillCircle(x + 7, fy, 3, vPal.eyeDark);
            c.drawPixel(x - 8, fy - 1, 0xFFFF);
            c.drawPixel(x + 6, fy - 1, 0xFFFF);
        }
        c.fillEllipse(x, fy + 4, 2, 1, (ch == CharacterId::Raccoon || ch == CharacterId::Dog) ? coat.accentDark : coat.earInner);
        c.drawFastHLine(x - 3, fy + 6, 6, vPal.eyeDark);
    }

    // --- Visiting Buddy Sprite (uses visitor's real theme & hat!) ---
    void drawSproutVisitor(BandCanvas& c, int cx, int baseY, const ThemePalette& vPal, AccessoryPref vAcc, const FrameAnim& anim, bool mini = false) {
        if (mini) {
            int x = cx;
            int y = baseY + (int)(sinf(anim.tSec * 3.1f + 1.4f) * 1.5f);
            c.fillEllipse(x, baseY + 14, 15, 4, vPal.mossDark);
            c.fillRoundRect(x - 11, y - 5, 22, 18, 7, vPal.stemShadow);
            c.fillRoundRect(x - 10, y - 6, 20, 18, 7, vPal.stemMain);
            c.fillEllipse(x, y - 6, 17, 3, vPal.capUnder);
            c.fillEllipse(x, y - 14, 21, 10, vPal.capDark);
            c.fillEllipse(x, y - 15, 20, 9, vPal.capMain);
            c.fillCircle(x - 9, y - 17, 3, vPal.capSpot);
            c.fillCircle(x + 8, y - 17, 3, vPal.capSpot);
            c.fillCircle(x, y - 20, 2, vPal.capSpot);
            c.fillCircle(x - 4, y + 3, 2, vPal.eyeDark);
            c.fillCircle(x + 4, y + 3, 2, vPal.eyeDark);
            c.fillEllipse(x - 7, y + 6, 2, 1, vPal.blush);
            c.fillEllipse(x + 7, y + 6, 2, 1, vPal.blush);
            c.drawFastHLine(x - 1, y + 7, 3, vPal.eyeDark);
            return;
        }
        // ~0.78 scale buddy with phase-offset bounce, real cap colors & hat!
        int x = cx;
        int hop = (int)(fabsf(sinf(anim.tSec * 3.6f + 1.2f)) * 4.0f);
        int y = baseY - hop;
        c.fillEllipse(cx, baseY + 26, 22, 6, vPal.mossDark);
        c.fillEllipse(x - 9, y + 23, 5, 4, vPal.stemShadow);
        c.fillEllipse(x + 9, y + 23, 5, 4, vPal.stemShadow);
        c.fillRoundRect(x - 17, y - 9, 34, 31, 12, vPal.stemShadow);
        c.fillRoundRect(x - 16, y - 10, 32, 29, 11, vPal.stemMain);
        drawSproutArm(c, x - 12, y + 8, x - 20, y + 12, 4, vPal);
        drawSproutArm(c, x + 12, y + 8, x + 20, y + 12, 4, vPal);
        c.fillEllipse(x, y - 6, 29, 5, vPal.capUnder);
        int capY = y - 21;
        c.fillEllipse(x, capY + 2, 36, 17, vPal.capDark);
        c.fillEllipse(x, capY, 35, 16, vPal.capMain);
        c.fillEllipse(x - 5, capY - 7, 16, 6, vPal.capHighlight);
        c.fillEllipse(x - 18, capY - 1, 6, 4, vPal.capSpot);
        c.fillEllipse(x + 17, capY - 2, 7, 5, vPal.capSpot);
        c.fillEllipse(x, capY - 9, 6, 4, vPal.capSpot);
        if (vAcc != AccessoryPref::None) {
            drawAccessory(c, x, capY + 4, vAcc, vPal, anim.tSec);
        }
        int fy = y + 6;
        c.fillEllipse(x - 11, fy + 4, 4, 2, vPal.blush);
        c.fillEllipse(x + 11, fy + 4, 4, 2, vPal.blush);
        if (anim.isHappy) {
            c.drawLine(x - 10, fy + 1, x - 7, fy - 3, vPal.eyeDark);
            c.drawLine(x - 7, fy - 3, x - 4, fy + 1, vPal.eyeDark);
            c.drawLine(x + 4, fy + 1, x + 7, fy - 3, vPal.eyeDark);
            c.drawLine(x + 7, fy - 3, x + 10, fy + 1, vPal.eyeDark);
        } else {
            c.fillCircle(x - 7, fy, 4, vPal.eyeDark);
            c.fillCircle(x + 7, fy, 4, vPal.eyeDark);
            c.drawPixel(x - 8, fy - 1, 0xFFFF);
            c.drawPixel(x + 6, fy - 1, 0xFFFF);
        }
        c.drawFastHLine(x - 3, fy + 6, 6, vPal.eyeDark);
    }

    // --- 6-Digit PIN Pairing Modal Overlay ---
    void drawPairingOverlay(BandCanvas& c, const SproutRuntime& rt, const ThemePalette& pal, unsigned long now) {
        if (!rt.pairingActive || !isSpanActive(now, rt.pairStartMs, rt.pairDurMs)) return;
        c.fillRoundRect(14, 24, 212, 192, 16, rgb565(24, 32, 28));
        c.drawRoundRect(14, 24, 212, 192, 16, pal.clockAccent);
        c.drawRoundRect(15, 25, 210, 190, 15, pal.clockAccent);

        c.fillRoundRect(114, 44, 12, 10, 4, pal.stemMain);
        c.fillEllipse(120, 42, 13, 6, pal.capMain);
        c.fillCircle(115, 41, 2, pal.capSpot);
        c.fillCircle(125, 41, 2, pal.capSpot);

        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(rgb565(254, 246, 232));
        c.drawString("Pair with PC", 120, 68, 4);

        char pinBuf[10];
        if (strlen(rt.pairPin) == 6) {
            snprintf(pinBuf, sizeof(pinBuf), "%c%c%c %c%c%c",
                     rt.pairPin[0], rt.pairPin[1], rt.pairPin[2],
                     rt.pairPin[3], rt.pairPin[4], rt.pairPin[5]);
        } else {
            strncpy(pinBuf, "------", sizeof(pinBuf) - 1);
            pinBuf[sizeof(pinBuf) - 1] = '\0';
        }
        c.fillRoundRect(30, 86, 180, 48, 12, rgb565(40, 52, 46));
        c.drawRoundRect(30, 86, 180, 48, 12, pal.mossLight);
        c.s.setTextColor(rgb565(255, 238, 152));
        c.drawString(pinBuf, 120, 111, 4);

        c.s.setTextColor(pal.clockSubtext);
        c.drawString("Enter code in app", 120, 152, 2);
        if (rt.pairRequestHost[0] != '\0') {
            char hbuf[26];
            snprintf(hbuf, sizeof(hbuf), "PC: %.20s", rt.pairRequestHost);
            c.s.setTextColor(rgb565(188, 214, 198));
            c.drawString(hbuf, 120, 170, 2);
        } else {
            char idbuf[26];
            snprintf(idbuf, sizeof(idbuf), "ID: %s", rt.deviceId);
            c.s.setTextColor(rgb565(188, 214, 198));
            c.drawString(idbuf, 120, 170, 2);
        }

        int barW = 168;
        unsigned long elapsed = now - rt.pairStartMs;
        float remFrac = (rt.pairDurMs > 0 && elapsed < rt.pairDurMs)
            ? (1.0f - (float)elapsed / (float)rt.pairDurMs)
            : 0.0f;
        int fillW = constrain((int)(barW * remFrac), 0, barW);
        c.fillRoundRect(36, 192, barW, 8, 4, rgb565(52, 66, 58));
        if (fillW > 0) {
            c.fillRoundRect(36, 192, fillW, 8, 4, pal.clockAccent);
        }
    }

    // --- Guided 3-Step Accelerometer Calibration Overlay ---
    void drawMiniYellowCube(BandCanvas& c, int cx, int cy, int tiltMode, float tSec) {
        uint16_t caseMain = rgb565(245, 200, 59);
        uint16_t caseHi   = rgb565(255, 228, 118);
        uint16_t caseShad = rgb565(198, 152, 32);
        uint16_t bezel    = rgb565(32, 38, 36);
        uint16_t screenBg = rgb565(88, 156, 126);
        uint16_t capCol   = rgb565(228, 92, 74);

        if (tiltMode == 1) {
            // Flat on desk
            c.drawFastHLine(cx - 46, cy + 23, 92, rgb565(118, 146, 128));
            c.fillRoundRect(cx - 22, cy - 20, 44, 42, 7, caseMain);
            c.drawRoundRect(cx - 22, cy - 20, 44, 42, 7, caseHi);
            c.fillRoundRect(cx - 15, cy - 13, 30, 28, 4, bezel);
            c.fillRect(cx - 12, cy - 10, 24, 22, screenBg);
            c.fillCircle(cx, cy + 4, 4, rgb565(250, 240, 222));
            c.fillEllipse(cx, cy - 1, 7, 4, capCol);
        } else if (tiltMode == 2) {
            // Tilting left with animated nudge + left arrow
            int sway = (int)(sinf(tSec * 4.2f) * 3.0f);
            int bx = cx - 4 + sway;
            c.fillTriangle(bx - 16, cy - 22, bx + 20, cy - 8, bx - 22, cy + 16, caseMain);
            c.fillTriangle(bx + 20, cy - 8, bx + 14, cy + 24, bx - 22, cy + 16, caseShad);
            c.fillCircle(bx - 1, cy + 3, 14, caseMain);
            c.fillRoundRect(bx - 12, cy - 8, 22, 20, 4, bezel);
            c.fillRect(bx - 9, cy - 5, 16, 14, screenBg);
            c.fillEllipse(bx - 1, cy + 1, 5, 3, capCol);
            // Animated left arrow
            int ax = cx - 46 - (int)(fabsf(sinf(tSec * 4.5f)) * 7.0f);
            c.fillTriangle(ax, cy, ax + 11, cy - 8, ax + 11, cy + 8, rgb565(132, 226, 152));
            c.fillRect(ax + 11, cy - 3, 10, 6, rgb565(132, 226, 152));
        } else {
            // Tilting forward (screen facing slightly downward, top yellow face visible)
            int pitch = (int)(fabsf(sinf(tSec * 4.0f)) * 4.0f);
            c.fillRoundRect(cx - 24, cy - 20 + pitch, 48, 16, 5, caseHi);
            c.fillRoundRect(cx - 21, cy - 8 + pitch, 42, 28, 6, caseMain);
            c.drawRoundRect(cx - 21, cy - 8 + pitch, 42, 28, 6, caseShad);
            c.fillRoundRect(cx - 14, cy - 2 + pitch, 28, 17, 4, bezel);
            c.fillRect(cx - 11, cy + 1 + pitch, 22, 11, screenBg);
            c.fillEllipse(cx, cy + 6 + pitch, 5, 2, capCol);
            // Animated down/forward arrow on right
            int ay = cy + 6 + (int)(fabsf(sinf(tSec * 4.5f)) * 7.0f);
            c.fillTriangle(cx + 42, ay + 12, cx + 34, ay + 1, cx + 50, ay + 1, rgb565(132, 226, 152));
            c.fillRect(cx + 39, ay - 9, 6, 10, rgb565(132, 226, 152));
        }
    }

    void drawImuCalOverlay(BandCanvas& c, const SproutRuntime& rt, const ThemePalette& pal, unsigned long now) {
        if (rt.imuCalStep == 0) return;
        float tSec = now * 0.001f;

        c.fillRoundRect(14, 18, 212, 204, 16, rgb565(24, 32, 28));
        c.drawRoundRect(14, 18, 212, 204, 16, rgb565(245, 200, 59));
        c.drawRoundRect(15, 19, 210, 202, 15, rgb565(245, 200, 59));

        c.s.setTextDatum(MC_DATUM);
        if (rt.imuCalStep == 1) {
            c.s.setTextColor(rgb565(255, 232, 128));
            c.drawString("Calibrate 1/3", 120, 38, 4);
            drawMiniYellowCube(c, 120, 96, 1, tSec);
            c.s.setTextColor(rgb565(254, 246, 232));
            c.drawString("Set Flat on Desk", 120, 146, 2);
            c.s.setTextColor(rt.imuCalSteady ? rgb565(142, 232, 158) : pal.clockSubtext);
            c.drawString(rt.imuCalSteady ? "Hold still..." : "Place upright & steady", 120, 166, 2);
        } else if (rt.imuCalStep == 2) {
            c.s.setTextColor(rgb565(255, 232, 128));
            c.drawString("Calibrate 2/3", 120, 38, 4);
            drawMiniYellowCube(c, 120, 96, 2, tSec);
            c.s.setTextColor(rgb565(254, 246, 232));
            c.drawString("Tilt Cube Left", 120, 146, 2);
            c.s.setTextColor(rt.imuCalSteady ? rgb565(142, 232, 158) : pal.clockSubtext);
            c.drawString(rt.imuCalSteady ? "Hold still..." : "Tilt ~45 deg left", 120, 166, 2);
        } else if (rt.imuCalStep == 3) {
            c.s.setTextColor(rgb565(255, 232, 128));
            c.drawString("Calibrate 3/3", 120, 38, 4);
            drawMiniYellowCube(c, 120, 96, 3, tSec);
            c.s.setTextColor(rgb565(254, 246, 232));
            c.drawString("Tilt Forward", 120, 146, 2);
            c.s.setTextColor(rt.imuCalSteady ? rgb565(142, 232, 158) : pal.clockSubtext);
            c.drawString(rt.imuCalSteady ? "Hold still..." : "Tip screen toward desk", 120, 166, 2);
        } else {
            // Step 4: Live tilt test mirror!
            c.s.setTextColor(rgb565(142, 232, 158));
            c.drawString("Calibrated!", 120, 38, 4);
            c.fillRoundRect(68, 62, 104, 68, 12, rgb565(36, 48, 42));
            c.drawRoundRect(68, 62, 104, 68, 12, pal.mossLight);
            c.drawFastHLine(78, 96, 84, rgb565(56, 72, 64));
            c.drawFastVLine(120, 70, 52, rgb565(56, 72, 64));
            int dx = constrain((int)roundf(rt.imuTiltX * 36.0f), -36, 36);
            int dy = constrain((int)roundf(rt.imuTiltY * 20.0f), -20, 20);
            c.fillRoundRect(120 + dx - 11, 96 + dy - 11, 22, 22, 5, rgb565(245, 200, 59));
            c.fillRect(120 + dx - 6, 96 + dy - 6, 12, 12, rgb565(46, 118, 92));
            c.s.setTextColor(rgb565(254, 246, 232));
            c.drawString("Tilt Cube to Test!", 120, 148, 2);
            c.s.setTextColor(rgb565(142, 232, 158));
            c.drawString("Saved! Click Done in app", 120, 168, 2);
        }

        // Bottom progress bar
        int barW = 168;
        int fillW = constrain((barW * (int)rt.imuCalPct) / 100, 0, barW);
        c.fillRoundRect(36, 192, barW, 10, 5, rgb565(52, 66, 58));
        if (fillW > 0) {
            uint16_t barCol = (rt.imuCalStep == 4 || rt.imuCalSteady) ? rgb565(132, 226, 152) : rgb565(245, 200, 59);
            c.fillRoundRect(36, 192, fillW, 10, 5, barCol);
        }
    }

    // --- Fun Motion Toy: Rolling Meadow Toy (Berry / Carrot / Cookie / Tennis Ball) ---
    void drawRollingToy(BandCanvas& c, CharacterId ch, int tx, int ty, float tSec) {
        c.fillEllipse(tx, ty + 8, 8, 3, rgb565(48, 82, 56));
        float spin = tSec * 7.5f;
        int sx = (int)(cosf(spin) * 3.0f);
        int sy = (int)(sinf(spin) * 3.0f);
        if (ch == CharacterId::Bunny) {
            // Rolling Carrot
            c.fillEllipse(tx, ty, 8, 5, rgb565(242, 128, 44));
            c.drawFastVLine(tx - 2, ty - 3, 6, rgb565(204, 96, 26));
            c.drawFastVLine(tx + 2, ty - 3, 6, rgb565(204, 96, 26));
            c.fillCircle(tx + (sx >= 0 ? 7 : -7), ty - 1, 3, rgb565(94, 192, 82));
        } else if (ch == CharacterId::Raccoon) {
            // Rolling Chocolate-Chip Cookie
            c.fillCircle(tx, ty, 7, rgb565(214, 166, 104));
            c.drawCircle(tx, ty, 7, rgb565(168, 122, 68));
            c.fillCircle(tx + sx, ty + sy, 1, rgb565(74, 46, 30));
            c.fillCircle(tx - sx, ty - sy, 1, rgb565(74, 46, 30));
            c.fillCircle(tx - sy, ty + sx, 1, rgb565(74, 46, 30));
        } else if (ch == CharacterId::Dog) {
            // Rolling Tennis Ball
            c.fillCircle(tx, ty, 7, rgb565(198, 238, 64));
            c.drawCircle(tx, ty, 7, rgb565(142, 184, 38));
            c.drawLine(tx - 4 + sx / 2, ty - 4, tx + 4 + sx / 2, ty + 4, 0xFFFF);
        } else if (ch == CharacterId::Kitty) {
            // Rolling Coral-Pink Yarn Ball!
            drawYarnBall(c, tx, ty);
        } else {
            // Rolling Wild Berry (Sprout)
            c.fillCircle(tx, ty, 7, rgb565(216, 68, 92));
            c.fillCircle(tx - 2 + sx / 2, ty - 2 + sy / 2, 2, rgb565(255, 168, 184));
            c.fillEllipse(tx, ty - 6, 4, 2, rgb565(104, 194, 92));
        }
    }

    // --- Fun Motion Toy: Curious "?" Badge on Desk Knock ---
    void drawCuriousMark(BandCanvas& c, int cx, int cy, float tSec) {
        int by = cy - (int)(fabsf(sinf(tSec * 7.0f)) * 5.0f);
        c.fillRoundRect(cx - 11, by - 12, 22, 22, 8, rgb565(254, 246, 228));
        c.drawRoundRect(cx - 11, by - 12, 22, 22, 8, rgb565(216, 108, 72));
        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(rgb565(198, 74, 52));
        c.drawString("?", cx, by - 1, 2);
    }

    // --- Fun Motion Toy: Snowglobe / Sparkle Shake Swirl ---
    void drawSnowglobeSwirl(BandCanvas& c, ThemeId theme, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        static const uint16_t kSparkleCols[4] = {
            rgb565(255, 242, 148), rgb565(255, 186, 214),
            rgb565(168, 232, 255), rgb565(255, 252, 240)
        };
        bool snowMode = anim.isSnowy || anim.isDecember;
        bool sakuraMode = (theme == ThemeId::Sakura) || anim.isSpringSakura;
        bool autumnMode = (theme == ThemeId::Autumn) || anim.isAutumnLeaves;
        for (int i = 0; i < 22; i++) {
            float ang = anim.tSec * (2.6f + (i % 4) * 0.45f) + i * 0.62f;
            float rad = 28.0f + (float)((i * 19) % 92) + sinf(anim.tSec * 3.1f + i) * 10.0f;
            int px = 120 + (int)(cosf(ang) * rad);
            int py = 122 + (int)(sinf(ang) * rad * 0.85f);
            if (px < 4 || px > 236 || py < 28 || py > 234) continue;
            if (snowMode) {
                c.fillCircle(px, py, (i % 3 == 0) ? 2 : 1, 0xFFFF);
            } else if (sakuraMode) {
                c.fillEllipse(px, py, 3, 2, (i % 2 == 0) ? rgb565(255, 188, 212) : rgb565(255, 232, 242));
            } else if (autumnMode) {
                c.fillEllipse(px, py, 3, 2, (i % 2 == 0) ? rgb565(242, 142, 58) : rgb565(222, 86, 56));
            } else {
                uint16_t sc = kSparkleCols[i % 4];
                c.fillCircle(px, py, (i % 3 == 0) ? 2 : 1, sc);
                if (i % 4 == 0) {
                    c.drawPixel(px - 3, py, 0xFFFF);
                    c.drawPixel(px + 3, py, 0xFFFF);
                }
            }
        }
    }

    // --- Hold-to-Unpair Progress Bar (3s..8s on top pad) ---
    void drawUnpairHoldBar(BandCanvas& c, const SproutRuntime& rt, const ThemePalette& pal) {
        if (rt.unpairHoldPct == 0) return;
        c.fillRoundRect(28, 14, 184, 36, 12, rgb565(36, 26, 28));
        c.drawRoundRect(28, 14, 184, 36, 12, rgb565(228, 86, 84));
        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(0xFFFF);
        c.drawString("Hold to unpair...", 120, 26, 2);
        int barW = 156;
        int fillW = constrain((barW * (int)rt.unpairHoldPct) / 100, 0, barW);
        c.fillRoundRect(42, 37, barW, 6, 3, rgb565(72, 48, 52));
        if (fillW > 0) {
            c.fillRoundRect(42, 37, fillW, 6, 3, rgb565(234, 92, 88));
        }
    }

    void drawPetScene(BandCanvas& c, const SproutConfig& cfg, const SproutRuntime& rt, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        // 1. Sky gradient
        drawGradientBg(c, anim.skyTop, anim.skyBot, 168);

        // 2. Sky celestial bodies / storm clouds / lightning
        if (anim.isTornado || anim.isStormy) {
            uint16_t darkCloud = anim.lightningActive ? rgb565(178, 188, 206) : rgb565(56, 66, 82);
            uint16_t midCloud = anim.lightningActive ? rgb565(204, 214, 232) : rgb565(76, 88, 102);
            int d1 = (int)fmodf(anim.tSec * 12.0f, 290.0f) - 40;
            drawCloud(c, 18, 36, 13, darkCloud);
            drawCloud(c, 84, 32, 14, midCloud);
            drawCloud(c, 152, 36, 13, darkCloud);
            drawCloud(c, d1, 52, 10, midCloud);
            if (anim.lightningActive) {
                drawLightningBolt(c, 118, 46);
            }
        } else if (anim.isNight) {
            // Twinkling little stars
            static const int sx[9] = {24, 52, 92, 128, 164, 208, 38, 148, 222};
            static const int sy[9] = {24, 48, 20, 38, 26, 44, 76, 62, 74};
            for (int i = 0; i < 9; i++) {
                bool bright = ((now / 320UL + i * 3) % 5) != 0;
                uint16_t scol = bright ? rgb565(254, 246, 204) : rgb565(132, 146, 178);
                c.drawPixel(sx[i], sy[i], scol);
                if (bright && (i % 2 == 0)) {
                    c.drawPixel(sx[i] - 1, sy[i], scol);
                    c.drawPixel(sx[i] + 1, sy[i], scol);
                    c.drawPixel(sx[i], sy[i] - 1, scol);
                    c.drawPixel(sx[i], sy[i] + 1, scol);
                }
            }
            // Warm crescent moon (top-left)
            if (!anim.hasBubble) {
                c.fillCircle(42, 42, 14, rgb565(254, 242, 184));
                c.fillCircle(49, 38, 12, lerp565(anim.skyTop, anim.skyBot, 58));
            }
        } else {
            // Sun during clear/morning/afternoon/dusk
            if (!anim.isRainy && !anim.isSnowy && !anim.hasBubble) {
                int sunY = anim.isDusk ? 72 : (anim.isMorning ? 56 : 42);
                uint16_t sunHalo = anim.isDusk ? rgb565(252, 188, 134) : rgb565(254, 236, 166);
                uint16_t sunCore = anim.isDusk ? rgb565(254, 152, 96) : rgb565(255, 224, 112);
                c.fillCircle(46, sunY, 17, sunHalo);
                c.fillCircle(46, sunY, 12, sunCore);
            }
            // Soft drifting clouds
            int drift1 = (int)fmodf(anim.tSec * 6.0f, 290.0f) - 40;
            int drift2 = (int)fmodf(anim.tSec * 4.2f + 130.0f, 290.0f) - 40;
            uint16_t cloudCol = anim.isRainy ? rgb565(174, 188, 198) : rgb565(250, 248, 242);
            if (!anim.hasBubble) {
                drawCloud(c, drift1, 44, 10, cloudCol);
                drawCloud(c, drift2, 68, 8, cloudCol);
            }
        }

        // 3. Distant soft woodland pine silhouettes
        // Treat Easter Egg #3: Pastel Cottagecore Rainbow arching across the sky!
        if (anim.treatKind == 3) {
            static const uint16_t kArcCols[4] = {
                rgb565(248, 128, 138), rgb565(254, 212, 124),
                rgb565(138, 224, 152), rgb565(146, 206, 250)
            };
            for (int rIdx = 0; rIdx < 4; rIdx++) {
                float rad = 104.0f - rIdx * 6.0f;
                int prevX = 120 - (int)rad, prevY = 172;
                for (int i = 1; i <= 20; i++) {
                    float ang = 3.1415926f + (3.1415926f * i) / 20.0f;
                    int px = 120 + (int)roundf(cosf(ang) * rad);
                    int py = 172 + (int)roundf(sinf(ang) * (rad * 0.88f));
                    c.drawLine(prevX, prevY, px, py, kArcCols[rIdx]);
                    c.drawLine(prevX, prevY + 1, px, py + 1, kArcCols[rIdx]);
                    prevX = px;
                    prevY = py;
                }
            }
        }
        uint16_t treeCol = anim.isNight ? rgb565(32, 54, 48) : lerp565(pal.hillBack, anim.skyBot, 70);
        c.fillTriangle(12, 156, 30, 112, 48, 156, treeCol);
        c.fillTriangle(46, 158, 68, 120, 90, 158, treeCol);
        c.fillTriangle(94, 156, 114, 118, 134, 156, treeCol);

        // 4. Rolling cottagecore meadow hills
        uint16_t hb = (anim.isNight || anim.isStormy || anim.isTornado) ? lerp565(pal.hillBack, rgb565(14, 22, 32), 115) : pal.hillBack;
        uint16_t hf = (anim.isNight || anim.isStormy || anim.isTornado) ? lerp565(pal.hillFront, rgb565(14, 22, 32), 115) : pal.hillFront;
        c.fillEllipse(65, 190, 110, 48, hb);
        c.fillEllipse(190, 194, 105, 52, hb);

        if (anim.isTornado) {
            drawTornadoFunnel(c, anim);
        }

        c.fillRect(0, 176, SCREEN_W, 64, hf);
        c.fillEllipse(115, 204, 155, 42, hf);

        // Cozy wildflowers & grass tufts on meadow
        c.fillCircle(24, 212, 3, pal.flowerA);
        c.fillCircle(42, 222, 2, pal.flowerB);
        c.fillCircle(124, 218, 3, pal.flowerB);
        c.fillCircle(146, 226, 2, pal.flowerA);
        c.fillCircle(218, 214, 3, pal.flowerA);
        c.drawLine(32, 206, 30, 199, pal.mossLight);
        c.drawLine(34, 206, 37, 200, pal.mossLight);
        c.drawLine(134, 208, 132, 201, pal.mossLight);
        c.drawLine(136, 208, 139, 202, pal.mossLight);

        // 5. Character-specific cozy home (with sleeping buddy inside if asleep!)
        drawCharacterHome(c, cfg.character, pal, anim, now);

        // Rare Woodland Visitors: Robin perched on mossy roof
        if (anim.visitorKind == 3) {
            int rx = 172, ry = 104 + (int)(sinf(anim.tSec * 3.0f) > 0.7f ? -2 : 0);
            c.fillEllipse(rx, ry, 7, 5, rgb565(98, 76, 64));
            c.fillEllipse(rx - 2, ry + 1, 4, 3, rgb565(228, 108, 78));
            c.fillCircle(rx - 5, ry - 4, 4, rgb565(98, 76, 64));
            c.drawPixel(rx - 7, ry - 4, 0xFFFF);
            c.fillTriangle(rx - 9, ry - 4, rx - 12, ry - 3, rx - 9, ry - 2, rgb565(244, 194, 78));
        }

        // Birthday Cake Slice sitting next to Sprout!
        if (anim.isBirthday && !anim.isSleeping) {
            int kx = 126, ky = 202;
            c.fillEllipse(kx, ky + 7, 13, 4, pal.mossDark);
            c.fillRoundRect(kx - 10, ky - 2, 20, 9, 2, rgb565(254, 240, 212));
            c.fillRect(kx - 10, ky + 1, 20, 2, rgb565(248, 146, 174));
            c.fillRect(kx - 1, ky - 10, 3, 8, rgb565(252, 212, 118));
            bool fl = ((now / 160UL) % 2) == 0;
            c.fillCircle(kx, ky - 12, fl ? 3 : 2, rgb565(255, 196, 72));
        }

        // Hidden Bunny Easter eggs nestled in the meadow grass!
        if (cfg.character == CharacterId::Bunny && anim.isEaster && !anim.isSleeping) {
            c.fillEllipse(142, 212, 4, 5, rgb565(146, 226, 178));
            c.drawFastHLine(139, 212, 7, 0xFFFF);
            c.fillEllipse(152, 216, 4, 5, rgb565(198, 168, 246));
            c.drawPixel(152, 215, rgb565(254, 232, 134));
        }

        // 6. Awake character standing happily in the meadow, OR away signpost, OR hosting a friend, OR Windy skit!
        if (!anim.isSleeping) {
            if (rt.visitState == VisitState::Away) {
                drawVisitSignpost(c, 64, 178, pal, rt, anim, false);
            } else if (rt.visitState == VisitState::Hosting) {
                drawCharacterAwake(c, cfg.character, 56, 172, pal, anim, rt, false);
                AccessoryPref vAcc = resolveActiveAccessory(rt.peerAcc, rt.year, rt.month, rt.day);
                const ThemePalette& vPal = getThemePalette(rt.peerTheme);
                drawCharacterVisitor(c, rt.peerCharacter, 126, 182, vPal, rt.peerTheme, vAcc, anim, false);
                drawVisitorNamePill(c, 126, 226, rt.peerName, vPal);
                int hy = 128 + (int)(sinf(anim.tSec * 2.8f) * 6.0f);
                if (sinf(anim.tSec * 1.4f) > -0.2f) {
                    drawHeart(c, 92, hy, 4, pal.heartColor);
                }
            } else if (anim.isWindy && !anim.isHappy) {
                float wp = fmodf(anim.tSec, 6.4f);
                if (wp < 1.5f) {
                    FrameAnim brace = anim;
                    brace.shiverX = ((now / 45UL) % 2 == 0) ? -2 : 2;
                    drawCharacterAwake(c, cfg.character, 78 + (int)(wp * 4.0f), 172, pal, brace, rt, false);
                } else if (wp < 3.2f) {
                    float u = (wp - 1.5f) / 1.7f;
                    int fx = 84 + (int)(u * 92.0f);
                    int fy = 170 - (int)(sinf(u * 2.4f) * 68.0f) - (int)(u * 24.0f);
                    float sc = 1.0f - u * 0.56f;
                    drawCharacterScaled(c, cfg.character, cfg.theme, fx, fy, sc, pal, true, false, anim.tSec);
                } else if (wp < 5.5f) {
                    float u = (wp - 3.2f) / 2.3f;
                    int rx = 166 - (int)(u * 88.0f);
                    int bounce = -(int)(fabsf(sinf(anim.tSec * 22.0f)) * (4.0f + u * 5.0f));
                    int ry = 142 + (int)(u * 30.0f) + bounce;
                    float sc = 0.44f + u * 0.56f;
                    c.fillCircle(rx + (int)(18 * sc), ry + (int)(26 * sc), max(2, (int)(4 * sc)), rgb565(228, 224, 206));
                    c.fillCircle(rx + (int)(26 * sc), ry + (int)(24 * sc), max(1, (int)(3 * sc)), rgb565(214, 212, 194));
                    drawCharacterScaled(c, cfg.character, cfg.theme, rx, ry, sc, pal, false, true, anim.tSec);
                } else {
                    drawCharacterAwake(c, cfg.character, 78, 172, pal, anim, rt, false);
                }
            } else if (anim.treatKind == 5 && cfg.character == CharacterId::Bunny) {
                // Bunny Hidden Treat #5: Carrot Avalanche!
                drawBunnyCarrotAvalanche(c, 78, 172, pal, cfg.theme, anim, rt);
            } else if (anim.treatKind == 5 && cfg.character == CharacterId::Raccoon) {
                // Raccoon Hidden Treat #5: Trashcan Treasure Dive with bitten apple core!
                drawRaccoonTrashcanDive(c, 60, 204, pal, cfg.theme, anim, rt);
            } else if (anim.treatKind == 5 && cfg.character == CharacterId::Dog) {
                // Dog Hidden Treat #5: Tennis Ball Fetch Zoomies!
                drawDogTennisFetch(c, 78, 172, pal, cfg.theme, anim, rt);
            } else if (anim.treatKind == 5 && cfg.character == CharacterId::Kitty) {
                // Kitty Hidden Treat #5: Yarn Ball Chase!
                drawKittyYarnChase(c, 78, 172, pal, cfg.theme, anim, rt);
            } else if (anim.treatKind == 5 && cfg.character == CharacterId::Sprout) {
                // Sprout Hidden Treat #5: Glowing Fairy Ring of pastel mini mushrooms!
                drawSproutFairyRing(c, 78, 172, pal, anim, rt);
            } else if (anim.treatKind == 4) {
                // Treat Easter Egg #4: Joyful Sugar Zoomies across the meadow with sparkle dust!
                int zx = 78 + (int)(sinf(anim.tSec * 4.5f) * 32.0f);
                int dir = (cosf(anim.tSec * 4.5f) >= 0.0f) ? -1 : 1;
                for (int di = 1; di <= 3; di++) {
                    c.fillCircle(zx + dir * (di * 12), 198 - (di % 2) * 4, 5 - di, (di == 1) ? rgb565(254, 232, 152) : rgb565(238, 232, 214));
                }
                drawCharacterAwake(c, cfg.character, zx, 172, pal, anim, rt, false);
            } else if (anim.isTumbling) {
                // Steep-tilt playful roly-poly tumble & bounce back up!
                float u = constrain(anim.tumbleElapsedSec / 1.45f, 0.0f, 1.0f);
                int dir = (anim.tumbleDir >= 0) ? 1 : -1;
                int tx;
                int ty;
                if (u < 0.72f) {
                    float p = u / 0.72f;
                    tx = constrain(78 + (int)(dir * p * 74.0f), 36, 204);
                    int bounce = -(int)(fabsf(sinf(p * 9.42f)) * 18.0f);
                    ty = 182 + bounce;
                    // Trailing meadow dust puffs
                    for (int di = 1; di <= 3; di++) {
                        int dux = constrain(tx - dir * (di * 15), 14, 226);
                        c.fillCircle(dux, 204 - (di % 2) * 5, 6 - di, rgb565(234, 230, 212));
                    }
                    drawCharacterScaled(c, cfg.character, cfg.theme, tx, ty, 0.86f, pal, true, true, anim.tSec);
                } else {
                    float p = (u - 0.72f) / 0.28f;
                    int endX = constrain(78 + dir * 74, 36, 204);
                    tx = endX + (int)((78 - endX) * p);
                    drawCharacterAwake(c, cfg.character, tx, 172, pal, anim, rt, false);
                }
            } else {
                int standX = anim.toyActive
                    ? constrain(anim.toyBuddyX, 38, 202)
                    : constrain(78 + anim.tiltShiftX, 40, 134);
                drawCharacterAwake(c, cfg.character, standX, 172, pal, anim, rt, false);
                if (anim.toyActive) {
                    drawRollingToy(c, cfg.character, anim.toyX, 204, anim.tSec);
                }
                if (anim.isDizzy) {
                    drawDizzyStars(c, standX, 116, anim.tSec);
                }
                if (anim.isCurious) {
                    drawCuriousMark(c, standX + 26, 118, anim.tSec);
                }
                if (anim.treatKind == 1) {
                    // Treat Easter Egg #1: Shimmering Golden Berry Sparkle Ring!
                    for (int si = 0; si < 8; si++) {
                        float ang = anim.tSec * 3.0f + si * 0.7854f;
                        int sx2 = standX + (int)(cosf(ang) * 50.0f);
                        int sy2 = 158 + (int)(sinf(ang) * 34.0f);
                        uint16_t sc = (si % 2 == 0) ? rgb565(255, 236, 128) : rgb565(255, 168, 206);
                        c.fillCircle(sx2, sy2, 2, sc);
                        c.drawPixel(sx2 - 3, sy2, 0xFFFF);
                        c.drawPixel(sx2 + 3, sy2, 0xFFFF);
                    }
                } else if (anim.treatKind == 2) {
                    // Treat Easter Egg #2: Adorable Mini Baby Buddy hops up!
                    drawCharacterAwake(c, cfg.character, constrain(standX + 48, 88, 162), 198, pal, anim, rt, true);
                }
            }
        } else if (anim.isCurious) {
            // Sleepy curious "?" above cottage doorway on gentle desk knock!
            drawCuriousMark(c, 178, 142, anim.tSec);
        }

        // Snowglobe / Sparkle shake swirl foreground!
        if (anim.isSnowglobe) {
            drawSnowglobeSwirl(c, cfg.theme, pal, anim, now);
        }

        // Treat Easter Egg #3: Three colorful fluttering butterflies!
        if (anim.treatKind == 3 && !anim.isSleeping) {
            static const uint16_t kBCols[3] = {
                rgb565(254, 168, 202), rgb565(254, 224, 124), rgb565(146, 224, 252)
            };
            bool flap = ((now / 100UL) % 2) == 0;
            for (int bi = 0; bi < 3; bi++) {
                float bp = fmodf(anim.tSec * (0.18f + 0.04f * bi) + bi * 0.34f, 1.0f);
                int bx = (int)(bp * 250.0f) - 10;
                int by = 78 + bi * 24 + (int)(sinf(anim.tSec * 3.5f + bi * 1.6f) * 14.0f);
                c.fillEllipse(bx - 4, by, flap ? 5 : 2, flap ? 4 : 3, kBCols[bi]);
                c.fillEllipse(bx + 4, by, flap ? 5 : 2, flap ? 4 : 3, kBCols[bi]);
                c.drawFastVLine(bx, by - 2, 5, rgb565(72, 54, 42));
            }
        }

        // 7. Weather & Magic foreground particles
        if (anim.isNewYears && anim.isNight) {
            static const uint16_t kFwCols[4] = {
                rgb565(255, 224, 114), rgb565(248, 114, 152),
                rgb565(126, 216, 255), rgb565(168, 244, 142)
            };
            for (int f = 0; f < 2; f++) {
                float fp = fmodf(anim.tSec * 0.45f + f * 0.5f, 1.0f);
                int fcx = f == 0 ? 78 : 162;
                int fcy = f == 0 ? 44 : 56;
                int rad = 4 + (int)(fp * 20.0f);
                uint16_t col = kFwCols[(int)(anim.tSec * 0.5f + f) % 4];
                if (fp < 0.78f) {
                    for (int a = 0; a < 8; a++) {
                        float ang = a * 0.7854f;
                        int px = fcx + (int)(cosf(ang) * rad);
                        int py = fcy + (int)(sinf(ang) * rad);
                        c.fillCircle(px, py, 1, col);
                    }
                }
            }
        }
        if (anim.visitorKind == 4 && anim.isNight) {
            float sp = fmodf(anim.tSec * 0.35f, 1.0f);
            int sx2 = 220 - (int)(sp * 190.0f);
            int sy2 = 22 + (int)(sp * 48.0f);
            c.drawLine(sx2, sy2, sx2 + 24, sy2 - 6, rgb565(255, 246, 204));
            c.fillCircle(sx2, sy2, 2, 0xFFFF);
        }

        if (anim.isWindy) {
            uint16_t gustCol = rgb565(242, 248, 246);
            for (int i = 0; i < 6; i++) {
                int gx = ((int)(now / 4UL) + i * 67) % 300 - 50;
                int gy = 54 + i * 28 + (int)(sinf(anim.tSec * 4.0f + i) * 6.0f);
                c.drawFastHLine(gx, gy, 28 + (i % 3) * 10, gustCol);
                c.drawFastHLine(gx + 6, gy + 1, 18, gustCol);
            }
            for (int i = 0; i < 7; i++) {
                int lx = ((int)(now / 5UL) + i * 51) % 260 - 15;
                int ly = 72 + i * 22 + (int)(sinf(anim.tSec * 7.0f + i * 1.4f) * 12.0f);
                c.fillEllipse(lx, ly, 4, 2, (i % 2 == 0) ? pal.mossLight : pal.flowerA);
            }
        } else if (anim.isRainy || anim.isTornado) {
            uint16_t rainCol = anim.lightningActive ? rgb565(244, 250, 255) : rgb565(178, 218, 246);
            int dropCount = anim.isStormy ? 26 : 18;
            for (int i = 0; i < dropCount; i++) {
                int rx = (i * 37 + (int)(now / 14UL)) % SCREEN_W;
                int ry = (i * 53 + (int)(now / (anim.isStormy ? 5UL : 7UL))) % SCREEN_H;
                c.drawLine(rx, ry, rx - (anim.isStormy ? 5 : 3), ry + 9, rainCol);
            }
        } else if (anim.isSnowy) {
            for (int i = 0; i < 18; i++) {
                int sx = (i * 41 + (int)(sinf(anim.tSec + i) * 14.0f) + SCREEN_W) % SCREEN_W;
                int sy = (i * 29 + (int)(now / 26UL)) % SCREEN_H;
                c.fillCircle(sx, sy, (i % 3 == 0) ? 2 : 1, 0xFFFF);
            }
        } else if (anim.isNight || anim.isDusk) {
            // Drifting warm golden cottagecore fireflies!
            for (int i = 0; i < 7; i++) {
                int fx = 24 + (i * 33) + (int)(sinf(anim.tSec * 1.1f + i * 1.7f) * 14.0f);
                int fy = 110 + (i % 3) * 34 + (int)(cosf(anim.tSec * 1.4f + i) * 10.0f);
                bool glow = sinf(anim.tSec * 3.0f + i * 2.1f) > -0.2f;
                if (glow) {
                    c.fillCircle(fx, fy, 3, rgb565(120, 114, 48));
                    c.fillCircle(fx, fy, 1, rgb565(255, 242, 138));
                }
            }
        } else if (anim.isSpringSakura) {
            for (int i = 0; i < 10; i++) {
                int px = (i * 29 + (int)(now / 28UL) + (int)(sinf(anim.tSec * 1.8f + i) * 10.0f) + SCREEN_W) % SCREEN_W;
                int py = (i * 37 + (int)(now / 34UL)) % SCREEN_H;
                c.fillEllipse(px, py, 3, 2, (i % 2 == 0) ? rgb565(255, 198, 218) : rgb565(255, 232, 240));
            }
        } else if (anim.isAutumnLeaves) {
            for (int i = 0; i < 9; i++) {
                int px = (i * 31 + (int)(now / 24UL) + (int)(sinf(anim.tSec * 1.5f + i) * 12.0f) + SCREEN_W) % SCREEN_W;
                int py = (i * 41 + (int)(now / 30UL)) % SCREEN_H;
                c.fillEllipse(px, py, 3, 2, (i % 2 == 0) ? rgb565(232, 128, 56) : rgb565(214, 82, 52));
            }
        }

        // Rare Woodland Visitors: Butterfly & Snail
        if (anim.visitorKind == 1) {
            float bp = fmodf(anim.tSec * 0.14f, 1.0f);
            int bx = (int)(bp * 260.0f) - 10;
            int by = 92 + (int)(sinf(anim.tSec * 3.0f) * 14.0f);
            bool flap = ((now / 110UL) % 2) == 0;
            c.fillEllipse(bx - 4, by, flap ? 5 : 2, flap ? 4 : 3, rgb565(252, 218, 124));
            c.fillEllipse(bx + 4, by, flap ? 5 : 2, flap ? 4 : 3, rgb565(252, 218, 124));
            c.drawFastVLine(bx, by - 2, 5, rgb565(72, 54, 42));
        } else if (anim.visitorKind == 2) {
            float sp = fmodf(anim.tSec * 0.06f, 1.0f);
            int nx = 218 - (int)(sp * 90.0f);
            int ny = 222;
            c.fillEllipse(nx, ny, 7, 3, rgb565(222, 198, 162));
            c.fillCircle(nx + 2, ny - 5, 5, rgb565(172, 118, 78));
            c.drawCircle(nx + 2, ny - 5, 3, rgb565(118, 78, 48));
            c.drawLine(nx - 6, ny - 2, nx - 9, ny - 6, rgb565(222, 198, 162));
        }

        // Floating musical notes while Sprout dances!
        if (anim.isDancing) {
            static const uint16_t kNoteCols[3] = {
                rgb565(254, 218, 112), rgb565(248, 134, 168), rgb565(132, 224, 246)
            };
            static const int kNoteOffX[3] = {-36, 40, 8};
            for (int i = 0; i < 3; i++) {
                float p = fmodf(anim.tSec * 0.72f + i * 0.33f, 1.0f);
                int nx = 78 + kNoteOffX[i] + (int)(sinf(anim.tSec * 3.8f + i * 2.1f) * 6.0f);
                int ny = 122 - (int)(p * 44.0f);
                drawMusicNote(c, nx, ny, kNoteCols[i]);
            }
        }

        // 8. Floating affection hearts & Focus-complete confetti!
        if (anim.isConfetti) {
            static const uint16_t kConfCols[5] = {
                rgb565(248, 114, 132), rgb565(254, 224, 114),
                rgb565(132, 206, 122), rgb565(126, 202, 248), rgb565(214, 168, 248)
            };
            for (int i = 0; i < 18; i++) {
                int cx = (i * 43 + (int)(sinf(anim.tSec * 3.0f + i) * 14.0f) + SCREEN_W) % SCREEN_W;
                int cy = (i * 31 + (int)(now / 12UL)) % SCREEN_H;
                c.fillRect(cx, cy, (i % 2 == 0) ? 4 : 3, 3, kConfCols[i % 5]);
            }
        }
        for (int i = 0; i < MAX_HEARTS; i++) {
            if (_hearts[i].active) {
                drawHeart(c, (int)_hearts[i].x, (int)_hearts[i].y, _hearts[i].size, pal.heartColor);
            }
        }

        // 9. Subtle top corner weather/time pills OR Focus Timer pill OR severe alert badge OR temporary speech bubble
        if (anim.hasBubble) {
            drawSpeechBubble(c, rt, pal);
        } else if (anim.isFocusing) {
            // Cozy Focus Timer countdown pill at top center!
            uint16_t pillBg = rgb565(34, 46, 40);
            c.fillRoundRect(42, 8, 156, 28, 12, pillBg);
            c.drawRoundRect(42, 8, 156, 28, 12, pal.clockAccent);
            uint32_t m = rt.timerRemSec / 60;
            uint32_t s = rt.timerRemSec % 60;
            char fbuf[36];
            snprintf(fbuf, sizeof(fbuf), "%s %02lu:%02lu%s",
                     rt.timerLabel, (unsigned long)m, (unsigned long)s,
                     rt.timerPaused ? " ||" : "");
            c.s.setTextDatum(MC_DATUM);
            c.s.setTextColor(rgb565(254, 246, 232));
            c.drawString(fbuf, 120, 20, 2);
            // Tiny progress bar along bottom edge of Focus pill
            int barW = 132;
            float prog = (rt.timerTotalSec > 0) ? (1.0f - (float)rt.timerRemSec / (float)rt.timerTotalSec) : 0.0f;
            int fillW = constrain((int)(barW * prog), 0, barW);
            c.fillRect(54, 31, barW, 3, rgb565(58, 74, 66));
            if (fillW > 0) c.fillRect(54, 31, fillW, 3, pal.clockAccent);
        } else {
            uint16_t pillBg = anim.isNight ? rgb565(24, 30, 48) : rgb565(44, 58, 52);
            if (anim.isTornado || (anim.isStormy && !anim.isSleeping)) {
                bool blink = ((now / 450UL) % 2) == 0;
                uint16_t alertBg = anim.isTornado
                    ? (blink ? rgb565(214, 52, 48) : rgb565(156, 36, 34))
                    : (blink ? rgb565(222, 134, 42) : rgb565(168, 96, 32));
                c.fillRoundRect(8, 8, 92, 22, 11, alertBg);
                c.s.setTextDatum(MC_DATUM);
                c.s.setTextColor(0xFFFF);
                c.drawString(anim.isTornado ? "! TORNADO" : "! STORM", 54, 19, 2);
            } else if (rt.weatherValid) {
                c.fillRoundRect(8, 8, 66, 22, 11, pillBg);
                drawMiniWeatherIcon(c, 20, 19, rt.weatherKind, anim.isNight);
                int dispTemp = cfg.useCelsius ? (int)roundf(rt.tempC) : (int)roundf(rt.tempC * 9.0f / 5.0f + 32.0f);
                char tbuf[12];
                snprintf(tbuf, sizeof(tbuf), "%d%s", dispTemp, cfg.useCelsius ? "C" : "F");
                c.s.setTextDatum(ML_DATUM);
                c.s.setTextColor(rgb565(252, 244, 228));
                c.drawString(tbuf, 31, 19, 2);
            }
            if (rt.timeValid) {
                char clk[12];
                formatShortTime(clk, sizeof(clk), rt.hour, rt.minute, cfg.use24h);
                int w = cfg.use24h ? 48 : 66;
                c.fillRoundRect(SCREEN_W - w - 8, 8, w, 22, 11, pillBg);
                c.s.setTextDatum(MC_DATUM);
                c.s.setTextColor(rgb565(252, 244, 228));
                c.drawString(clk, SCREEN_W - w / 2 - 8, 19, 2);
            }
        }
        drawUnpairHoldBar(c, rt, pal);
        drawPairingOverlay(c, rt, pal, now);
        drawImuCalOverlay(c, rt, pal, now);
    }

    // --- SCENE 2: Cozy Desk Clock & Date Mode ---
    void drawClockScene(BandCanvas& c, const SproutConfig& cfg, const SproutRuntime& rt, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        drawGradientBg(c, pal.clockBgTop, pal.clockBgBot, SCREEN_H);

        // Subtle twinkling firefly/star dots in upper background
        for (int i = 0; i < 6; i++) {
            int fx = 22 + i * 38 + (int)(sinf(anim.tSec * 0.9f + i) * 8.0f);
            int fy = 24 + (i % 2) * 20 + (int)(cosf(anim.tSec * 1.1f + i) * 5.0f);
            if (sinf(anim.tSec * 2.4f + i * 1.8f) > 0.0f) {
                c.fillCircle(fx, fy, 1, pal.clockAccent);
            }
        }

        // Top subtle Wi-Fi / Name header (shows both buddies while hosting!)
        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(pal.clockSubtext);
        if (rt.visitState == VisitState::Hosting && rt.peerName[0] != '\0') {
            char hdr[36];
            formatHostingHeader(cfg.name, rt.peerName, hdr, sizeof(hdr));
            c.drawString(hdr, 120, 22, 2);
        } else {
            c.drawString(cfg.name, 120, 22, 2);
        }

        // Big readable Time display!
        int dispH = rt.timeValid ? rt.hour : 12;
        int dispM = rt.timeValid ? rt.minute : 0;
        bool isPm = dispH >= 12;
        if (!cfg.use24h) {
            dispH = dispH % 12;
            if (dispH == 0) dispH = 12;
        }
        char timeBuf[8];
        if (cfg.use24h) {
            snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", dispH, dispM);
        } else {
            snprintf(timeBuf, sizeof(timeBuf), "%d:%02d", dispH, dispM);
        }

        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(pal.clockText);
        int timeX = cfg.use24h ? 120 : 104;
        c.drawString(timeBuf, timeX, 74, 6);

        if (!cfg.use24h) {
            // Cute AM/PM pill badge
            c.fillRoundRect(184, 58, 36, 22, 8, pal.clockAccent);
            c.s.setTextDatum(MC_DATUM);
            c.s.setTextColor(rgb565(255, 250, 244));
            c.drawString(isPm ? "PM" : "AM", 202, 69, 2);
        }

        // Cozy Date line
        static const char* kDays[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        static const char* kMonths[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        char dateBuf[24];
        if (rt.timeValid) {
            int wd = constrain(rt.weekday, 0, 6);
            int mo = constrain(rt.month - 1, 0, 11);
            snprintf(dateBuf, sizeof(dateBuf), "%s, %s %d", kDays[wd], kMonths[mo], rt.day);
        } else {
            snprintf(dateBuf, sizeof(dateBuf), "Cozy Desk Mode");
        }
        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(pal.clockSubtext);
        c.drawString(dateBuf, 120, 116, 4);

        // On Air OR Weather OR Windows "Now Playing" pill on Cozy Clock!
        uint16_t pillCol = lerp565(pal.clockBgTop, pal.hillFront, 55);
        if (anim.isOnAir) {
            bool pulse = ((now / 700UL) % 2) == 0;
            uint16_t dotCol = pulse ? rgb565(255, 96, 104) : rgb565(196, 48, 56);
            c.fillRoundRect(16, 138, 208, 26, 13, rgb565(64, 24, 30));
            c.drawRoundRect(16, 138, 208, 26, 13, rgb565(224, 68, 76));
            c.fillCircle(30, 151, 4, dotCol);
            char callBuf[36];
            snprintf(callBuf, sizeof(callBuf), "ON AIR - %s", rt.onAirApp[0] ? rt.onAirApp : "In a Call");
            c.s.setTextDatum(ML_DATUM);
            c.s.setTextColor(0xFFFF);
            c.drawString(callBuf, 42, 151, 2);
        } else if (rt.mediaPlaying && rt.mediaTitle[0] != '\0') {
            c.fillRoundRect(16, 138, 208, 26, 13, pillCol);
            c.drawRoundRect(16, 138, 208, 26, 13, pal.clockAccent);
            // Cute drawn eighth-note icon!
            c.fillCircle(30, 155, 3, pal.clockAccent);
            c.drawFastVLine(32, 145, 10, pal.clockAccent);
            c.drawLine(32, 145, 37, 147, pal.clockAccent);
            c.drawLine(32, 146, 37, 148, pal.clockAccent);

            char np[120];
            if (rt.mediaArtist[0] != '\0') {
                snprintf(np, sizeof(np), "%s - %s", rt.mediaTitle, rt.mediaArtist);
            } else {
                snprintf(np, sizeof(np), "%s", rt.mediaTitle);
            }
            // Zero-heap marquee scroll if longer than 22 chars
            int npLen = (int)strlen(np);
            char shown[24];
            if (npLen <= 22) {
                memcpy(shown, np, npLen + 1);
            } else {
                static const char kSep[8] = "   *   "; // 7 chars
                int cycle = npLen + 7;
                int shift = (int)((now / 260UL) % (unsigned long)cycle);
                for (int i = 0; i < 22; i++) {
                    int idx = (shift + i) % cycle;
                    shown[i] = (idx < npLen) ? np[idx] : kSep[idx - npLen];
                }
                shown[22] = '\0';
            }
            c.s.setTextDatum(ML_DATUM);
            c.s.setTextColor(pal.clockText);
            c.drawString(shown, 42, 151, 2);
        } else {
            bool showCountdown = (rt.eventDays >= 0 && rt.eventLabel[0] != '\0') && (((now / 5000UL) % 2) == 0);
            bool showGame = (rt.gameQuiet && rt.gameName[0] != '\0') && !showCountdown && (((now / 5000UL) % 2) == 1);
            if (showCountdown) {
                c.fillRoundRect(26, 138, 188, 26, 13, pillCol);
                c.drawRoundRect(26, 138, 188, 26, 13, pal.flowerA);
                char ebuf[36];
                if (rt.eventDays == 0) snprintf(ebuf, sizeof(ebuf), "Today: %s!", rt.eventLabel);
                else if (rt.eventDays == 1) snprintf(ebuf, sizeof(ebuf), "1d until %s!", rt.eventLabel);
                else snprintf(ebuf, sizeof(ebuf), "%dd until %s", rt.eventDays, rt.eventLabel);
                c.s.setTextDatum(MC_DATUM);
                c.s.setTextColor(pal.clockText);
                c.drawString(ebuf, 120, 151, 2);
            } else if (showGame) {
                c.fillRoundRect(26, 138, 188, 26, 13, pillCol);
                c.drawRoundRect(26, 138, 188, 26, 13, pal.mossLight);
                char gbuf[34];
                snprintf(gbuf, sizeof(gbuf), "Playing %s", rt.gameName);
                c.s.setTextDatum(MC_DATUM);
                c.s.setTextColor(pal.clockText);
                c.drawString(gbuf, 120, 151, 2);
            } else {
                c.fillRoundRect(46, 138, 148, 26, 13, pillCol);
                if (rt.weatherValid) {
                    drawMiniWeatherIcon(c, 64, 151, rt.weatherKind, anim.isNight);
                    int dispTemp = cfg.useCelsius ? (int)roundf(rt.tempC) : (int)roundf(rt.tempC * 9.0f / 5.0f + 32.0f);
                    char wbuf[28];
                    snprintf(wbuf, sizeof(wbuf), "%d%s - %s", dispTemp, cfg.useCelsius ? "C" : "F", weatherKindLabel(rt.weatherKind));
                    c.s.setTextDatum(ML_DATUM);
                    c.s.setTextColor(pal.clockText);
                    c.drawString(wbuf, 78, 151, 2);
                } else {
                    c.s.setTextDatum(MC_DATUM);
                    c.s.setTextColor(pal.clockSubtext);
                    char fbuf[36];
                    if (anim.isSleeping) snprintf(fbuf, sizeof(fbuf), "%s is snoozing", cfg.name);
                    else snprintf(fbuf, sizeof(fbuf), "Double-tap for %s", cfg.name);
                    c.drawString(fbuf, 120, 151, 2);
                }
            }
        }

        // Bottom mossy meadow strip + mini Sprout (or visit signpost / buddy pair!)
        c.fillEllipse(120, 234, 150, 34, pal.hillBack);
        c.fillEllipse(120, 240, 155, 28, pal.hillFront);
        c.fillCircle(42, 224, 3, pal.flowerA);
        c.fillCircle(196, 222, 3, pal.flowerB);
        if (rt.visitState == VisitState::Away) {
            drawVisitSignpost(c, 120, 208, pal, rt, anim, true);
        } else if (rt.visitState == VisitState::Hosting) {
            drawCharacterAwake(c, cfg.character, 94, 208, pal, anim, rt, true);
            AccessoryPref vAcc = resolveActiveAccessory(rt.peerAcc, rt.year, rt.month, rt.day);
            drawCharacterVisitor(c, rt.peerCharacter, 146, 208, getThemePalette(rt.peerTheme), rt.peerTheme, vAcc, anim, true);
        } else {
            int miniX = constrain(120 + anim.tiltShiftX, 82, 158);
            drawCharacterAwake(c, cfg.character, miniX, 208, pal, anim, rt, true);
            if (anim.isDizzy) {
                drawDizzyStars(c, miniX, 176, anim.tSec);
            }
            if (anim.isCurious) {
                drawCuriousMark(c, miniX + 20, 178, anim.tSec);
            }
        }

        if (anim.isSnowglobe) {
            drawSnowglobeSwirl(c, cfg.theme, pal, anim, now);
        }

        // Hearts & speech bubble still work in Clock mode!
        drawHeartsBatch(c, pal, anim, now);
        if (anim.hasBubble) {
            drawSpeechBubble(c, rt, pal);
        }
        drawUnpairHoldBar(c, rt, pal);
        drawPairingOverlay(c, rt, pal, now);
        drawImuCalOverlay(c, rt, pal, now);
    }

    void drawHeartsBatch(BandCanvas& c, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        static const uint16_t kRainbow[5] = {
            rgb565(248, 114, 132), rgb565(254, 214, 108),
            rgb565(132, 224, 146), rgb565(126, 206, 250), rgb565(214, 158, 250)
        };
        for (int i = 0; i < MAX_HEARTS; i++) {
            if (_hearts[i].active) {
                uint16_t hc = (anim.rainbowHearts || anim.treatKind > 0) ? kRainbow[(i + (int)(now / 180UL)) % 5] : pal.heartColor;
                drawHeart(c, (int)_hearts[i].x, (int)_hearts[i].y, _hearts[i].size, hc);
            }
        }
    }

    void drawDizzyStars(BandCanvas& c, int cx, int cy, float tSec) {
        static const uint16_t kStarCols[3] = {
            rgb565(255, 232, 112), rgb565(255, 196, 126), rgb565(255, 248, 178)
        };
        for (int i = 0; i < 3; i++) {
            float ang = tSec * 5.2f + i * 2.0944f;
            int sx = cx + (int)(cosf(ang) * 20.0f);
            int sy = cy + (int)(sinf(ang) * 6.0f);
            uint16_t col = kStarCols[i];
            c.fillCircle(sx, sy, 2, col);
            c.drawFastHLine(sx - 4, sy, 9, col);
            c.drawFastVLine(sx, sy - 4, 9, col);
        }
    }

    // --- SCENE 3: Cozy PC Apothecary "Potion Jars" Stats View ---
    void drawPotionJar(BandCanvas& c, int cx, int baseY, const char* label, int pct, uint16_t liqCol, uint16_t liqHi, float tSec, int phaseIdx, float tiltX = 0.0f, bool sloshing = false) {
        int clamped = (pct < 0) ? 0 : (pct > 100 ? 100 : pct);
        int bw = 46, bh = 74;
        int bx = cx - bw / 2, by = baseY - bh;

        uint16_t glass = rgb565(56, 72, 68);
        uint16_t rim = rgb565(184, 214, 206);
        c.fillRoundRect(bx, by, bw, bh, 12, glass);

        if (pct >= 0 && clamped > 0) {
            int maxFill = bh - 12;
            int fillH = max(5, (maxFill * clamped) / 100);
            int fy = baseY - 4 - fillH;
            c.fillRoundRect(bx + 4, fy, bw - 8, fillH, 8, liqCol);
            int slosh = (int)roundf(tiltX * 5.0f) + (sloshing ? (int)(sinf(tSec * 14.0f + phaseIdx) * 3.0f) : 0);
            if (slosh == 0) {
                c.fillRect(bx + 5, fy, bw - 10, 4, liqHi);
            } else {
                int yL = constrain(fy - slosh, by + 4, baseY - 6);
                int yR = constrain(fy + slosh, by + 4, baseY - 6);
                for (int k = 0; k < 4; k++) {
                    c.drawLine(bx + 5, yL + k, bx + bw - 6, yR + k, liqHi);
                }
            }
            float bubSpeed = sloshing ? 1.45f : (0.55f + fabsf(tiltX) * 0.45f);
            for (int i = 0; i < 2; i++) {
                float bp = fmodf(tSec * (bubSpeed + 0.15f * i) + phaseIdx * 0.37f + i * 0.5f, 1.0f);
                int bpx = cx - 8 + i * 16 + (int)(sinf(bp * 6.0f + i) * 3.0f) + (int)(tiltX * 4.0f);
                int bpy = (baseY - 8) - (int)(bp * max(4, fillH - 8));
                c.fillCircle(constrain(bpx, bx + 7, bx + bw - 8), bpy, 2, liqHi);
            }
        }

        c.drawRoundRect(bx, by, bw, bh, 12, rim);
        c.drawFastVLine(bx + 6, by + 12, bh - 26, rgb565(222, 240, 236));

        c.fillRect(cx - 10, by - 12, 20, 14, glass);
        c.drawRect(cx - 10, by - 12, 20, 14, rim);
        c.fillRoundRect(cx - 8, by - 20, 16, 10, 2, rgb565(172, 124, 78));

        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(0xFFFF);
        char pbuf[8];
        if (pct < 0) snprintf(pbuf, sizeof(pbuf), "--");
        else snprintf(pbuf, sizeof(pbuf), "%d%%", clamped);
        c.drawString(pbuf, cx, by + bh / 2, 2);

        c.s.setTextColor(rgb565(254, 244, 222));
        c.drawString(label, cx, baseY + 12, 2);
    }

    void drawPotionsScene(BandCanvas& c, const SproutConfig& cfg, const SproutRuntime& rt, const ThemePalette& pal, const FrameAnim& anim, unsigned long now) {
        drawGradientBg(c, rgb565(36, 30, 32), rgb565(24, 20, 22), SCREEN_H);

        c.s.setTextDatum(MC_DATUM);
        c.s.setTextColor(pal.clockSubtext);
        if (rt.visitState == VisitState::Hosting && rt.peerName[0] != '\0') {
            char hdr[36];
            formatHostingHeader(cfg.name, rt.peerName, hdr, sizeof(hdr));
            c.drawString(hdr, 120, 22, 2);
        } else {
            c.drawString("PC Potions", 120, 22, 2);
        }

        for (int i = 0; i < 6; i++) {
            int fx = 18 + i * 40 + (int)(sinf(anim.tSec * 1.1f + i) * 7.0f);
            int fy = 38 + (i % 2) * 18 + (int)(cosf(anim.tSec * 1.3f + i) * 4.0f);
            if (sinf(anim.tSec * 2.5f + i) > 0.1f) c.fillCircle(fx, fy, 1, rgb565(254, 224, 134));
        }

        // Draw warm wooden shelf first so CPU/RAM/GPU labels sit cleanly centered on it
        c.fillRoundRect(12, 146, 216, 20, 5, rgb565(116, 74, 46));
        c.fillRoundRect(12, 146, 216, 4, 2, rgb565(168, 118, 78));

        drawPotionJar(c, 48, 146, "CPU", rt.cpuPct, rgb565(214, 76, 86), rgb565(252, 152, 156), anim.tSec, 0, anim.imuTiltX, anim.isDizzy);
        drawPotionJar(c, 120, 146, "RAM", rt.ramPct, rgb565(74, 178, 118), rgb565(152, 232, 178), anim.tSec, 1, anim.imuTiltX, anim.isDizzy);
        drawPotionJar(c, 192, 146, "GPU", rt.gpuPct, rgb565(152, 108, 224), rgb565(208, 182, 250), anim.tSec, 2, anim.imuTiltX, anim.isDizzy);

        c.fillEllipse(120, 234, 150, 34, pal.hillBack);
        c.fillEllipse(120, 240, 155, 28, pal.hillFront);
        if (rt.visitState == VisitState::Away) {
            drawVisitSignpost(c, 120, 208, pal, rt, anim, true);
        } else if (rt.visitState == VisitState::Hosting) {
            drawCharacterAwake(c, cfg.character, 94, 208, pal, anim, rt, true);
            AccessoryPref vAcc = resolveActiveAccessory(rt.peerAcc, rt.year, rt.month, rt.day);
            drawCharacterVisitor(c, rt.peerCharacter, 146, 208, getThemePalette(rt.peerTheme), rt.peerTheme, vAcc, anim, true);
        } else {
            int miniX = constrain(120 + anim.tiltShiftX, 82, 158);
            drawCharacterAwake(c, cfg.character, miniX, 208, pal, anim, rt, true);
            if (anim.isDizzy) {
                drawDizzyStars(c, miniX, 176, anim.tSec);
            }
            if (anim.isCurious) {
                drawCuriousMark(c, miniX + 20, 178, anim.tSec);
            }
        }

        if (anim.isSnowglobe) {
            drawSnowglobeSwirl(c, cfg.theme, pal, anim, now);
        }

        drawHeartsBatch(c, pal, anim, now);
        if (anim.hasBubble) {
            drawSpeechBubble(c, rt, pal);
        }
        drawUnpairHoldBar(c, rt, pal);
        drawPairingOverlay(c, rt, pal, now);
        drawImuCalOverlay(c, rt, pal, now);
    }

    static void formatShortTime(char* buf, size_t len, int h, int m, bool use24h) {
        if (use24h) {
            snprintf(buf, len, "%02d:%02d", h, m);
        } else {
            bool pm = h >= 12;
            int h12 = h % 12;
            if (h12 == 0) h12 = 12;
            snprintf(buf, len, "%d:%02d%s", h12, m, pm ? "p" : "a");
        }
    }

    TFT_eSPI* _tft;
    TFT_eSprite _strip;
    HeartParticle _hearts[MAX_HEARTS];
    uint16_t _gradLut[SCREEN_H] = {};
    uint16_t _lastGradTop = 0;
    uint16_t _lastGradBot = 0;
    int _lastGradMaxY = -1;
};
