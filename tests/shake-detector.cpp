#include <cassert>
#include "../firmware/AI_VOX/Shake.h"

int main() {
  ShakeDetector d;
  assert(!d.update(0, 0, 256, 0));
  for (uint32_t t=20; t<=1200; t+=20) assert(!d.update(0, 0, 256, t));

  // Repeated alternating acceleration is one continuous shake and fires at ~1s.
  bool fired=false;
  for (uint32_t t=1220; t<=2200; t+=20) {
    bool event=d.update((t/20)%2 ? 80 : -80, 0, 256, t);
    assert(!event);
  }
  fired=d.update(80, 0, 256, 2220);
  assert(fired);
  assert(!d.update(-80, 0, 256, 2240)); // no repeat within the same shake

  // A quiet interval rearms a later shake.
  for (uint32_t t=2260; t<=2500; t+=20) d.update(0, 0, 256, t);
  bool firedAgain=false;
  for (uint32_t t=2520; t<=3520; t+=20) {
    if (d.update((t/20)%2 ? 80 : -80, 0, 256, t)) firedAgain=true;
  }
  assert(firedAgain);
}
