#pragma once
#include <Arduino.h>
#include "config.h"

enum class SoundId : uint8_t {
    None = 0,
    Boot = 1,
    Pat = 2,
    Tick = 3,
    Treat = 4,
    Bubble = 5,
    Visit = 6,
    TimerStart = 7,
    TimerDone = 8,
    Dizzy = 9,
    Sleep = 10,
    Wake = 11,
    Alert = 12,
    Knock = 13,
    Tumble = 14,
    ToyCatch = 15,
    Sing = 16,
    Hourly = 17,
    Giggle = 18
};

struct SynthStep {
    uint16_t startHz; // 0 = silent rest
    uint16_t endHz;   // smooth continuous frequency glide from startHz -> endHz
    uint16_t durMs;
    uint8_t volPct;   // 0..100 relative loudness inside current volume preset
};

// Kawaii Game-Style Piezo Glide Synth for ESP32 LEDC (Channel 4 / Timer 2).
// Plays warm mid-low frequencies (240-920 Hz), smooth continuous Animal-Crossing / Kirby
// pitch glides, and soft attack/release PWM duty envelopes so chirps sound cute & rounded,
// never like shrill PC hardware beeps!
class SproutBuzzer {
public:
    void begin(uint8_t pin = BUZZER_PIN) {
        _pin = pin;
        _attached = false;
        pinMode(_pin, OUTPUT);
        digitalWrite(_pin, LOW);
        _playing = false;
        _stepIdx = 0;
        _stepCount = 0;
        _lastModMs = 0;
        _lastFreq = 0;
    }

    void stop() {
        _playing = false;
        _stepIdx = 0;
        _stepCount = 0;
        driveOff();
    }

    bool isPlaying() const { return _playing; }

