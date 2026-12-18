#include <cassert>
#include "../firmware/AI_VOX/Shake.h"
int main(){
  Shake s;
  s.edge(0);s.edge(12);s.edge(250);
  assert(s.poll(901)==Shake::Disabled);
  s.edge(1100);s.edge(1220);s.edge(1340);
  assert(s.moving() && s.poll(1939)==Shake::Disabled);
  assert(s.poll(1940)==Shake::NextStyle && !s.moving());
  for(uint32_t t=2000;t<=7000;t+=200){s.edge(t);assert(s.poll(t)==Shake::Disabled);}
  assert(s.poll(7600)==Shake::NextStyle); // exactly 5 seconds
  for(uint32_t t=8000;t<=13000;t+=250){s.edge(t);assert(s.poll(t)==Shake::Disabled);}
  s.edge(13060);assert(s.poll(13061)==Shake::ClearTank);
  for(uint32_t t=13200;t<=20000;t+=200){s.edge(t);assert(s.poll(t)==Shake::Disabled);}
  assert(s.poll(21500)==Shake::Disabled && !s.moving());
  for(uint32_t t=22000;t<=24600;t+=200) s.edge(t);
  assert(s.poll(25200)==Shake::NextStyle);
  for(uint32_t t=25400;t<=28000;t+=200) s.edge(t);
  assert(s.poll(28600)==Shake::NextStyle);
  Shake rollover;
  for(uint32_t i=0;i<=5200;i+=200) rollover.edge(0xffffff00u+i);
  assert(rollover.poll(0xffffff00u+5201)==Shake::ClearTank);
}
