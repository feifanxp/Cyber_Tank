#include <cassert>
#include "../firmware/AI_VOX/Shake.h"
int main() {
  Shake s;
  s.edge(1000);
  assert(s.poll(1000)==Shake::NextStyle);
  assert(s.moving());
  assert(s.poll(2499)==Shake::Disabled && s.moving());
  assert(s.poll(2500)==Shake::Disabled && !s.moving());
  s.edge(2600);
  assert(s.poll(2600)==Shake::NextStyle);
}