    void play(SoundId id, const SproutConfig& cfg, const SproutRuntime& rt, bool forceAudible = false) {
        if (id == SoundId::None) return;
        if (cfg.buzzerMode == BuzzerMode::Off || (cfg.buzzerMuted && !forceAudible)) {
            stop();
            return;
        }
        if (!forceAudible && cfg.buzzerQuiet) {
            bool urgent = (id == SoundId::Alert);
            if (!urgent && (rt.sleeping || rt.gameQuiet || rt.onAir)) {
                return;
            }
            if (urgent && rt.sleeping) {
                return;
            }
        }

        ensureAttached();

        // 10-bit LEDC duty ceiling (out of 512 symmetric max) controls real physical softness!
        if (cfg.buzzerStyle == BuzzerStyle::Gentle) {
            _maxDuty = 44;   // Whisper: soft & delicate desk chime
        } else if (cfg.buzzerStyle == BuzzerStyle::Cheerful) {
            _maxDuty = 240;  // Bright: bubbly & lively without harsh 50% square shriek
        } else {
            _maxDuty = 115;  // Cozy: warm, rounded, friendly everyday level
        }

        _stepCount = 0;
        switch (id) {
            case SoundId::Boot:
                // Warm welcoming 3-note cottage chime (C5 -> E5 -> swoop G5)
                pushGlide(440, 466, 65, 80);
                pushRest(26);
                pushGlide(554, 587, 68, 88);
                pushRest(26);
                pushGlide(659, 784, 125, 95);
                break;

            case SoundId::Pat:
                // Adorable species-specific kawaii voice!
                pushSpeciesVoice(cfg.character);
                break;

            case SoundId::Tick:
                // Soft tiny wooden-marimba upward bloop
                pushGlide(460, 610, 42, 72);
                break;

            case SoundId::Treat:
                // Joyful cozy-game "item sparkle!" arpeggio (warm mid range)
                pushGlide(440, 494, 58, 82);
                pushRest(22);
                pushGlide(554, 587, 58, 86);
                pushRest(22);
                pushGlide(659, 698, 62, 92);
                pushRest(26);
                pushGlide(740, 880, 145, 100);
                break;

            case SoundId::Bubble:
                // Cute Animal-Crossing speech "bwoop-pip!"
                pushGlide(360, 600, 66, 85);
                pushRest(24);
                pushGlide(540, 680, 56, 78);
                break;

            case SoundId::Visit:
                // Warm cozy cottage doorbell "Ding-Dong~"
                pushGlide(665, 659, 125, 92);
                pushRest(38);
                pushGlide(528, 523, 185, 84);
                break;

            case SoundId::TimerStart:
                // Friendly upbeat "let's focus!" chime
                pushGlide(440, 523, 62, 84);
                pushRest(24);
                pushGlide(523, 659, 98, 92);
                break;

            case SoundId::TimerDone:
                // Full warm cozy victory fanfare!
                pushGlide(392, 392, 68, 86);
                pushRest(26);
                pushGlide(494, 494, 68, 88);
                pushRest(26);
                pushGlide(587, 587, 72, 92);
                pushRest(28);
                pushGlide(740, 784, 130, 98);
                pushRest(48);
                pushGlide(659, 659, 64, 88);
                pushRest(24);
                pushGlide(740, 784, 210, 100);
                break;

            case SoundId::Dizzy:
                // Silly rubbery snowglobe swirl wobble!
                pushGlide(680, 420, 78, 84);
                pushGlide(420, 720, 78, 88);
                pushGlide(720, 390, 82, 84);
                pushGlide(390, 640, 95, 80);
                break;

            case SoundId::Sleep:
                // Soft melting bedtime yawn descending gently
                pushGlide(560, 440, 115, 78);
                pushRest(40);
                pushGlide(440, 340, 145, 68);
                pushRest(45);
                pushGlide(340, 262, 165, 55);
                break;

            case SoundId::Wake:
                // Cozy sunrise stretch climbing softly
                pushGlide(330, 440, 88, 76);
                pushRest(28);
                pushGlide(440, 587, 92, 86);
                pushRest(24);
                pushGlide(587, 784, 135, 94);
                break;

            case SoundId::Alert:
                // Clear but non-piercing attention double-swoop
                pushGlide(523, 740, 95, 95);
                pushRest(55);
                pushGlide(523, 740, 95, 95);
                pushRest(55);
                pushGlide(587, 831, 125, 100);
                break;

            case SoundId::Knock:
                // Curious "huh? ooh!" upward question-mark chirps
                pushGlide(392, 570, 58, 82);
                pushRest(44);
                pushGlide(440, 720, 88, 90);
                break;

            case SoundId::Tumble:
                // Playful cartoon roly-poly tumble down & bouncy hop back up!
                pushGlide(720, 340, 135, 88);
                pushRest(28);
                pushGlide(380, 640, 82, 92);
                break;

            case SoundId::ToyCatch:
                // Springy joyful "gotcha!"
                pushGlide(500, 740, 56, 86);
                pushRest(22);
                pushGlide(622, 860, 88, 94);
                break;

            case SoundId::Giggle:
                // Bubbly 4-note rising kawaii giggle!
                pushGlide(420, 540, 52, 82);
                pushRest(22);
                pushGlide(480, 610, 52, 86);
                pushRest(22);
                pushGlide(540, 690, 54, 90);
                pushRest(22);
                pushGlide(620, 820, 86, 94);
                break;

            case SoundId::Sing:
                // Cute cozy whistle melody (or Happy Birthday phrase on your birthday!)
                if (cfg.bdayMonth > 0 && cfg.bdayMonth == rt.month && cfg.bdayDay == rt.day) {
                    pushGlide(392, 392, 85, 86);
                    pushRest(26);
                    pushGlide(392, 392, 65, 84);
                    pushRest(28);
                    pushGlide(440, 440, 135, 90);
                    pushRest(32);
                    pushGlide(392, 392, 135, 90);
                    pushRest(32);
                    pushGlide(523, 523, 135, 94);
                    pushRest(32);
                    pushGlide(494, 494, 220, 96);
                } else {
                    // Cozy pentatonic cottage whistle song!
                    pushGlide(523, 530, 78, 86);  // C5
                    pushRest(22);
                    pushGlide(587, 594, 78, 88);  // D5
                    pushRest(22);
                    pushGlide(659, 698, 105, 92); // E5 -> F5
                    pushRest(30);
                    pushGlide(587, 523, 85, 86);  // D5 -> C5
                    pushRest(24);
                    pushGlide(659, 784, 155, 96); // E5 -> G5!
                }
                break;

            case SoundId::Hourly:
                // Gentle soft twin bell-bloop at top of hour
                pushGlide(659, 659, 55, 64);
                pushRest(70);
                pushGlide(659, 659, 55, 64);
                break;

            default:
                return;
        }

        if (_stepCount > 0) {
            _stepIdx = 0;
            _playing = true;
            _stepStartMs = millis();
            _lastModMs = 0;
            _lastFreq = 0;
            modulateCurrentStep(_stepStartMs);
        }
    }

    void update(const SproutConfig& cfg) {
        if (!_playing) return;
        if (cfg.buzzerMode == BuzzerMode::Off) {
            stop();
            return;
        }
        unsigned long now = millis();
        if (now - _stepStartMs >= _steps[_stepIdx].durMs) {
            _stepIdx++;
            if (_stepIdx >= _stepCount) {
                stop();
                return;
            }
            _stepStartMs = now;
            _lastModMs = 0;
            modulateCurrentStep(now);
            return;
        }
        // Smooth 5ms pitch glide & volume envelope update!
        if (now - _lastModMs >= 5UL) {
            modulateCurrentStep(now);
        }
    }

private:
    static constexpr uint8_t MAX_STEPS = 16;
    static constexpr uint8_t PWM_RES_BITS = 10;

