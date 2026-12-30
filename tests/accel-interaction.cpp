#include <cassert>
#include "../firmware/AI_VOX/AccelInteraction.h"

int main() {
  using Zone=AccelInteraction::KnockZone;
  AccelInteraction a;
  assert(a.knockZone()==Zone::Buffer);
  assert(!a.update(0, 0, 256, 0));
  for (uint32_t t = 20; t <= 1000; t += 20) a.update(0, 0, 256, t);
  assert(a.face == AccelInteraction::ZPlus);
  assert(a.isFlat() && a.isInverted() && a.knockZone()==Zone::Inverted);
  assert(a.update(0, 0, 380, 1020));
  assert(a.tapCount == 1);
  AccelInteraction inverted;
  assert(!inverted.update(0, 0, -256, 0));
  for (uint32_t t = 20; t <= 1200; t += 20) inverted.update(0, 0, -256, t);
  assert(inverted.face == AccelInteraction::ZMinus);
  assert(inverted.isFlat() && !inverted.isInverted());
  assert(inverted.isUpright() && inverted.knockZone()==Zone::Normal);
  for (uint32_t t=1220;t<=2020;t+=20) inverted.update(-256,0,0,t);
  assert(inverted.face==AccelInteraction::XMinus && inverted.isOnBack());
  assert(!inverted.isInverted() && !inverted.isUpright());
  for (uint32_t t=2040;t<=2840;t+=20) inverted.update(-181,0,-181,t);
  assert(!inverted.isOnBack() && !inverted.isUpright() && inverted.knockZone()==Zone::Normal);
  for (uint32_t t=2860;t<=3660;t+=20) inverted.update(256,0,0,t);
  assert(!inverted.isOnBack());
  AccelInteraction back;
  back.update(-269,-15,0,0);
  assert(back.isOnBack());
  // Rotate the measured normal toward either side, vertically or diagonally.
  const float length=hypotf(269,15);
  for (int direction=0;direction<8;direction++) {
    float az=direction*0.7853981634f;
    for (int tenth=149;tenth<=201;tenth+=2) {
      float angle=tenth*0.001745329252f;
      back.filtered[0]=-269*cosf(angle)+15*sinf(angle)*cosf(az);
      back.filtered[1]=-15*cosf(angle)-269*sinf(angle)*cosf(az);
      back.filtered[2]=length*sinf(angle)*sinf(az);
      assert(back.isOnBack()==(tenth<150));
      assert(back.knockZone()==(tenth<150 ? Zone::Back : tenth<200 ? Zone::Buffer : Zone::Normal));
    }
  }
  AccelInteraction moving;
  moving.update(0, 0, 256, 0);
  moving.update(100, 0, 256, 20);
  assert(moving.shaking);
  moving.update(-100, 0, 256, 40);
  assert(moving.shakeDurationMs > 0);
}
