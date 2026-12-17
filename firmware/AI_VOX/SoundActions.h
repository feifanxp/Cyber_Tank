#pragma once
#include "Detector.h"

// One update per 20 ms spectrum. Keep the latch through brief classification gaps.
struct SoundActions {
  enum Event { None, AddFish, Theme };
  int windFrames=0, gap=0, release=0;
  bool latched=false;
  Event tick(const Detector& d) {
    if (d.ticks<=150 || d.ticks%2) return None;
    if (latched) {
      release=(d.wind || d.pure || d.label==Detector::Blow || d.label==Detector::Whistle)?0:release+1;
      if(release>=25) latched=false;
      return None;
    }
    if(d.label==Detector::Whistle) return fire(AddFish);
    // Include the classifier's initial 9 wind frames. Gaps don't earn time.
    if(d.wind && !d.hold) {
      gap=0;
      if(++windFrames>100 && d.label==Detector::Blow) return fire(Theme);
    } else if(++gap>4 || d.label==Detector::Voice || d.label==Detector::Knock) {
      windFrames=0;
    }
    return None;
  }
  Event fire(Event event) {
    latched=true;release=windFrames=gap=0;
    return event;
  }
};
