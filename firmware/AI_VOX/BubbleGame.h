#pragma once
#include <stdint.h>
#include <stddef.h>

namespace BubbleBay {
struct Reading { uint16_t seconds, pressure; };
inline bool decode(const uint8_t* b, size_t n, Reading& out) {
  if (!b || n!=12 || b[0]!=0x5a || b[1]!=0x82 || b[2]!=0x0d || b[4] || b[5]!=5) return false;
  uint8_t sum=0;
  for(size_t i=0;i<n;i++) sum^=b[i];
  if(sum) return false;
  out={uint16_t(b[6]*256+b[7]),uint16_t(b[9]*256+b[10])};
  return true;
}

enum Power { Light, Good, High, Jam };
constexpr int normalMin=80, normalMax=150, jamAt=250;
constexpr int hp[]={2,3,5}, travel[]={6000,9000,12000};
struct Enemy {
  int kind, lane, remaining, life, falling;
  int x() const { return 36+remaining*76/travel[kind]; }
  int y() const { return 37+lane*23; }
};
struct Shot { int target, age; bool live; };
struct Game {
  Enemy enemies[6]{};
  Shot shots[3]{};
  uint32_t seed=1, lastSample=0, advanced=0, changed=0, finished=0;
  int seconds=0, pressure=0, clock=0, wave=-1, next=0, count=0;
  int hearts=3, shield=0, cooldown=0, aim=0, flash=0, kills=0;
  uint8_t queue[21]{};
  Power power=Light, candidate=Light;
  bool active=false, done=false, stale=false, paused=false, visible=false;

  unsigned pick(unsigned n) {
    seed=1664525u*seed+1013904223u;
    return (seed>>8)%n;
  }
  void prepare(int w) {
    static constexpr int budget[4][3]={{6,3,0},{6,5,2},{8,6,3},{8,8,5}};
    wave=w; count=next=0;
    for(int k=0;k<3;k++) for(int i=0;i<budget[w][k];i++) queue[count++]=k;
    for(int i=count-1;i>0;i--) {
      int j=pick(i+1); uint8_t t=queue[j]; queue[j]=queue[i]; queue[i]=t;
    }
  }
  int spawnTime() const {
    int start=wave?1000:3000;
    return wave*30000+start+next*((wave==3?25000:30000)-start)/count;
  }
  void seek(int ms) {
    clock=ms;
    if(wave!=clock/30000) prepare(clock/30000);
    while(next<count && spawnTime()<clock) ++next;
  }
  void spawn(int k) {
    int first=pick(3);
    for(int i=0;i<3;i++) {
      int lane=(first+i)%3;
      Enemy *freeSlot=nullptr;
      bool clear=true;
      for(int j=2*lane;j<2*lane+2;j++) {
        Enemy &e=enemies[j];
        if(!e.life && !e.falling) freeSlot=&e;
        if(e.life && (e.x()>96 || e.remaining+1200>travel[k])) clear=false;
      }
      if(clear && freeSlot) { *freeSlot={k,lane,travel[k],hp[k],0}; return; }
    }
  }
  void fire() {
    int best=-1;
    for(int i=0;i<6;i++) {
      Enemy &e=enemies[i]; int needed=e.life;
      for(auto &s:shots) if(s.live && s.target==i) --needed;
      if(needed<=0) continue;
      if(best<0 || e.remaining<enemies[best].remaining ||
         (e.remaining==enemies[best].remaining && e.life<enemies[best].life)) best=i;
    }
    if(best<0) return;
    for(auto &s:shots) if(!s.live) {
      s={best,0,true}; aim=enemies[best].lane-1; flash=120;
      cooldown=power==Light?1500:333; break;
    }
  }
  void step(int dt) {
    clock+=dt;
    if(clock>=120000) return;
    if(wave!=clock/30000) prepare(clock/30000);
    if(next<count && clock>=spawnTime()) spawn(queue[next++]);
    if(shield>0) shield-=dt;
    if(flash>0) flash-=dt;
    for(auto &s:shots) if(s.live && (s.age+=dt)>=250) {
      s.live=false; auto &e=enemies[s.target];
      if(e.life && !--e.life) { e.falling=400; ++kills; }
    }
    for(int i=0;i<6;i++) {
      Enemy &e=enemies[i];
      if(e.falling>0 && (e.falling-=dt)<0) e.falling=0;
      if(!e.life || (e.remaining-=dt)>0) continue;
      e.life=0;
      for(auto &s:shots) if(s.target==i) s.live=false;
      if(hearts && shield<=0) { --hearts; shield=2000; }
    }
    if(cooldown>0) cooldown-=dt;
    if(power!=Jam && cooldown<=0) fire();
  }
  void sample(Reading r,uint32_t now) {
    if(done && r.seconds>=120) return;
    if(!active || r.seconds<seconds) {
      if(r.seconds>=120) return;
      *this=Game{}; active=true; seed=now+1; advanced=now;
      seek(r.seconds*1000);
    }
    if(r.seconds>=120) { done=true; visible=true; finished=now; seconds=120; return; }
    if(r.seconds!=seconds) {
      if(r.seconds>seconds+1 || now-lastSample>2000) seek(r.seconds*1000);
      seconds=r.seconds; advanced=now;
    }
    lastSample=now; pressure=r.pressure;
    Power p=pressure>=jamAt?Jam:pressure>normalMax?High:pressure>=normalMin?Good:Light;
    if(power==Jam && p==High) p=Jam;
    if(candidate!=p) { candidate=p; changed=now; }
    if(p==Jam || now-changed>=300) {
      if(p!=power && (power==Light || power==Jam)) cooldown=0;
      power=p;
    }
  }
  // Interpolate at most one reported second; a stationary counter never advances waves.
  bool tick(uint32_t now) {
    if(!active) return false;
    if(done) {
      visible=visible && now-finished<6000;
      return visible;
    }
    stale=now-lastSample>2000;
    paused=now-advanced>1500;
    visible=now-lastSample<12000 && now-advanced<30000;
    if(!stale && !paused) {
      int target=seconds*1000+int(now-advanced<1000?now-advanced:999);
      while(clock<target) step(target-clock>20?20:target-clock);
    }
    return visible;
  }
};
}
