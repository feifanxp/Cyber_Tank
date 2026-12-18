#pragma once
#include "Detector.h"

// One update per 20 ms spectrum. Wind classification is bursty on an enclosed mic,
// so retain accumulated wind evidence across short VOICE/UNKNOWN classification gaps.
struct SoundActions {
  enum Event { None, AddFish, Color };
  int windFrames=0, gap=0, release=0;
  Event latched=None;
  Event tick(const Detector& d) {
    if (d.ticks<=150 || d.ticks%2) return None;
    if (latched) {
      const bool sustained=latched==Color ? d.label==Detector::Blow : d.label==Detector::Whistle;
      // Ignore raw single-frame spectral candidates. Require half a second without
      // the confirmed event class before another gesture can fire.
      release=sustained?0:release+1;
      if(release>=25) { latched=None; release=0; }
      return None;
    }
    if(d.label==Detector::Whistle) return fire(AddFish);

    if(d.wind>=3 && !d.hold) {
      gap=0;
      if(++windFrames>100 && d.label==Detector::Blow) return fire(Color);
    } else if(++gap>10 || d.label==Detector::Knock || d.label==Detector::Whistle) {
      windFrames=0;
      gap=0;
    }
    return None;
  }
  Event fire(Event event) {
    latched=event;release=windFrames=gap=0;
    return event;
  }
};
