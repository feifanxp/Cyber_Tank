#pragma once

#include <stdint.h>
#include <math.h>

// Diagnostic interpretation for the ADXL345. Values are in ADXL345 full-resolution counts.
struct AccelInteraction {
  enum Face { Unknown, XPlus, XMinus, YPlus, YMinus, ZPlus, ZMinus };

  static constexpr float gravityCounts = 256.0f;
  static constexpr float tapThreshold = 95.0f;
  static constexpr float shakeThreshold = 48.0f;
  static constexpr float shakeRelease = 30.0f;
  static constexpr uint32_t tapLockMs = 180;
  static constexpr uint32_t quietEndMs = 350;

  float filtered[3] = {0, 0, 0};
  float previousHighPass[3] = {0, 0, 0};
  uint32_t lastMs = 0;
  uint32_t lastTapMs = 0;
  uint32_t shakeStartedMs = 0;
  uint32_t lastMotionMs = 0;
  uint32_t lastMotionEdgeMs = 0;
  bool initialized = false;
  bool shaking = false;
  Face face = Unknown;
  uint32_t tapCount = 0;
  float shakeHz = 0;
  uint32_t shakeDurationMs = 0;

  static const char* faceName(Face value) {
    switch (value) {
      case XPlus: return "X+";
      case XMinus: return "X-";
      case YPlus: return "Y+";
      case YMinus: return "Y-";
      case ZPlus: return "Z+";
      case ZMinus: return "Z-";
      default: return "--";
    }
  }

  bool update(int16_t x, int16_t y, int16_t z, uint32_t now) {
    if (!initialized) {
      filtered[0] = x; filtered[1] = y; filtered[2] = z;
      lastMs = now;
      initialized = true;
      return false;
    }
    uint32_t dt = now - lastMs;
    lastMs = now;
    float alpha = (float)dt / (180.0f + (float)dt);
    filtered[0] += alpha * (x - filtered[0]);
    filtered[1] += alpha * (y - filtered[1]);
    filtered[2] += alpha * (z - filtered[2]);

    float norm = sqrtf((float)x*x + (float)y*y + (float)z*z);
    float filteredNorm = sqrtf(filtered[0]*filtered[0] + filtered[1]*filtered[1] + filtered[2]*filtered[2]);
    if (filteredNorm > 190.0f && filteredNorm < 330.0f) {
      float ax = fabsf(filtered[0]), ay = fabsf(filtered[1]), az = fabsf(filtered[2]);
      float dominant = fmaxf(ax, fmaxf(ay, az));
      if (dominant > filteredNorm * 0.72f) {
        if (dominant == ax) face = filtered[0] >= 0 ? XPlus : XMinus;
        else if (dominant == ay) face = filtered[1] >= 0 ? YPlus : YMinus;
        else face = filtered[2] >= 0 ? ZPlus : ZMinus;
      }
    }

    float ix = x - filtered[0], iy = y - filtered[1], iz = z - filtered[2];
    float highPassNorm = sqrtf(ix*ix + iy*iy + iz*iz);
    bool tap = highPassNorm >= tapThreshold && (uint32_t)(now - lastTapMs) >= tapLockMs;
    if (tap) {
      ++tapCount;
      lastTapMs = now;
    }

    float dx = x - filtered[0], dy = y - filtered[1], dz = z - filtered[2];
    float motion = sqrtf(dx*dx + dy*dy + dz*dz);
    if (!shaking && motion >= shakeThreshold) {
      shaking = true;
      shakeStartedMs = now;
      if (lastMotionEdgeMs && now > lastMotionEdgeMs) {
        float period = (now - lastMotionEdgeMs) * 0.001f;
        if (period > 0.08f && period < 3.0f) shakeHz = 0.7f * shakeHz + 0.3f / period;
      }
      lastMotionEdgeMs = now;
    } else if (shaking && motion < shakeRelease) {
      shaking = false;
    }
    if (shaking) {
      lastMotionMs = now;
      shakeDurationMs = now - shakeStartedMs;
    } else if (lastMotionMs && now - lastMotionMs > quietEndMs) {
      shakeDurationMs = 0;
    }
    return tap;
  }

  bool isFlat() const {
    float n = sqrtf(filtered[0]*filtered[0] + filtered[1]*filtered[1] + filtered[2]*filtered[2]);
    return n > 190.0f && n < 330.0f && fabsf(filtered[2]) > 0.88f * n;
  }

  bool isInverted() const {
    // The sensor is mounted with its -Z side facing upward in the normal position.
    return isFlat() && filtered[2] > 0;
  }
};
