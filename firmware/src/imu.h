#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "config.h"

enum class ImuEvent : uint8_t {
    None = 0,
    Shake = 1,
    FlipDown = 2,
    FlipUp = 3,
    AutoRotate = 4,
    Knock = 5,
    TumbleLeft = 6,
    TumbleRight = 7,
    CalStepDone = 8,
    CalAllDone = 9
};

// Zero-dependency, non-blocking I2C driver for genuine & clone MPU-6050 / MPU-6500 (GY-521) breakouts.
// Supports guided 3-step 3D orientation calibration (Flat -> Tilt Left -> Tilt Forward),
// smooth gravity tilt, playful shake, isolated desk knock/tap, steep-tilt tumble, flip-to-nap, & auto-rotate.
class SproutImu {
public:
    bool begin(SproutConfig& cfg, SproutRuntime& rt, int sdaPin = IMU_SDA_PIN, int sclPin = IMU_SCL_PIN) {
        _sda = sdaPin;
        _scl = sclPin;
        _present = false;
        _addr = 0;
        _whoAmI = 0;
        _failStreak = 0;

        Wire.begin(_sda, _scl, 400000UL);
        Wire.setTimeOut(12);

        const uint8_t candidates[2] = {0x68, 0x69};
        for (int i = 0; i < 2; i++) {
            uint8_t a = candidates[i];
            uint8_t who = 0;
            if (readReg(a, 0x75, who) && who != 0x00 && who != 0xFF) {
                _addr = a;
                _whoAmI = who;
                _present = true;
                break;
            }
        }

        rt.imuPresent = _present;
        rt.imuAddr = _addr;
        rt.imuWhoAmI = _whoAmI;
        if (!_present) {
            return false;
        }

        // Wake MPU-6050 from sleep (PWR_MGMT_1 = 0x00), 42 Hz DLPF, +-4g accel, +-500 dps gyro
        writeReg(_addr, 0x6B, 0x00);
        delay(15);
        writeReg(_addr, 0x1A, 0x03);
        writeReg(_addr, 0x1B, 0x08);
        writeReg(_addr, 0x1C, 0x08);

        if (cfg.imuCalibrated && cfg.imuHasFullBasis) {
            setFullBasis(cfg.imuRefX, cfg.imuRefY, cfg.imuRefZ,
                         cfg.imuRightX, cfg.imuRightY, cfg.imuRightZ,
                         cfg.imuFwdX, cfg.imuFwdY, cfg.imuFwdZ);
            _autoSeeded = true;
        } else if (cfg.imuCalibrated) {
            setReferenceVector(cfg.imuRefX, cfg.imuRefY, cfg.imuRefZ);
            _autoSeeded = true;
        } else {
            setReferenceVector(0.0f, -1.0f, 0.0f);
            _autoSeeded = false;
        }

        _lastPollMs = millis();
        return true;
    }

    bool isPresent() const { return _present; }

    // Start the guided 3-step calibration wizard (Step 1: Flat -> Step 2: Tilt Left -> Step 3: Tilt Forward)
    bool startGuidedCalibration(SproutConfig& cfg, SproutRuntime& rt) {
        if (!_present) {
            if (!begin(cfg, rt, _sda, _scl)) return false;
        }
        _calStep = 1;
        _calHoldMs = 0;
        _calSumX = _calSumY = _calSumZ = 0.0f;
        _calSamples = 0;
        _calStartedMs = millis();
        _calLastStepMs = _calStartedMs;
        rt.imuCalStep = 1;
        rt.imuCalPct = 0;
        rt.imuCalSteady = false;
        rt.imuCalStartMs = _calStartedMs;
        return true;
    }

    void cancelGuidedCalibration(SproutRuntime& rt) {
        _calStep = 0;
        _calHoldMs = 0;
        _calSamples = 0;
        rt.imuCalStep = 0;
        rt.imuCalPct = 0;
        rt.imuCalSteady = false;
    }

