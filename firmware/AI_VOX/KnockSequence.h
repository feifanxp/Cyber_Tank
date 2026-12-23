#pragma once

// One tick per 10 ms audio window. Wait for the group to end before feeding.
class KnockSequence {
  int count = 0, remaining = 0;
 public:
  enum class Action { None, Feed, AddFish, ToggleLab };
  void reset() { count = remaining = 0; }
  Action tick(bool hit) {
    if (hit) {
      remaining = 50;
      if (count < 5 && ++count == 5) return Action::ToggleLab;
    } else if (remaining && --remaining == 0) {
      const int n = count;
      reset();
      if (n == 2) return Action::Feed;
      if (n == 3) return Action::AddFish;
    }
    return Action::None;
  }
};
