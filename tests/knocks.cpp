#include <initializer_list>
#include <cassert>
#include "../firmware/AI_VOX/KnockSequence.h"
using Action = KnockSequence::Action;
int main() {
  KnockSequence sequence;
  for (int n : {1,2,3,4,5,6,9,4,2}) {
    for (int i=1; i<=n; ++i) {
      assert(sequence.tick(true) == (i==5 ? Action::Style : Action::None));
      for (int j=0; j<49; ++j) assert(sequence.tick(false)==Action::None);
    }
    assert(sequence.tick(false)==(n==2 ? Action::Feed : n==4 ? Action::Preset : Action::None));
  }
  sequence.tick(true);
  sequence.tick(true);
  sequence.reset();
  for (int i=0; i<60; ++i) assert(sequence.tick(false)==Action::None);
}