    // Legacy 1-click upright quick calibration fallback
    bool calibrateUpright(SproutConfig& cfg, SproutRuntime& rt) {
        if (!_present) {
            if (!begin(cfg, rt, _sda, _scl)) return false;
        }
        float sx = 0.0f, sy = 0.0f, sz = 0.0f;
        int good = 0;
        for (int i = 0; i < 10; i++) {
            float ax, ay, az, gx, gy, gz, tc;
            if (readSample(ax, ay, az, gx, gy, gz, tc)) {
                sx += ax; sy += ay; sz += az;
                good++;
            }
            delay(6);
        }
        if (good < 4) return false;
        sx /= (float)good; sy /= (float)good; sz /= (float)good;
        float norm = sqrtf(sx * sx + sy * sy + sz * sz);
        if (norm < 0.25f) return false;

        cfg.imuRefX = sx / norm;
        cfg.imuRefY = sy / norm;
        cfg.imuRefZ = sz / norm;
        cfg.imuCalibrated = true;
        cfg.imuHasFullBasis = false;
        setReferenceVector(cfg.imuRefX, cfg.imuRefY, cfg.imuRefZ);
        cfg.imuRightX = _rightX; cfg.imuRightY = _rightY; cfg.imuRightZ = _rightZ;
        cfg.imuFwdX = _fwdX;     cfg.imuFwdY = _fwdY;     cfg.imuFwdZ = _fwdZ;
        _filtAx = cfg.imuRefX; _filtAy = cfg.imuRefY; _filtAz = cfg.imuRefZ;
        _autoSeeded = true;
        rt.imuTiltX = 0.0f;
        rt.imuTiltY = 0.0f;
        rt.imuUprightDot = 1.0f;
        return true;
    }

