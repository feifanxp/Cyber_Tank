#include <initializer_list>
#include "../firmware/AI_VOX/BubbleGame.h"
#include <cassert>
#include <cstdio>
using namespace BubbleBay;
int main() {
  Reading r{};
  uint8_t b[]={0x5a,0x82,0x0d,0x55,0,5,0,0x16,2,1,7,0x97};
  assert(decode(b,12,r) && r.pressure==263 && r.seconds==22);
  for(int i=0;i<12;i++) { b[i]^=1; assert(!decode(b,12,r)); b[i]^=1; }
  b[2]^=1; b[11]^=1;
  assert(!decode(b,12,r) && !decode(b,11,r) && r.pressure==263);
  for(int p:{79,80,150,151,249,250}) {
    Game edge;
    edge.sample({1,uint16_t(p)},0);
    edge.sample({1,uint16_t(p)},300);
    assert(edge.power==(p<80?Light:p<=150?Good:p<250?High:Jam));
  }
  Game g;
  g.sample({22,263},0); assert(g.tick(0) && g.power==Jam);
  g.sample({22,151},200); g.sample({22,151},700); assert(g.power==Jam);
  g.sample({22,150},800); g.sample({22,150},1099); assert(g.power==Jam);
  g.sample({22,150},1100); assert(g.power==Good);
  g.tick(1700); assert(g.paused && g.clock<23000);
  g.tick(3600); assert(g.stale && g.seconds==22);
  g.sample({44,78},3700); assert(g.tick(3700) && g.clock==44000 && g.hearts==3);
  g.sample({0,55},4000); assert(g.tick(4000) && g.clock==0);
  for(int seed=0;seed<100;seed++) for(int p:{55,115,250}) {
    Game a;
    for(int ms=0;ms<=120000;ms+=40) {
      if(ms%200==0) a.sample({uint16_t(ms/1000),uint16_t(p)},seed+ms);
      assert(a.tick(seed+ms));
    }
    assert(a.done && a.seconds==120);
    if(p==115) assert(a.hearts==3 && a.kills>=50);
    else assert(!a.hearts);
    if(p==250) assert(!a.kills);
    assert(!a.tick(seed+126000));
    a.sample({121,115},seed+127000); assert(!a.tick(seed+127000));
    a.sample({1,115},seed+128000); assert(a.tick(seed+128000) && a.hearts==3 && !a.done);
  }
  int valid=0; unsigned n;
  while(scanf("%u",&n)==1) {
    uint8_t bytes[256]; assert(n<=sizeof bytes);
    for(unsigned i=0;i<n;i++) assert(scanf("%hhx",bytes+i)==1);
    if(decode(bytes,n,r)) { printf("%d %d\n",r.seconds,r.pressure); ++valid; }
  }
  fprintf(stderr,"300 rounds passed; %d telemetry frames\n",valid);
}
