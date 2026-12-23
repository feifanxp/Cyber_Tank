#include <cassert>
#include "../firmware/AI_VOX/AccelInteraction.h"

int main() {
  AccelInteraction a;
  assert(!a.update(0, 0, 256, 0));
  for (uint32_t t = 20; t <= 1000; t += 20) a.update(0, 0, 256, t);
  assert(a.face == AccelInteraction::ZPlus);
  assert(a.isFlat() && a.isInverted());
  assert(a.update(0, 0, 380, 1020));
  assert(a.tapCount == 1);
  AccelInteraction inverted;
  assert(!inverted.update(0, 0, -256, 0));
  for (uint32_t t = 20; t <= 1200; t += 20) inverted.update(0, 0, -256, t);
  assert(inverted.face == AccelInteraction::ZMinus);
  assert(inverted.isFlat() && !inverted.isInverted());
  AccelInteraction moving;
  moving.update(0, 0, 256, 0);
  moving.update(100, 0, 256, 20);
  assert(moving.shaking);
  moving.update(-100, 0, 256, 40);
  assert(moving.shakeDurationMs > 0);
}