    ImuEvent update(SproutConfig& cfg, SproutRuntime& rt, uint8_t& outTargetRot) {
        if (!_present) return ImuEvent::None;
        unsigned long now = millis();
        if (now - _lastPollMs < 25UL) return ImuEvent::None; // 40 Hz non-blocking poll
        unsigned long dtMs = now - _lastPollMs;
        if (dtMs > 120UL) dtMs = 25UL;
        _lastPollMs = now;

        float ax, ay, az, gx, gy, gz, tc;
        if (!readSample(ax, ay, az, gx, gy, gz, tc)) {
            if (++_failStreak >= 20) {
                _present = false;
                rt.imuPresent = false;
                rt.imuTiltX = 0.0f;
                rt.imuTiltY = 0.0f;
                cancelGuidedCalibration(rt);
            }
            return ImuEvent::None;
        }
        _failStreak = 0;
        rt.imuTempC = tc;

        float aMag = sqrtf(ax * ax + ay * ay + az * az);
        float gMag = sqrtf(gx * gx + gy * gy + gz * gz);

        // Smooth gravity estimate
        if (!_filterInit) {
            _filtAx = ax; _filtAy = ay; _filtAz = az;
            _filterInit = true;
        } else {
            _filtAx = _filtAx * 0.76f + ax * 0.24f;
            _filtAy = _filtAy * 0.76f + ay * 0.24f;
            _filtAz = _filtAz * 0.76f + az * 0.24f;
        }

        // Guided 3-step calibration state machine takes priority while active (steps 1..3)
        if (_calStep >= 1 && _calStep <= 3) {
            // Auto-timeout abandoned calibration after 60s
            if (now - _calStartedMs > 60000UL) {
                cancelGuidedCalibration(rt);
                return ImuEvent::None;
            }
            return stepGuidedCalibration(cfg, rt, ax, ay, az, aMag, gMag, now, dtMs);
        }

        // Auto-expire step 4 ("Done! Live preview") overlay after 18s if user didn't close modal
        if (_calStep == 4 && (now - _calLastStepMs > 18000UL)) {
            cancelGuidedCalibration(rt);
        }

        // Auto-seed initial rest pose once on uncalibrated cubes when sitting calmly on desk
        if (!_autoSeeded && fabsf(aMag - 1.0f) < 0.12f && gMag < 18.0f) {
            if (++_calmSeedCount >= 12) {
                float fn = sqrtf(_filtAx * _filtAx + _filtAy * _filtAy + _filtAz * _filtAz);
                if (fn > 0.4f) {
                    setReferenceVector(_filtAx / fn, _filtAy / fn, _filtAz / fn);
                    _autoSeeded = true;
                }
            }
        } else if (!_autoSeeded) {
            _calmSeedCount = 0;
        }

        if (!cfg.imuEnabled && _calStep != 4) {
            rt.imuTiltX = 0.0f;
            rt.imuTiltY = 0.0f;
            rt.imuUprightDot = 1.0f;
            return ImuEvent::None;
        }

        float fn = sqrtf(_filtAx * _filtAx + _filtAy * _filtAy + _filtAz * _filtAz);
        float ux = (fn > 0.15f) ? (_filtAx / fn) : _refX;
        float uy = (fn > 0.15f) ? (_filtAy / fn) : _refY;
        float uz = (fn > 0.15f) ? (_filtAz / fn) : _refZ;

        float dotUp = constrain(ux * _refX + uy * _refY + uz * _refZ, -1.0f, 1.0f);
        float tx = ux * _rightX + uy * _rightY + uz * _rightZ;
        float ty = ux * _fwdX + uy * _fwdY + uz * _fwdZ;
        if (cfg.imuInvertTilt) tx = -tx;

        // Deadzone tiny <0.04g resting jitter so Sprout stands rock-steady on a flat desk
        if (fabsf(tx) < 0.045f) tx = 0.0f;
        if (fabsf(ty) < 0.045f) ty = 0.0f;

        rt.imuTiltX = constrain(tx, -1.0f, 1.0f);
        rt.imuTiltY = constrain(ty, -1.0f, 1.0f);
        rt.imuUprightDot = dotUp;

        // While in Step 4 live test preview, skip gesture triggers so user can freely tilt & test
        if (_calStep == 4) {
            return ImuEvent::None;
        }

        float dynG = fabsf(aMag - 1.0f);

        // 1. Playful Shake detection (requires >=3 energetic peaks within a short window)
        if (cfg.imuShakeReact && (dynG > 0.78f || gMag > 250.0f)) {
            _knockPending = false;
            if (now - _lastShakePeakMs > 70UL) {
                if (now - _firstShakePeakMs > 900UL) {
                    _shakePeaks = 1;
                    _firstShakePeakMs = now;
                } else {
                    _shakePeaks++;
                }
                _lastShakePeakMs = now;
                if (_shakePeaks >= 3 && (now - _lastShakeFireMs > 4500UL)) {
                    _shakePeaks = 0;
                    _lastShakeFireMs = now;
                    _lastMotionEventMs = now;
                    rt.imuShakes++;
                    return ImuEvent::Shake;
                }
            }
        } else if (now - _lastShakePeakMs > 900UL) {
            _shakePeaks = 0;
        }

        // 2. Desk Knock / Side Tap detection (isolated gentle shock that quickly settles back calm)
        if (cfg.imuKnockReact && !rt.imuFlipSleeping && dotUp > 0.75f &&
            (now - _lastMotionEventMs > 2800UL) && _shakePeaks == 0) {
            if (!_knockPending && dynG >= 0.30f && dynG <= 1.35f && gMag < 95.0f) {
                _knockPending = true;
                _knockStartMs = now;
                _knockCalmTicks = 0;
            } else if (_knockPending) {
                if (dynG > 0.78f || gMag > 160.0f) {
                    // Escalated into a pickup or shake, cancel knock
                    _knockPending = false;
                } else if (dynG < 0.12f && gMag < 25.0f) {
                    if (++_knockCalmTicks >= 3 && (now - _knockStartMs >= 100UL)) {
                        _knockPending = false;
                        _lastMotionEventMs = now;
                        rt.imuKnocks++;
                        return ImuEvent::Knock;
                    }
                } else if (now - _knockStartMs > 320UL) {
                    _knockPending = false;
                }
            }
        } else {
            _knockPending = false;
        }

        // 3. Steep-Tilt Tumble detection (hard sideways tilt >= ~46 deg while upright)
        if (!rt.sleeping && !cfg.imuAutoRotate && fabsf(rt.imuTiltX) >= 0.72f && dotUp > 0.15f) {
            if (_tumbleHoldStartMs == 0) {
                _tumbleHoldStartMs = now;
            } else if ((now - _tumbleHoldStartMs >= 320UL) && (now - _lastTumbleMs >= 3600UL)) {
                _tumbleHoldStartMs = 0;
                _lastTumbleMs = now;
                _lastMotionEventMs = now;
                return (rt.imuTiltX < 0.0f) ? ImuEvent::TumbleLeft : ImuEvent::TumbleRight;
            }
        } else {
            _tumbleHoldStartMs = 0;
        }

        // 4. Steady Flip-Down / Flip-Up detection (face-down or upside-down to tuck in!)
        if (cfg.imuFlipSleep && dynG < 0.25f && gMag < 45.0f) {
            if (!rt.imuFlipSleeping && dotUp < -0.52f) {
                if (_flipHoldStartMs == 0) _flipHoldStartMs = now;
                else if (now - _flipHoldStartMs >= 850UL) {
                    _flipHoldStartMs = 0;
                    _lastMotionEventMs = now;
                    return ImuEvent::FlipDown;
                }
            } else if (rt.imuFlipSleeping && dotUp > 0.62f) {
                if (_flipHoldStartMs == 0) _flipHoldStartMs = now;
                else if (now - _flipHoldStartMs >= 650UL) {
                    _flipHoldStartMs = 0;
                    _lastMotionEventMs = now;
                    return ImuEvent::FlipUp;
                }
            } else {
                _flipHoldStartMs = 0;
            }
        } else {
            _flipHoldStartMs = 0;
        }

        // 5. Optional Auto-Rotate display when rotated 90/180 deg in the screen plane and held steady
        if (cfg.imuAutoRotate && dynG < 0.20f && gMag < 35.0f) {
            int candRot = -1;
            if (dotUp > 0.72f) candRot = 0;
            else if (dotUp < -0.72f && !cfg.imuFlipSleep) candRot = 2;
            else if (fabsf(rt.imuTiltX) > 0.72f) candRot = (rt.imuTiltX > 0.0f) ? 1 : 3;

            if (candRot >= 0 && (uint8_t)candRot != cfg.rotation) {
                if (_rotCand != candRot) {
                    _rotCand = candRot;
                    _rotHoldStartMs = now;
                } else if (now - _rotHoldStartMs >= 1150UL) {
                    outTargetRot = (uint8_t)candRot;
                    _rotCand = -1;
                    return ImuEvent::AutoRotate;
                }
            } else {
                _rotCand = -1;
            }
        } else {
            _rotCand = -1;
        }

        return ImuEvent::None;
    }

private:
    ImuEvent stepGuidedCalibration(SproutConfig& cfg, SproutRuntime& rt,
                                   float ax, float ay, float az, float aMag, float gMag,
                                   unsigned long now, unsigned long dtMs) {
        // Brief 600ms grace pause between steps so user has time to tilt into next pose
        if (now - _calLastStepMs < 600UL) {
            rt.imuCalStep = _calStep;
            rt.imuCalPct = 0;
            rt.imuCalSteady = false;
            return ImuEvent::None;
        }

        bool isSteady = (fabsf(aMag - 1.0f) < 0.16f) && (gMag < 32.0f);
        bool poseMet = false;

        float fn = sqrtf(_filtAx * _filtAx + _filtAy * _filtAy + _filtAz * _filtAz);
        float gx = (fn > 0.15f) ? (_filtAx / fn) : 0.0f;
        float gy = (fn > 0.15f) ? (_filtAy / fn) : 0.0f;
        float gz = (fn > 0.15f) ? (_filtAz / fn) : 0.0f;

        if (_calStep == 1) {
            // Step 1: Sit flat on desk (any steady 1g orientation)
            poseMet = isSteady;
        } else if (_calStep == 2) {
            // Step 2: Tilt Left (~25 deg+ away from Step 1 flat vector)
            float dUp = gx * _tmpUpX + gy * _tmpUpY + gz * _tmpUpZ;
            float px = gx - dUp * _tmpUpX;
            float py = gy - dUp * _tmpUpY;
            float pz = gz - dUp * _tmpUpZ;
            float pLen = sqrtf(px * px + py * py + pz * pz);
            poseMet = isSteady && (pLen >= 0.36f);
        } else if (_calStep == 3) {
            // Step 3: Tilt Forward toward you (~22 deg+ orthogonal to Up and Right)
            float dUp = gx * _tmpUpX + gy * _tmpUpY + gz * _tmpUpZ;
            float dRt = gx * _tmpRtX + gy * _tmpRtY + gz * _tmpRtZ;
            float px = gx - dUp * _tmpUpX - dRt * _tmpRtX;
            float py = gy - dUp * _tmpUpY - dRt * _tmpRtY;
            float pz = gz - dUp * _tmpUpZ - dRt * _tmpRtZ;
            float pLen = sqrtf(px * px + py * py + pz * pz);
            poseMet = isSteady && (pLen >= 0.34f);
        }

        rt.imuCalSteady = poseMet;
        if (poseMet) {
            _calHoldMs += dtMs;
            _calSumX += ax;
            _calSumY += ay;
            _calSumZ += az;
            _calSamples++;
        } else {
            // Decay gently instead of hard-resetting on a single micro-jitter frame
            _calHoldMs = (_calHoldMs > dtMs * 2) ? (_calHoldMs - dtMs * 2) : 0;
            if (_calHoldMs == 0) {
                _calSumX = _calSumY = _calSumZ = 0.0f;
                _calSamples = 0;
            }
        }

        const unsigned long kHoldTargetMs = 850UL;
        rt.imuCalStep = _calStep;
        rt.imuCalPct = (uint8_t)constrain((int)((_calHoldMs * 100UL) / kHoldTargetMs), 0, 100);

        if (_calHoldMs >= kHoldTargetMs && _calSamples >= 8) {
            float mx = _calSumX / (float)_calSamples;
            float my = _calSumY / (float)_calSamples;
            float mz = _calSumZ / (float)_calSamples;
            float mn = sqrtf(mx * mx + my * my + mz * mz);
            if (mn < 0.2f) {
                _calHoldMs = 0;
                _calSamples = 0;
                return ImuEvent::None;
            }
            mx /= mn; my /= mn; mz /= mn;

            _calHoldMs = 0;
            _calSumX = _calSumY = _calSumZ = 0.0f;
            _calSamples = 0;
            _calLastStepMs = now;

            if (_calStep == 1) {
                _tmpUpX = mx; _tmpUpY = my; _tmpUpZ = mz;
                _calStep = 2;
                rt.imuCalStep = 2;
                rt.imuCalPct = 0;
                rt.imuCalSteady = false;
                return ImuEvent::CalStepDone;
            } else if (_calStep == 2) {
                // Tilting cube LEFT puts gravity's horizontal component along LEFT (-Right).
                // So Right = -normalize(g - (g.Up)*Up).
                float dUp = mx * _tmpUpX + my * _tmpUpY + mz * _tmpUpZ;
                float lx = mx - dUp * _tmpUpX;
                float ly = my - dUp * _tmpUpY;
                float lz = mz - dUp * _tmpUpZ;
                float ln = sqrtf(lx * lx + ly * ly + lz * lz);
                if (ln < 0.2f) return ImuEvent::None;
                _tmpRtX = -lx / ln;
                _tmpRtY = -ly / ln;
                _tmpRtZ = -lz / ln;
                _calStep = 3;
                rt.imuCalStep = 3;
                rt.imuCalPct = 0;
                rt.imuCalSteady = false;
                return ImuEvent::CalStepDone;
            } else {
                // Tilting cube FORWARD toward user puts gravity's component along +Forward.
                // Project orthogonal to Up and Right for exact orthonormal 3D basis!
                float dUp = mx * _tmpUpX + my * _tmpUpY + mz * _tmpUpZ;
                float dRt = mx * _tmpRtX + my * _tmpRtY + mz * _tmpRtZ;
                float fx = mx - dUp * _tmpUpX - dRt * _tmpRtX;
                float fy = my - dUp * _tmpUpY - dRt * _tmpRtY;
                float fz = mz - dUp * _tmpUpZ - dRt * _tmpRtZ;
                float fn2 = sqrtf(fx * fx + fy * fy + fz * fz);
                if (fn2 < 0.2f) return ImuEvent::None;
                fx /= fn2; fy /= fn2; fz /= fn2;

                cfg.imuRefX = _tmpUpX;   cfg.imuRefY = _tmpUpY;   cfg.imuRefZ = _tmpUpZ;
                cfg.imuRightX = _tmpRtX; cfg.imuRightY = _tmpRtY; cfg.imuRightZ = _tmpRtZ;
                cfg.imuFwdX = fx;        cfg.imuFwdY = fy;        cfg.imuFwdZ = fz;
                cfg.imuCalibrated = true;
                cfg.imuHasFullBasis = true;
                cfg.imuInvertTilt = false; // Exact 3D basis makes manual invert unnecessary!
                setFullBasis(cfg.imuRefX, cfg.imuRefY, cfg.imuRefZ,
                             cfg.imuRightX, cfg.imuRightY, cfg.imuRightZ,
                             cfg.imuFwdX, cfg.imuFwdY, cfg.imuFwdZ);
                _autoSeeded = true;
                _calStep = 4; // Live test preview mode!
                rt.imuCalStep = 4;
                rt.imuCalPct = 100;
                rt.imuCalSteady = true;
                return ImuEvent::CalAllDone;
            }
        }

        return ImuEvent::None;
    }

