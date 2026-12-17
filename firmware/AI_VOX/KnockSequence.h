#pragma once

// One tick per 10 ms audio window. Only the longest gesture fires immediately.
class KnockSequence {
  int count = 0, remaining = 0;
 public:
  enum class Action { None, Feed, Preset, Style };
  void reset() { count = remaining = 0; }
  Action tick(bool hit) {
    if (hit) {
      remaining = 50;
      if (count < 5 && ++count == 5) return Action::Style;
    } else if (remaining && --remaining == 0) {
      const int n = count;
      reset();
      if (n == 2) return Action::Feed;
      if (n == 4) return Action::Preset;
    }
    return Action::None;
  }
};