    void pushSpeciesVoice(CharacterId ch) {
        switch (ch) {
            case CharacterId::Dog:
                // Warm bouncy puppy "arf-yip!" curved glides
                pushGlide(310, 470, 52, 90);
                pushGlide(470, 360, 42, 80);
                pushRest(42);
                pushGlide(380, 610, 58, 94);
                pushGlide(610, 480, 48, 82);
                break;
            case CharacterId::Kitty:
                // Sweet delicate purr-r-r + silky "mew~" glide!
                pushGlide(220, 250, 46, 55);
                pushRest(18);
                pushGlide(235, 265, 46, 58);
                pushRest(26);
                pushGlide(560, 770, 78, 88);
                pushGlide(770, 620, 88, 76);
                break;
            case CharacterId::Bunny:
                // Three bouncy upward spring "boing-boing-pip!" hops!
                pushGlide(415, 595, 50, 84);
                pushRest(26);
                pushGlide(466, 680, 50, 88);
                pushRest(26);
                pushGlide(554, 810, 76, 94);
                break;
            case CharacterId::Raccoon:
                // Cheeky woodland chitter-trill!
                pushGlide(440, 587, 42, 84);
                pushGlide(587, 415, 42, 80);
                pushGlide(415, 640, 48, 88);
                pushRest(28);
                pushGlide(510, 740, 78, 92);
                break;
            default:
                // Sprout Mushroom: squishy bubbly "boop-whee!"
                pushGlide(392, 523, 62, 84);
                pushRest(24);
                pushGlide(523, 760, 96, 92);
                break;
        }
    }

    void pushGlide(uint16_t startHz, uint16_t endHz, uint16_t durMs, uint8_t volPct = 90) {
        if (_stepCount >= MAX_STEPS) return;
        _steps[_stepCount++] = {startHz, endHz, durMs, volPct};
    }

    void pushRest(uint16_t durMs) {
        if (_stepCount >= MAX_STEPS) return;
        _steps[_stepCount++] = {0, 0, durMs, 0};
    }

    void ensureAttached() {
        if (_attached) return;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        // LEDC Channel 4 (Timer 2), 10-bit resolution: isolated from TFT_BL Channel 0 (Timer 0)
        ledcAttachChannel(_pin, 500, PWM_RES_BITS, BUZZER_PWM_CHANNEL);
        ledcWrite(_pin, 0);
#else
        ledcSetup(BUZZER_PWM_CHANNEL, 500, PWM_RES_BITS);
        ledcAttachPin(_pin, BUZZER_PWM_CHANNEL);
        ledcWrite(BUZZER_PWM_CHANNEL, 0);
#endif
        _attached = true;
    }

    void modulateCurrentStep(unsigned long now) {
        _lastModMs = now;
        const SynthStep& st = _steps[_stepIdx];
        if (st.startHz == 0 || st.volPct == 0) {
            driveOff();
            return;
        }
        float u = (st.durMs > 0) ? ((float)(now - _stepStartMs) / (float)st.durMs) : 1.0f;
        if (u < 0.0f) u = 0.0f;
        if (u > 1.0f) u = 1.0f;

        // Smooth frequency interpolation
        uint32_t freq = (uint32_t)constrain(
            (int)roundf((float)st.startHz + ((float)st.endHz - (float)st.startHz) * u),
            160, 1400
        );

        // Soft rounded attack (first 12%) & gentle bell release (last 35%) to prevent clicks!
        float env = 1.0f;
        if (u < 0.12f) {
            env = 0.35f + (u / 0.12f) * 0.65f;
        } else if (u > 0.65f) {
            env = 1.0f - ((u - 0.65f) / 0.35f) * 0.72f;
        }
        uint32_t duty = (uint32_t)roundf((float)_maxDuty * ((float)st.volPct / 100.0f) * env);
        if (duty < 6) duty = 6;
        if (duty > 360) duty = 360;

        if (freq != _lastFreq) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
            ledcChangeFrequency(_pin, freq, PWM_RES_BITS);
#else
            ledcSetup(BUZZER_PWM_CHANNEL, freq, PWM_RES_BITS);
#endif
            _lastFreq = freq;
        }
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        ledcWrite(_pin, duty);
#else
        ledcWrite(BUZZER_PWM_CHANNEL, duty);
#endif
    }

    void driveOff() {
        _lastFreq = 0;
        if (_attached) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
            ledcWrite(_pin, 0);
#else
            ledcWrite(BUZZER_PWM_CHANNEL, 0);
#endif
        } else {
            digitalWrite(_pin, LOW);
        }
    }

    uint8_t _pin = BUZZER_PIN;
    bool _attached = false;
    bool _playing = false;
    SynthStep _steps[MAX_STEPS] = {};
    uint8_t _stepIdx = 0;
    uint8_t _stepCount = 0;
    uint16_t _maxDuty = 115;
    unsigned long _stepStartMs = 0;
    unsigned long _lastModMs = 0;
    uint32_t _lastFreq = 0;
};