    void setFullBasis(float rx, float ry, float rz,
                      float rightX, float rightY, float rightZ,
                      float fwdX, float fwdY, float fwdZ) {
        float n = sqrtf(rx * rx + ry * ry + rz * rz);
        if (n < 0.1f) { setReferenceVector(0.0f, -1.0f, 0.0f); return; }
        _refX = rx / n; _refY = ry / n; _refZ = rz / n;

        float rn = sqrtf(rightX * rightX + rightY * rightY + rightZ * rightZ);
        if (rn < 0.1f) { setReferenceVector(_refX, _refY, _refZ); return; }
        _rightX = rightX / rn; _rightY = rightY / rn; _rightZ = rightZ / rn;

        float fn = sqrtf(fwdX * fwdX + fwdY * fwdY + fwdZ * fwdZ);
        if (fn < 0.1f) {
            _fwdX = _refY * _rightZ - _refZ * _rightY;
            _fwdY = _refZ * _rightX - _refX * _rightZ;
            _fwdZ = _refX * _rightY - _refY * _rightX;
        } else {
            _fwdX = fwdX / fn; _fwdY = fwdY / fn; _fwdZ = fwdZ / fn;
        }
    }

    void setReferenceVector(float rx, float ry, float rz) {
        float n = sqrtf(rx * rx + ry * ry + rz * rz);
        if (n < 0.1f) { rx = 0.0f; ry = -1.0f; rz = 0.0f; n = 1.0f; }
        _refX = rx / n; _refY = ry / n; _refZ = rz / n;

        float ax = (fabsf(_refX) < 0.8f) ? 1.0f : 0.0f;
        float ay = (fabsf(_refX) < 0.8f) ? 0.0f : 1.0f;
        float az = 0.0f;
        float d = ax * _refX + ay * _refY + az * _refZ;
        float tx = ax - d * _refX;
        float ty = ay - d * _refY;
        float tz = az - d * _refZ;
        float tn = sqrtf(tx * tx + ty * ty + tz * tz);
        if (tn < 0.05f) { tx = 1.0f; ty = 0.0f; tz = 0.0f; tn = 1.0f; }
        _rightX = tx / tn; _rightY = ty / tn; _rightZ = tz / tn;

        _fwdX = _refY * _rightZ - _refZ * _rightY;
        _fwdY = _refZ * _rightX - _refX * _rightZ;
        _fwdZ = _refX * _rightY - _refY * _rightX;
    }

