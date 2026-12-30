#pragma once
#include "Detector.h"
#include "AccelInteraction.h"

struct LiveLab {
  Detector d;
  int channel=-1, blocks=0, last=0, until=0;
  float energy[2]={};
  uint32_t nextFrame=0;
  void reset() { this->~LiveLab(); new(this) LiveLab(); }
  void process(const int32_t pcm[][2]) {
    if(channel<0) {
      for(int ch=0;ch<2;ch++) for(int i=1;i<160;i++)
        energy[ch]+=abs((pcm[i][ch]>>16)-(pcm[i-1][ch]>>16));
      if(++blocks<30) return;
      channel=energy[1]>energy[0];
      if(!energy[channel]) {channel=-1;blocks=0;return;}
    }
    int16_t mono[160];
    for(int i=0;i<160;i++) mono[i]=pcm[i][channel]>>16;
    d.push(mono);
    if(d.label>=Detector::Knock && d.label<=Detector::Music) {last=d.label;until=d.ticks+40;}
  }
  void draw(TFT_eSprite& s,bool ready,bool accelReady,int16_t ax,int16_t ay,int16_t az,const AccelInteraction& accel) {
    static const char* names[]={"QUIET","KNOCK","BLOW","WHISTLE","VOICE","MUSIC","UNKNOWN","CALIBRATE"};
    static const uint16_t ink[]={0x9cf3,0xfda4,0x37f6,0x4dff,0xfb72,0xb47f,0xbdf7,0xffff};
    const int now=d.ticks<until?last:int(d.label);
    s.fillRect(0,0,240,240,0x0843);
    s.setTextDatum(TL_DATUM);s.setTextSize(1);s.setTextColor(0x9cf3);
    s.drawString("SOUND LAB   /   LIVE",10,7,2);
    s.drawString("SENS 3",176,7,2);
    s.setTextColor(ink[now]);s.drawCentreString(ready?names[now]:"NO MIC",120,36,4);
    if(d.ticks>151) for(int i=0;i<40;i++) {
      float peak=0;
      for(int k=1+i*6;k<=6+i*6;k++) peak=fmaxf(peak,d.power[k]);
      int height=constrain(int(6*log10f(1+peak/500)),1,43);
      s.fillRect(10+i*55/10,112-height,4,height,ink[now]);
    }
    char buf[64];s.setTextColor(TFT_WHITE);
    snprintf(buf,sizeof(buf),"RMS %d   Floor %d   %d Hz",int(d.rms),int(d.floor),d.hz);
    s.drawString(buf,10,120,2);
    snprintf(buf,sizeof(buf),"Low %d%%   Tone %d%%",int(d.low*100),int(d.tone*100));s.drawString(buf,10,143,2);
    snprintf(buf,sizeof(buf),"Hits %d    Poly %d/100",d.hits,d.poly);s.drawString(buf,10,166,2);
    s.setTextColor(accelReady?0x47df:0xfda4);
    if(accelReady) snprintf(buf,sizeof(buf),"ACC X %+d Y %+d Z %+d",ax,ay,az);
    else snprintf(buf,sizeof(buf),"ACCELEROMETER OFFLINE");
    s.drawString(buf,10,187,2);
    s.setTextColor(accelReady?0x9cf3:0xfda4);
    const char* placement = accel.isInverted()?"INVERTED":(accel.isOnBack()?"BACK":(accel.isUpright()?"UPRIGHT":"ANGLE"));
    snprintf(buf,sizeof(buf),"FACE %s %s HIT %lu",AccelInteraction::faceName(accel.face),placement,(unsigned long)accel.tapCount);
    s.drawString(buf,10,204,2);
    snprintf(buf,sizeof(buf),"SHAKE %s %2.1fHz %lums",accel.shaking?"ON":"OFF",accel.shakeHz,(unsigned long)accel.shakeDurationMs);
    s.drawString(buf,10,220,2);
    if(ready) Serial.printf("LAB %s rms=%.1f floor=%.1f hz=%d hits=%d\n",names[d.label],d.rms,d.floor,d.hz,d.hits);
  }
};
