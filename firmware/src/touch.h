#pragma once
#include <Arduino.h>
#include "config.h"

#if defined(ESP_IDF_VERSION_MAJOR) && (ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0))
#define SPROUT_USE_TOUCH_NG 1
#include "driver/touch_sens.h"
#endif

enum class TouchEvent : uint8_t {
    None = 0,
    SingleTap = 1,
    DoubleTap = 2,
    LongPress = 3,
    ExtraLongPress = 4
};

class TouchButton {
public:
    void begin(uint8_t pin = TOUCH_PIN) {
        _pin = pin;
        _ready = false;

#ifdef SPROUT_USE_TOUCH_NG
        // Directly initialize ESP-IDF 5.5+/6.0 touch_sens driver on channel 9 (GPIO 32 = T9),
        // bypassing the upstream arduino-esp32 4.0.0 digitalPinToTouchChannel() stub bug.
        int chanId = pinToEsp32TouchChan(_pin);
        if (chanId >= 0) {
            touch_sensor_sample_config_t sample_cfg[1] = {
                TOUCH_SENSOR_V1_DEFAULT_SAMPLE_CONFIG(5.0f, TOUCH_VOLT_LIM_L_0V5, TOUCH_VOLT_LIM_H_1V7)
            };
            touch_sensor_config_t sens_cfg = {};
            sens_cfg.power_on_wait_us = 256;
            sens_cfg.meas_interval_us = 32.0f;
            sens_cfg.intr_trig_mode = TOUCH_INTR_TRIG_ON_BELOW_THRESH;
            sens_cfg.intr_trig_group = TOUCH_INTR_TRIG_GROUP_BOTH;
            sens_cfg.sample_cfg_num = 1;
            sens_cfg.sample_cfg = sample_cfg;

            if (touch_sensor_new_controller(&sens_cfg, &_sensHandle) == ESP_OK) {
                touch_sensor_filter_config_t filter_cfg = TOUCH_SENSOR_DEFAULT_FILTER_CONFIG();
                touch_sensor_config_filter(_sensHandle, &filter_cfg);

                touch_channel_config_t chan_cfg = {};
                chan_cfg.abs_active_thresh[0] = 100;
                chan_cfg.charge_speed = TOUCH_CHARGE_SPEED_7;
                chan_cfg.init_charge_volt = TOUCH_INIT_CHARGE_VOLT_DEFAULT;
                chan_cfg.group = TOUCH_CHAN_TRIG_GROUP_BOTH;

                if (touch_sensor_new_channel(_sensHandle, chanId, &chan_cfg, &_chanHandle) == ESP_OK) {
                    if (touch_sensor_enable(_sensHandle) == ESP_OK &&
                        touch_sensor_start_continuous_scanning(_sensHandle) == ESP_OK) {
                        _ready = true;
                        delay(80);
                    }
                }
            }
        }
#else
        _ready = true;
#endif

        // Calibrate baseline over 20 samples
        uint32_t sum = 0;
        int valid = 0;
        for (int i = 0; i < 20; i++) {
            uint32_t v = readCapRaw();
            if (v > 0) {
                sum += v;
                valid++;
            }
            delay(10);
        }
        if (valid > 0) {
            _baseline = (float)sum / (float)valid;
            _filtered = _baseline;
            _lastRaw = (uint16_t)_baseline;
        } else {
            _baseline = 0.0f;
            _filtered = 0.0f;
            _lastRaw = 0;
            _ready = false;
        }
        _lastSampleMs = millis();
    }

