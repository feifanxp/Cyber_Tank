#pragma once
#include <stdint.h>

struct Shake {
  enum Action { ToggleLab, NextStyle, NextPreset, Feed, Disabled, ClearTank };
  static constexpr Action binding = NextStyle;
  static constexpr uint32_t pauseMs=600;
  uint32_t first=0,last=0;
  int edges=0;
  bool locked=false;
  Action pending=Disabled;

  void edge(uint32_t now) {
    const uint32_t gap=now-last;
    if(locked && gap<1500){last=now;return;}
    locked=false;
    if(edges && gap<45) return;
    if(edges && gap>=pauseMs) finish();
    if(!edges || (edges<3 && now-first>900)){first=now;edges=0;}
    last=now;
    ++edges;
    // Require actual movement beyond five seconds, not just the end timeout.
    if(edges>=3 && now-first>5000){
      pending=ClearTank;
      locked=true;
      edges=0;
    }
  }
  void finish() {
    if(edges>=3 && pending==Disabled) pending=binding;
    edges=0;
  }
  Action poll(uint32_t now) {
    if(edges && now-last>=pauseMs) finish();
    if(locked && now-last>=1500) locked=false;
    Action result=pending;
    pending=Disabled;
    return result;
  }
  bool moving() const { return edges>=3 || locked; }
};
