#pragma once
#include <cmath>
#include <stdint.h>

// 16 kHz mono, 160 samples/call. Decisions use 20 ms hops, not display time.
struct Detector {
  enum Label { Quiet, Knock, Blow, Whistle, Voice, Music, Unknown, Cal };
  static constexpr int N=512;
  float ring[N]={}, re[N], im[N], win[N], cs[N/2], sn[N/2], power[N/2];
  int pos=0, ticks=0, sensitivity=3, hits=0, hold=0, age=0, tail=0;
  float floor=1, rms=0, crest=0, low=0, tone=0, high=0, multi=0;
  int hz=0, active=0, wind=0, pure=0, lastHz=0, voiced=0;
  Label label=Cal;
  uint8_t history[100]={};
  int cursor=0, poly=0, busy=0;
  Detector() {
    for(int i=0;i<N;i++) {
      float a=6.2831853f*i/N;
      win[i]=.5f-.5f*cosf(a);
      if(i<N/2){cs[i]=cosf(a);sn[i]=-sinf(a);}
    }
  }
  void spectrum() {
    float mean=0;
    for(float x:ring) mean+=x/N;
    for(int i=0,j=0;i<N;i++) {
      re[j]=(ring[(pos+i)%N]-mean)*win[i]; im[j]=0;
      int b=N/2;
      while(b && (j&b)){j^=b;b>>=1;}
      j|=b;
    }
    for(int n=2;n<=N;n*=2) for(int a=0;a<N;a+=n) for(int k=0;k<n/2;k++) {
      int i=a+k,j=i+n/2,u=k*N/n;
      float x=cs[u]*re[j]-sn[u]*im[j],y=sn[u]*re[j]+cs[u]*im[j];
      re[j]=re[i]-x; im[j]=im[i]-y; re[i]+=x; im[i]+=y;
    }
    float total=.001f,bass=0,treble=0;
    int peak=1;
    for(int i=1;i<N/2;i++) {
      power[i]=re[i]*re[i]+im[i]*im[i]; total+=power[i];
      if(i<=7) bass+=power[i];
      if(i>=100) treble+=power[i];
      if(power[i]>power[peak]) peak=i;
    }
    hz=(peak*16000+256)/N;
    low=bass/total; high=treble/total; tone=power[peak];
    if(peak>1) tone+=power[peak-1];
    if(peak<255) tone+=power[peak+1];
    tone/=total;
    int peaks=0;
    for(int i=3;i<200;i++) if(power[i]>.023f*total && power[i]>power[i-1] && power[i]>power[i+1]) ++peaks;
    multi=peaks;
  }
  void push(const int16_t* data) {
    float sum=0, sq=0;
    for(int i=0;i<160;i++) {
      float x=data[i]; ring[pos]=x; pos=(pos+1)%N;
      sum+=x; sq+=x*x;
    }
    rms=sqrtf(fmaxf(0,sq/160-(sum/160)*(sum/160)));
    if(++ticks<=150) {floor+=(rms-floor)/ticks;return;}
    float gate=fmaxf(3,floor)* (4.5f-.6f*sensitivity);
    if(rms<gate) floor+=.004f*(rms-floor);
    if(hold) --hold;
    if(age) {
      crest=fmaxf(crest,rms);
      tail=rms<gate+crest*.12f?tail+1:0;
      if(++age>=9) {
        if(tail>=3){++hits;label=Knock;hold=13;}
        age=0;
      }
    } else if(!hold && active<3 && rms>gate*3) {age=1;crest=rms;tail=0;}
    if(ticks%2) return;
    spectrum();
    bool on=rms>gate;
    active=on?active+1:0;
    bool tonal=on && hz>=750 && hz<=4500 && tone>.68f;
    pure=tonal?(abs(hz-lastHz)<180?pure+1:1):0; lastHz=hz;
    wind=on && low>.63f && (tone<.52f || hz<100)?wind+1:0;
    voiced=on && hz>=94 && hz<2700 && high<.48f && tone<.94f?voiced+1:0;
    busy-=history[cursor]&1; poly-=history[cursor]>>1;
    bool chord=on && multi>=3 && tone<.68f;
    history[cursor]=int(on)+2*int(chord);cursor=(cursor+1)%100;
    busy+=on;poly+=chord;
    if(hold) return;
    if(!on) label=Quiet;
    else if(pure>=8) label=Whistle;
    else if(wind>=9) label=Blow;
    else if(busy>=75 && poly>=32) label=Music;
    else if(voiced>=4) label=Voice;
    else label=Unknown;
  }
};
