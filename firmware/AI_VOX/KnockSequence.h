#pragma once
#include <stdint.h>

// One tick per 10 ms audio window. Never carry a partial group across poses.
class KnockSequence {
 public:
  enum class Action { None, Feed, AddFish, ToggleLab, NextStyle };
  enum class Mode { Normal, Back, Inverted, Lab, Ignore };
 private:
  Mode mode = Mode::Ignore;
  int count = 0, remaining = 0;
  uint32_t switchedAt = 0;
  bool cooling = false;
 public:
  void reset() { count = remaining = 0; }
  void select(Mode next) {
    if (mode != next) { reset(); mode = next; }
  }
  bool enteringLab() const { return mode==Mode::Inverted && count>0; }
  Action tick(bool hit, uint32_t now) {
    if (cooling && uint32_t(now-switchedAt)>=1000) cooling=false;
    if (mode==Mode::Ignore || (mode==Mode::Back && cooling)) return Action::None;
    if (hit) {
      remaining = 50;
      if (count < 5) {
        ++count;
        if (mode==Mode::Back && count==2) {
          reset(); cooling=true; switchedAt=now;
          return Action::NextStyle;
        }
        if (count==5 && (mode==Mode::Inverted || mode==Mode::Lab)) return Action::ToggleLab;
      }
    } else if (remaining && --remaining == 0) {
      const int n = count;
      reset();
      if (mode==Mode::Normal && n==2) return Action::Feed;
      if (mode==Mode::Normal && n==3) return Action::AddFish;
    }
    return Action::None;
  }
};
