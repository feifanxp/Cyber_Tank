#pragma once
#include <stdint.h>

// Alternating debounced edges, followed by a full quiet period before rearming.
struct Shake {
  enum Action { ToggleLab, NextStyle, NextPreset, Feed, Disabled };
  static constexpr Action binding = NextPreset;
  uint32_t first=0,last=0;
  int edges=0;
  bool locked=false;
  bool edge(uint32_t now) {
    uint32_t gap=now-last;
    if(locked && gap<1500){last=now;return false;}
    locked=false;
    if(edges && gap<45) return false;
    if(!edges || now-first>900){first=now;edges=0;}
    last=now;
    if(++edges<3) return false;
    edges=0;locked=true;return true;
  }
};