    TouchEvent update() {
        unsigned long now = millis();
        if (now - _lastSampleMs < 10) return TouchEvent::None;
        _lastSampleMs = now;

        if (!_ready || _baseline < 10.0f) return TouchEvent::None;

        uint32_t raw = readCapRaw();
        if (raw == 0) return TouchEvent::None;
        _lastRaw = (uint16_t)min<uint32_t>(raw, 65535);

        // Snappy light IIR filter so rapid double-taps separate cleanly
        _filtered = _filtered * 0.35f + raw * 0.65f;

        // On classic ESP32 capacitive touch, touching the pad DROPS the reading.
        float pressThresh = _baseline * 0.86f;
        float releaseThresh = _baseline * 0.91f;

        bool prevPressed = _pressed;
        if (!_pressed && _filtered < pressThresh) {
            _pressed = true;
            _pressStartMs = now;
            _holdFired = false;
            _extraHoldFired = false;

            // Second press within 480ms of first tap's release = instant DoubleTap!
            if (_pendingTap && (now - _lastTapMs <= 480)) {
                _pendingTap = false;
                _suppressUntilRelease = true;
                return TouchEvent::DoubleTap;
            }
        } else if (_pressed && _filtered > releaseThresh) {
            _pressed = false;
            if (_suppressUntilRelease) {
                _suppressUntilRelease = false;
                return TouchEvent::None;
            }
        }

        // Adapt baseline while unpressed (snap up quickly if finger rested on pad during boot)
        if (!_pressed && raw > releaseThresh) {
            if (raw > _baseline * 1.06f) {
                _baseline = _baseline * 0.85f + raw * 0.15f;
            } else {
                _baseline = _baseline * 0.995f + raw * 0.005f;
            }
        }

        if (_suppressUntilRelease) {
            return TouchEvent::None;
        }

        // Extra-long press (8000 ms) triggers physical unpair recovery
        if (_pressed && !_extraHoldFired && (now - _pressStartMs >= 8000UL)) {
            _extraHoldFired = true;
            _holdFired = true;
            _pendingTap = false;
            return TouchEvent::ExtraLongPress;
        }

        // Long press detection (700 ms)
        if (_pressed && !_holdFired && (now - _pressStartMs >= 700)) {
            _holdFired = true;
            _pendingTap = false;
            return TouchEvent::LongPress;
        }

        // First tap release -> open double-tap window
        if (prevPressed && !_pressed) {
            unsigned long dur = now - _pressStartMs;
            if (!_holdFired && dur >= 20 && dur < 700) {
                _pendingTap = true;
                _lastTapMs = now;
            }
        }

        // Fire single tap once double-tap window expires with no second press
        if (_pendingTap && !_pressed && (now - _lastTapMs > 480)) {
            _pendingTap = false;
            return TouchEvent::SingleTap;
        }

        return TouchEvent::None;
    }

    uint8_t holdResetProgress() const {
        if (!_pressed || _extraHoldFired) return 0;
        unsigned long held = millis() - _pressStartMs;
        if (held < 3000UL) return 0;
        if (held >= 8000UL) return 100;
        return (uint8_t)(((held - 3000UL) * 100UL) / 5000UL);
    }

    uint16_t rawValue() const { return _lastRaw; }
    float baseline() const { return _baseline; }
    bool isPressed() const { return _pressed; }
    bool isDigitalMode() const { return false; }
    int idleLevel() const { return _ready ? 1 : 0; }

private:
    static int pinToEsp32TouchChan(uint8_t pin) {
        switch (pin) {
            case 4:  return 0;
            case 0:  return 1;
            case 2:  return 2;
            case 15: return 3;
            case 13: return 4;
            case 12: return 5;
            case 14: return 6;
            case 27: return 7;
            case 33: return 8;
            case 32: return 9;  // NM-TV-1.54 TC pad -> R12 -> GPIO 32 (T9)
            default: return -1;
        }
    }

    uint32_t readCapRaw() {
#ifdef SPROUT_USE_TOUCH_NG
        if (!_chanHandle) return 0;
        uint32_t v = 0;
        // Prefer RAW for crisp, zero-lag double-tap separation
        if (touch_channel_read_data(_chanHandle, TOUCH_CHAN_DATA_TYPE_RAW, &v) == ESP_OK && v > 0) {
            return v;
        }
        if (touch_channel_read_data(_chanHandle, TOUCH_CHAN_DATA_TYPE_SMOOTH, &v) == ESP_OK) {
            return v;
        }
        return 0;
#else
        return touchRead(_pin);
#endif
    }

    uint8_t _pin = TOUCH_PIN;
    bool _ready = false;
#ifdef SPROUT_USE_TOUCH_NG
    touch_sensor_handle_t _sensHandle = nullptr;
    touch_channel_handle_t _chanHandle = nullptr;
#endif
    float _baseline = 0.0f;
    float _filtered = 0.0f;
    uint16_t _lastRaw = 0;
    bool _pressed = false;
    bool _holdFired = false;
    bool _extraHoldFired = false;
    bool _pendingTap = false;
    bool _suppressUntilRelease = false;
    unsigned long _pressStartMs = 0;
    unsigned long _lastTapMs = 0;
    unsigned long _lastSampleMs = 0;
};
