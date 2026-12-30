#pragma once
#include "PixelBay.h"
#include "PixelNoel.h"
namespace PixelBay {
static Shelter shelter;
static Backdrop backdrop;
inline void scene(TFT_eSprite& s,float t,int preset,bool occupied) {
  const bool noel=preset==TankArt::pixelNoel;
  if(noel) winterSky(s,t);
  else s.fillSprite(0);
  for(int y=0;y<80;y++) for(int x=0;x<80;) {
    int c=backdrop.at(y*80+x), end=x+1;
    while(end<80 && backdrop.at(y*80+end)==c) ++end;
    if(c) tile(s,x,y,end-x,1,c);
    x=end;
  }
  if(noel) fairyLights(s,t);
  for(int x=0;x<80;x++) {
    int y=73+(x/4)%2;
    tile(s,x,y,1,80-y,2);tile(s,x,y,1,1,noel?6:4);
    tile(s,x,y+1+(x*17)%5,1,1,x%4?3:7);
  }
  for(int i=0;i<16;i++) for(int j=0;j<5+i*7%13;j++) {
    int x=(i<8?1:59)+i%8*2+int(sinf(t+i+j*.5f)*2);
    tile(s,x,73-j,2,1,i%2?13:14);
    if(j%4==2) tile(s,x+(j%8==2?2:-1),72-j,1,2,i%2?14:15);
  }
  if(noel) festiveShore(s,t);
  // A tiled roof, gold ridge, round attic window and recessed doorway.
  int roof=(preset==0 || noel)?9:preset==1?11:4;
  tile(s,30,62,20,12,1);tile(s,31,63,18,10,8);
  for(int y=64;y<73;y+=3) tile(s,31,y,18,1,7);
  for(int j=0;j<10;j++) {
    tile(s,37-j,53+j,6+2*j,1,1);
    tile(s,38-j,53+j,4+2*j,1,j==9?10:roof);
    tile(s,38-j,53+j,2,1,7);
    if(j%3==2) tile(s,40-j,53+j,j*2,1,10);
  }
  tile(s,38,56,4,4,1);tile(s,39,57,2,2,5);
  tile(s,35,66,10,8,10);tile(s,36,65,8,9,1);tile(s,37,64,6,2,1);
  if(noel) snowyRoof(s,t);
  if(occupied && int(t*2)%7) {
    tile(s,38,68,1,1,7);tile(s,41,68,1,1,7);
  }
}
// Rows are painted around their centre. + and - select body and shadow.
inline void sprite(TFT_eSprite& s,const char* art,int x,int y,int body,int shade,int dir=1,int wag=0,float scale=1) {
  for(int j=0;*art;j++) {
    for(int k=0;*art && *art!='/';k++) {
      char c=*art++;
      if(c!='.') s.fillRect(x+int(k*dir*2*scale),y+int((j*2+(k<2?wag:0))*scale),scale<.6f?1:2,scale<.6f?1:2,
          rgb(ink[c=='+'?body:c=='-'?shade:c-'0']));
    }
    if(*art) ++art;
  }
}
static Puffer puffer;
inline void drawPuffer(TFT_eSprite& s) {
  const int x=puffer.x(), y=puffer.y(), dir=puffer.direction();
  const float u=puffer.puff*puffer.puff*(3-2*puffer.puff);
  const int rx=5+int(5*u+.5f), ry=4+int(6*u+.5f);
  // Local coordinates are two-pixel cells, facing right.
  auto cell=[&](int a,int b,int c){ s.fillRect(x+2*dir*a,y+2*b,2,2,rgb(ink[c])); };
  int wag=int(1.6f*sinf(9*puffer.cruise));
  for(int k=0;k<3;k++) for(int j=-k;j<=k;j++) cell(-rx-k,j+wag, k==2?8:7);
  for(int j=-ry;j<=ry;j++) {
    int w=int(rx*sqrtf(1.f-float(j*j)/(ry*ry))+.5f);
    if(!w) w=rx/3;
    for(int a=-w;a<=w;a++) {
      int c=j>1?6:7;
      if(j<0 && (a+2*j)%5==0) c=10;
      if(abs(a)==w || abs(j)==ry) c=j>1?7:8;
      cell(a,j,c);
    }
  }
  if(u>.3f) for(int i=0;i<12;i++) {
    float angle=(i+.5f)*.52359878f;
    for(int k=0;k<=int(2*u);k++)
      cell(int(roundf((rx+k)*cosf(angle))),int(roundf((ry+k)*sinf(angle))),8);
  }
  int eye=rx/2;
  for(int a=-1;a<=1;a++) for(int b=-2;b<=0;b++) cell(eye+a,b,6);
  cell(eye+1,-1,1); cell(eye+1,0,1); cell(eye,0,1);
  cell(eye,1,9); cell(eye-1,1,9);
  cell(rx,1,10); cell(rx+1,1,8);
  if(u>.6f) cell(rx,2,10);
  cell(-2,0,8); cell(-3,0,8); cell(-3,1,8);
}
inline void residents(TFT_eSprite& s,float t) {
  for(int x:{12,175}) sprite(s,"...+.../...6.../+++++++/.-+++-./..+-+../.+...+.",x,224,8,9);
  for(int i=0;i<2;i++) {
    int x=42+126*i+int(14*sinf(t+i));
    sprite(s,"+.+.6.6.+.+/+++.1.1.+++/..+++++++../.+-+++++-+./..-------../.+..+.+..+.",x,209+int(sinf(5*t+i)),9,10);
  }
  sprite(s,"...++++.../..++66++../.++++++++./.+61++61+./.++++++++./..-++++-../++-+--+-++/+..+..+..+/.+.+..+.+.",24+int(12*sin(.7*t)),142+int(7*cos(t)),12,11);
  sprite(s,"....+.+../...++++-./..++61++./+++++++.-/++...++../....++.-./...+++--./...66++-./...66++../....+++../..++..+../.+..+.+../.+.++.+../..++++...",186+int(13*cos(.5*t)),122+int(12*sin(t)),7,8);
  int x=149+int(22*sin(.46*t)),y=42+int(14*cos(.8*t));
  sprite(s,"...+++.../.++66+++./.+++++++./+++++++++/++-+++-++/--+---+--",x,y,5,4);
  for(int i=0;i<4;i++) for(int j=0;j<6;j++) s.fillRect(x+i*5+int(2*sin(t*3+j+i)),y+12+j*2,2,2,rgb(ink[j<3?4:3]));
}
inline void fish(TFT_eSprite& s,int x,int y,int dir,int i,float phase,int preset,float scale) {
  constexpr const char* shapes[]={
    "....---..../+..+6++6++./++6++6+6+1+/++6++6+6+++/+..-6--6--./.....--....",
    ".....+..../....+++.../+..++++++./++.++6++1+/++++++++++/+..------./....++..../.....+....",
    "+....----.../++..+++++++./+++66666661+/++..-------./+......--...",
    "....+++.../...+6+6++./+.+++++++1/++++++++++/+.6666666./...-----.."};
  constexpr int hues[]={8,4,12,7,14,11};
  sprite(s,shapes[i%4],x-int(dir*10*scale),y-int(6*scale),hues[(i+preset*2)%6],
         i%2?3:9,dir,int(2.5f*sinf(phase)),scale);
}
}