    bool writeReg(uint8_t addr, uint8_t reg, uint8_t val) {
        Wire.beginTransmission(addr);
        Wire.write(reg);
        Wire.write(val);
        return (Wire.endTransmission(true) == 0);
    }

    bool readReg(uint8_t addr, uint8_t reg, uint8_t& outVal) {
        Wire.beginTransmission(addr);
        Wire.write(reg);
        if (Wire.endTransmission(false) != 0) return false;
        if (Wire.requestFrom((int)addr, 1, (int)true) != 1) return false;
        outVal = (uint8_t)Wire.read();
        return true;
    }

    bool readSample(float& ax, float& ay, float& az, float& gx, float& gy, float& gz, float& tempC) {
        Wire.beginTransmission(_addr);
        Wire.write(0x3B);
        if (Wire.endTransmission(false) != 0) return false;
        if (Wire.requestFrom((int)_addr, 14, (int)true) != 14) return false;

        uint8_t buf[14];
        for (int i = 0; i < 14; i++) buf[i] = (uint8_t)Wire.read();

        int16_t rawAx = (int16_t)((buf[0] << 8) | buf[1]);
        int16_t rawAy = (int16_t)((buf[2] << 8) | buf[3]);
        int16_t rawAz = (int16_t)((buf[4] << 8) | buf[5]);
        int16_t rawT  = (int16_t)((buf[6] << 8) | buf[7]);
        int16_t rawGx = (int16_t)((buf[8] << 8) | buf[9]);
        int16_t rawGy = (int16_t)((buf[10] << 8) | buf[11]);
        int16_t rawGz = (int16_t)((buf[12] << 8) | buf[13]);

        ax = (float)rawAx / 8192.0f;
        ay = (float)rawAy / 8192.0f;
        az = (float)rawAz / 8192.0f;
        tempC = ((float)rawT / 340.0f) + 36.53f;
        gx = (float)rawGx / 65.5f;
        gy = (float)rawGy / 65.5f;
        gz = (float)rawGz / 65.5f;
        return true;
    }

