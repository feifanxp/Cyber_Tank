#include <Arduino.h>
#include <TFT_eSPI.h>
#include <driver/i2s_std.h>
#include "VoxDisplay.h"
#include "Detector.h"

Detector d;
TFT_eSPI tft;
TFT_eSprite screen(&tft);
i2s_chan_handle_t rx;
const char* names[]={"QUIET","KNOCK","BLOW","WHISTLE","VOICE","MUSIC","UNKNOWN","CALIBRATE"};
const uint16_t ink[]={0x9cf3,0xfda4,0x37f6,0x4dff,0xfb72,0xb47f,0xbdf7,0xffff};
int channel=-1, target=-1, counts[7]={}, remaining=0, startHits=0;
float energy[2]={};
int last=0, until=0, countdown=0, winner=-1;

void startMic() {
    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan.dma_frame_num = 160;
    chan.dma_desc_num = 12;
    ESP_ERROR_CHECK(i2s_new_channel(&chan, nullptr, &rx));
    i2s_std_config_t cfg = {};
    cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000);
    cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO);
    cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    cfg.gpio_cfg.bclk = GPIO_NUM_5;
    cfg.gpio_cfg.ws = GPIO_NUM_2;
    cfg.gpio_cfg.din = GPIO_NUM_4;
    cfg.gpio_cfg.dout = I2S_GPIO_UNUSED;
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx,&cfg));
  ESP_ERROR_CHECK(i2s_channel_enable(rx));
}

void setup() {
  Serial.begin(115200);
  pinMode(0,INPUT_PULLUP);
  pinMode(40,INPUT_PULLUP); pinMode(42,INPUT_PULLUP);
  pinMode(TFT_BL,OUTPUT);digitalWrite(TFT_BL,HIGH);
  initDisplay();
  screen.setColorDepth(16);
  if(!screen.createSprite(240,240)) abort();
  startMic();
}

void drawLab() {
  screen.fillSprite(0x0843);
  screen.setTextColor(0x9cf3);
  screen.drawString("SOUND LAB    01",10,7,2);
  char buf[64];
  snprintf(buf,sizeof(buf),"SENS %d",d.sensitivity);screen.drawString(buf,175,7,2);
  int now=d.ticks<150?Detector::Cal:d.ticks<until?last:int(d.label);
  screen.setTextColor(ink[now]);screen.drawCentreString(names[now],120,34,4);
  if(d.ticks>151) for(int i=0;i<40;i++) {
    float peak=0;
    for(int k=1+i*6;k<=6+i*6;k++) peak=fmaxf(peak,d.power[k]);
    int height=int(6*log10f(1+peak/500));
    height=constrain(height,1,43);
    screen.fillRect(10+i*55/10,112-height,4,height,ink[now]);
  }
  screen.setTextColor(TFT_WHITE);
  snprintf(buf,sizeof(buf),"RMS %d   Floor %d   %d Hz",int(d.rms),int(d.floor),d.hz);
  screen.drawString(buf,10,120,2);
  snprintf(buf,sizeof(buf),"Low %d%%   Tone %d%%",int(d.low*100),int(d.tone*100));screen.drawString(buf,10,143,2);
  snprintf(buf,sizeof(buf),"Hits %d    Poly %d/100",d.hits,d.poly);screen.drawString(buf,10,166,2);
  screen.drawFastHLine(10,193,220,0x31e8);
  screen.setTextColor(0x47df);
  if(countdown) snprintf(buf,sizeof(buf),"Ready: %s   %.1fs",names[target],countdown*.01f);
  else if(remaining) snprintf(buf,sizeof(buf),"Test %s   %.1fs",names[target],remaining*.01f);
  else if(d.ticks<=150) strcpy(buf,"Keep quiet ...");
  else if(winner>=0) {
    if(target==Detector::Knock) snprintf(buf,sizeof(buf),"KNOCK: %d hits",d.hits-startHits);
    else snprintf(buf,sizeof(buf),"%s > %s  %d%%",names[target],names[winner],counts[winner]/5);
  } else strcpy(buf,"BOOT: test    +/-: sens");
  screen.drawString(buf,10,205,2);
  sendRows(screen.getPointer(),0,240);
}

void controls() {
  static bool pressed=false;
  static uint32_t changed=0;
  int step=(digitalRead(40)==LOW)-(digitalRead(42)==LOW);
  char c=Serial.available()?Serial.read():0;
  if(step && !pressed && millis()-changed>200){c=step>0?'+':'-';changed=millis();}
  pressed=step!=0;
  static bool boot=false;
  static uint32_t prev=0;
  bool down=digitalRead(0)==LOW;
  if(down && !boot && millis()-prev>250) {
    c='0'+(target+1)%6;
    prev=millis();
  }
  boot=down;
  if(!c || c=='\n' || c=='\r') return;
  if(remaining || countdown || d.ticks<=151){Serial.println("BUSY");return;}
  if(c=='+'||c=='-') d.sensitivity=constrain(d.sensitivity+(c=='+'?1:-1),1,5);
  if(c>='0' && c<='5') {
    target=c-'0';countdown=200;winner=-1;
    memset(counts,0,sizeof counts);
    Serial.printf("PREP expected=%s delay=2s duration=5s\n",names[target]);
  }
}

void loop() {
  static int32_t pcm[160][2];
  static int16_t mono[160];
  size_t bytes=0;
  if(i2s_channel_read(rx,pcm,sizeof pcm,&bytes,100)!=ESP_OK || bytes!=sizeof pcm){Serial.println("MIC READ ERROR");return;}
  if(channel<0) {
    for(int ch=0;ch<2;ch++) for(int i=1;i<160;i++) energy[ch]+=abs((pcm[i][ch]>>16)-(pcm[i-1][ch]>>16));
    static int blocks=0;
    if(++blocks<30) return;
    channel=energy[1]>energy[0];
    if(energy[channel]==0){Serial.println("MIC SILENT");channel=-1;blocks=0;return;}
  }
  for(int i=0;i<160;i++) mono[i]=pcm[i][channel]>>16;
  int hits=d.hits;
  d.push(mono);
  if(d.ticks==152) Serial.printf("READY SoundLab 01 channel=%d floor=%.1f\n",channel,d.floor);
  if(d.hits!=hits) Serial.printf("HIT t=%d count=%d\n",d.ticks,d.hits);
  if(d.label>=Detector::Knock && d.label<=Detector::Music) {last=d.label;until=d.ticks+35;}
  if(countdown) {
    if(!--countdown) {
      remaining=500;startHits=d.hits;
      Serial.printf("START expected=%s duration=5s\n",names[target]);
    }
  } else if(remaining) {
    ++counts[d.label];
    if(!--remaining){
      winner=0;
      for(int i=1;i<7;i++) if(counts[i]>counts[winner]) winner=i;
      Serial.printf("RESULT expected=%s gain=%d hits=%d",names[target],d.sensitivity,d.hits-startHits);
      for(int i=0;i<7;i++) Serial.printf(" %s=%d",names[i],counts[i]);
      Serial.println();
    }
  }
  controls();
  if(d.ticks%10==0) {
    drawLab();
    Serial.printf("t=%d label=%s rms=%.1f floor=%.1f hz=%d low=%.2f tone=%.2f high=%.2f peaks=%d poly=%d gain=%d\n",d.ticks,names[d.label],d.rms,d.floor,d.hz,d.low,d.tone,d.high,int(d.multi),d.poly,d.sensitivity);
  }
}
