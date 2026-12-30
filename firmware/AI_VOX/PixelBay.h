#pragma once
#include <stdint.h>
#include <math.h>

namespace PixelBay {
// Each microphone block spans 10 ms. Ignore brief dips between syllables.
struct Shelter {
  int loud=0, gap=0, quiet=0;
  bool hiding=false;
  void tick(float rms,float floor) {
    float base=floor<3?3:floor;
    if (!hiding) {
      if (rms>=base*8) {
        gap=0;
        if (++loud>=100) { hiding=true; loud=0; }
      } else if (++gap>=15) gap=loud=0;
    } else {
      quiet=rms<base*3 ? quiet+1 : 0;
      if (quiet>=180) { hiding=false; quiet=0; }
    }
  }
};
// Only advance the cruise clock while swimming: the centre and heading
// stay fixed through inflation, sustained noise and recovery.
struct Puffer {
  float cruise=0, puff=0;
  void advance(bool danger,float dt) {
    if(danger) puff=fminf(1, puff+dt/.35f);
    else if(puff>0) puff=fmaxf(0, puff-dt/1.2f);
    else cruise=fmodf(cruise+dt, 62.831853f);
  }
  int x() const { return 120+int(88*sinf(.3f*cruise)); }
  int y() const { return 94+int(34*sinf(.5f*cruise)+6*sinf(1.7f*cruise)); }
  int direction() const { return cosf(.3f*cruise)<0 ? -1 : 1; }
};
// Coordinates are fish centres. The door is also the starting point for a
// fresh outward heading, not an overlay on a still-moving school.
struct Swim {
  enum Stage { Free, Waiting, Entering, Inside, Leaving } stage=Free;
  float delay=0, elapsed=0, duration=1, startX=0, startY=0, bend=0;
  static constexpr float doorX=120, doorY=205;
  bool hidden() const { return stage==Inside; }
  float scale() const {
    float u=elapsed/duration;
    if(stage==Entering) return fminf(1.f,(1-u)*5);
    if(stage==Leaving) return fminf(1.f,u*6);
    return 1;
  }
  template<class Random>
  bool advance(bool hiding,float dt,float& x,float& y,float& vx,float& vy,float speed,Random range) {
    if(hiding && (stage==Free || stage==Leaving)) {
      delay=stage==Free ? range(0,.85f) : 0;
      stage=Waiting;
    }
    if(stage==Waiting) {
      if(!hiding) stage=Free;
      else if((delay-=dt)<=0) {
        stage=Entering;
        startX=x; startY=y; elapsed=0;
        float dx=doorX-x, dy=doorY-y;
        float distance=hypotf(dx,dy);
        duration=.38f+distance/range(175,255);
        bend=range(-.19f,.19f);
      }
    }
    if(stage==Entering) {
      elapsed=fminf(duration,elapsed+dt);
      float u=elapsed/duration;
      float t=u*u*(3-2*u), arc=4*t*(1-t)*bend;
      float dx=doorX-startX, dy=doorY-startY;
      float nextX=startX+dx*t-dy*arc;
      if(nextX!=x) vx=nextX>x?1:-1;
      x=nextX; y=startY+dy*t+dx*arc;
      if(elapsed>=duration) {
        stage=Inside;
        delay=range(.08f,2.15f);
      }
      return true;
    }
    if(stage==Inside) {
      if(hiding || (delay-=dt)>0) return true;
      stage=Leaving;
      elapsed=0; duration=range(1.1f,1.75f);
      float angle=range(.28f,1.48f);
      vx=cosf(angle)*(range(0,1)<.5f?-1:1); vy=-sinf(angle);
      bend=range(30,58); // initial burst above normal cruise speed
    }
    if(stage==Leaving) {
      elapsed=fminf(duration,elapsed+dt);
      float u=elapsed/duration;
      // Integrate a gradually fading burst, ending at normal swimming speed.
      float distance=elapsed*(speed+bend*(1-u+u*u/3));
      x=doorX+vx*distance; y=doorY+vy*distance;
      if(elapsed>=duration) stage=Free;
      return true;
    }
    return false;
  }
};
struct Backdrop {
  uint8_t pixels[3200]={}; // 80x80, high nibble first, zero is transparent
  bool decode(const char* hex) {
    if (!hex || !*hex) { *this={}; return true; }
    for (int i=0;i<6400;i++) {
      char c=hex[i];
      int v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;
      if(v<0) return false;
      if(i&1) pixels[i/2]|=v; else pixels[i/2]=v<<4;
    }
    return !hex[6400];
  }
  int at(int i) const { return (pixels[i/2]>>(i&1?0:4))&15; }
};
}
