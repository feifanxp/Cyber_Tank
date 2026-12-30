#include <initializer_list>
#include <cassert>
#include "../firmware/AI_VOX/KnockSequence.h"
using Action = KnockSequence::Action;
using Mode = KnockSequence::Mode;
int main() {
  KnockSequence sequence;
  uint32_t now=0;
  auto tick=[&](bool hit){ now+=10; return sequence.tick(hit,now); };
  auto pause=[&](int n){ while(n--) assert(tick(false)==Action::None); };
  sequence.select(Mode::Normal);
  for (int n : {1,2,3,4,5,6,9,5,5,4,2}) {
    for (int i=1; i<=n; ++i) {
      assert(tick(true)==Action::None);
      pause(49);
    }
    Action expected = n==2 ? Action::Feed : (n==3 ? Action::AddFish : Action::None);
    assert(tick(false)==expected);
  }
  tick(true);
  sequence.select(Mode::Back);
  assert(tick(true)==Action::None);
  pause(49);
  assert(tick(true)==Action::NextStyle);
  pause(98);
  assert(tick(true)==Action::None); // 990 ms, cannot seed the next double knock
  assert(tick(true)==Action::None); // 1000 ms
  pause(20);
  assert(tick(true)==Action::NextStyle);
  sequence.select(Mode::Normal);
  tick(true); tick(true); pause(49);
  assert(tick(false)==Action::Feed);
  sequence.select(Mode::Back);
  pause(60); tick(true); pause(50);
  assert(tick(true)==Action::None);
  sequence.select(Mode::Ignore);
  for(int i=0;i<6;i++) assert(tick(true)==Action::None);
  sequence.select(Mode::Inverted);
  for(int i=0;i<4;i++) assert(tick(true)==Action::None);
  assert(sequence.enteringLab());
  sequence.select(Mode::Normal);
  assert(!sequence.enteringLab() && tick(true)==Action::None);
  for(Mode mode:{Mode::Inverted,Mode::Lab}) {
    sequence.select(mode);
    for(int i=0;i<4;i++) { assert(tick(true)==Action::None); pause(25); }
    assert(tick(true)==Action::ToggleLab);
    assert(tick(true)==Action::None);
    pause(50);
  }
}
