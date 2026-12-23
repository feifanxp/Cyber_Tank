#include <initializer_list>
#include <cassert>
#include "../firmware/AI_VOX/KnockSequence.h"
using Action = KnockSequence::Action;
int main() {
  KnockSequence sequence;
  for (int n : {1,2,3,4,5,6,9,5,5,4,2}) {
    for (int i=1; i<=n; ++i) {
      Action expected = i==5 ? Action::ToggleLab : Action::None;
      assert(sequence.tick(true) == expected);
      for (int j=0; j<49; ++j) assert(sequence.tick(false)==Action::None);
    }
    Action expected = n==2 ? Action::Feed : (n==3 ? Action::AddFish : Action::None);
    assert(sequence.tick(false)==expected);
  }
  sequence.tick(true);
  sequence.tick(true);
  sequence.reset();
  for (int i=0; i<60; ++i) assert(sequence.tick(false)==Action::None);
}