    int _sda = IMU_SDA_PIN;
    int _scl = IMU_SCL_PIN;
    bool _present = false;
    uint8_t _addr = 0;
    uint8_t _whoAmI = 0;
    uint8_t _failStreak = 0;
    bool _filterInit = false;
    bool _autoSeeded = false;
    uint8_t _calmSeedCount = 0;
    float _filtAx = 0.0f, _filtAy = -1.0f, _filtAz = 0.0f;
    float _refX = 0.0f, _refY = -1.0f, _refZ = 0.0f;
    float _rightX = 1.0f, _rightY = 0.0f, _rightZ = 0.0f;
    float _fwdX = 0.0f, _fwdY = 0.0f, _fwdZ = 1.0f;
    unsigned long _lastPollMs = 0;

    // Guided calibration temporary accumulators
    uint8_t _calStep = 0;
    unsigned long _calHoldMs = 0;
    unsigned long _calStartedMs = 0;
    unsigned long _calLastStepMs = 0;
    float _calSumX = 0.0f, _calSumY = 0.0f, _calSumZ = 0.0f;
    uint16_t _calSamples = 0;
    float _tmpUpX = 0.0f, _tmpUpY = -1.0f, _tmpUpZ = 0.0f;
    float _tmpRtX = 1.0f, _tmpRtY = 0.0f, _tmpRtZ = 0.0f;

    // Shake, knock, tumble, flip & auto-rotate timers
    unsigned long _firstShakePeakMs = 0;
    unsigned long _lastShakePeakMs = 0;
    unsigned long _lastShakeFireMs = 0;
    unsigned long _lastMotionEventMs = 0;
    uint8_t _shakePeaks = 0;

    bool _knockPending = false;
    unsigned long _knockStartMs = 0;
    uint8_t _knockCalmTicks = 0;

    unsigned long _tumbleHoldStartMs = 0;
    unsigned long _lastTumbleMs = 0;

    unsigned long _flipHoldStartMs = 0;
    int _rotCand = -1;
    unsigned long _rotHoldStartMs = 0;
};
