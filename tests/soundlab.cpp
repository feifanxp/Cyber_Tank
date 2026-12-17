#include "../firmware/AI_VOX/Detector.h"
#include <cstdio>
#include <cassert>
static float wave(int sample,int hz) {return sinf(6.2831853f*hz*(sample%16000)/16000);}
int main(){
  for(int kind=0;kind<=6;kind++) {
    Detector d;
    int16_t pcm[160];
    unsigned seed=17;
    int matched=0;
    for(int frame=0;frame<550;frame++) {
      for(int i=0;i<160;i++) {
        int n=frame*160+i;
        seed=seed*1664525+1013904223;
        float noise=int(seed>>24)-128;
        float x=noise*.03f;
        if(frame>=150) switch(kind){
          case 1: if(frame%50==0) x+=noise*8;break;
          case 2: x+=400*wave(n,70)+200*wave(n,130)+noise;break;
          case 3: x+=300*wave(n,1800);break;
          case 4: if(frame%50<31) x+=250*wave(n,210)+140*wave(n,420);break;
          case 5: x+=200*(wave(n,330)+wave(n,550)+wave(n,770)+wave(n,990));break;
          case 6: x+=noise*3;break;
        }
        pcm[i]=int16_t(x);
      }
      d.push(pcm);
      if(frame>=350 && d.label==kind) ++matched;
    }
    printf("case=%d hits=%d matched=%d/200\n",kind,d.hits,matched);
    if(kind==1) assert(d.hits==8);
    else {assert(d.hits==0);assert(matched>90);}
  }
}
