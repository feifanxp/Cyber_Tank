#pragma once
#include <stdint.h>
#include <math.h>

struct Shake {
  enum Action { ToggleLab, NextStyle, NextPreset, Feed, Disabled, ClearTank };
  static constexpr Action binding = NextStyle;
  static constexpr uint32_t lockMs = 1500;
  uint32_t last=0;
  bool locked=false;
  Action pending=Disabled;

  // A completed one-second motion window is already validated by ShakeDetector.
  void edge(uint32_t now) {
    if (locked && (uint32_t)(now-last) < lockMs) return;
    last=now;
    locked=true;
    pending=binding;
  }
  Action poll(uint32_t now) {
    if (locked && (uint32_t)(now-last) >= lockMs) locked=false;
    Action result=pending;
    pending=Disabled;
    return result;
  }
  bool moving() const { return locked; }
};

// Converts ADXL345 samples into a debounced continuous-motion gesture.
// A gesture fires after approximately one second of ongoing shaking.
struct ShakeDetector {
  static constexpr float triggerCounts = 40.0f; // about 0.16 g
  static constexpr float releaseCounts = 22.0f; // about 0.09 g hysteresis
  static constexpr uint32_t baselineTauMs = 1200;
  static constexpr uint32_t startupCalibrationMs = 1200;
  static constexpr uint32_t motionGapMs = 180;
  static constexpr uint32_t gestureMs = 1000;
  float baseline[3] = {0, 0, 0};
  uint32_t lastSampleMs = 0;
  uint32_t startedAtMs = 0;
  uint32_t motionStartedMs = 0;
  uint32_t lastMotionMs = 0;
  bool initialized = false;
  bool armed = true;
  bool gestureFired = false;

  bool update(int16_t x, int16_t y, int16_t z, uint32_t now) {
    if (!initialized) {
      baseline[0] = x; baseline[1] = y; baseline[2] = z;
      lastSampleMs = startedAtMs = now;
      initialized = true;
      return false;
    }
    uint32_t dt = now - lastSampleMs;
    lastSampleMs = now;
    if ((uint32_t)(now - startedAtMs) < startupCalibrationMs) {
      float alpha = (float)dt / (startupCalibrationMs + (float)dt);
      baseline[0] += alpha * (x - baseline[0]);
      baseline[1] += alpha * (y - baseline[1]);
      baseline[2] += alpha * (z - baseline[2]);
      return false;
    }

    float dx = x - baseline[0], dy = y - baseline[1], dz = z - baseline[2];
    float deviation = sqrtf(dx * dx + dy * dy + dz * dz);
    float alpha = (float)dt / (baselineTauMs + (float)dt);
    const bool active = deviation >= triggerCounts;

    if (active) {
      if (!motionStartedMs) motionStartedMs = now;
      lastMotionMs = now;
      if (!gestureFired && (uint32_t)(now - motionStartedMs) >= gestureMs) {
        gestureFired = true;
        return true;
      }
    } else if (motionStartedMs && (uint32_t)(now - lastMotionMs) > motionGapMs) {
      motionStartedMs = 0;
      lastMotionMs = 0;
      gestureFired = false;
    }

    // Keep the old hysteresis behavior for the baseline, but allow brief
    // low-deviation samples while the user is continuously shaking.
    if (deviation < triggerCounts) {
      baseline[0] += alpha * (x - baseline[0]);
      baseline[1] += alpha * (y - baseline[1]);
      baseline[2] += alpha * (z - baseline[2]);
    }
    armed = deviation < releaseCounts || armed;
    return false;
  }
};
