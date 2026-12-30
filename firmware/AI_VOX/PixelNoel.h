#pragma once
#include "PixelTiles.h"
// Decorations share Pixel Bay's 80 x 80 grid. Draw the sky behind the user's
// bitmap and keep the centre clear for lettering and passing fish.
namespace PixelBay {
inline void winterSky(TFT_eSprite& s,float t) {
  constexpr uint32_t bands[]={0x091336,0x101b42,0x13244f,0x192e5b,0x193963,0x18466e,0x18567a,0x22688c};
  for(int j=0;j<8;j++) s.fillRect(0,j*30,240,30,rgb(bands[j]));
  for(int i=0;i<48;i++) {
    int y=(i*41+i*i*3+int(t*(3+i%5)))%74;
    int x=(i*37+int(3*sinf(t*.7f+i))+80)%80;
    s.fillRect(x*3,y*3,i%4?2:3,i%4?2:3,rgb(i%4?0x719fc8:0xc2efff));
  }
  for(int i=0;i<13;i++) {
    int x=i*7-2, top=51+(i*19)%14;
    for(int j=0;j<73-top;j++) {
      int r=j/4+(j%6)/3;
      s.fillRect((x-r)*3,(top+j)*3,(2*r+1)*3,3,rgb(0x113758));
    }
  }
}
inline void star(TFT_eSprite& s,int x,int y,int color) {
  tile(s,x,y-2,1,5,color); tile(s,x-2,y,5,1,color);
  tile(s,x,y,1,1,6);
}
inline void fairyLights(TFT_eSprite& s,float t) {
  constexpr int bulbs[]={9,7,14,12,5};
  for(int x=0;x<80;x++) {
    int d=x%26-13, y=7-d*d/26;
    tile(s,x,y,1,1,13);
    if(x%5!=2 || x==12 || x==67) continue;
    tile(s,x,y+1,1,1,1);
    int color=bulbs[(x/5)%5];
    tile(s,x,y+2,1,2,color);
    if((int(t*2)+x/5)%4==0) tile(s,x,y+2,1,1,6);
  }
  for(int x:{13,65}) {
    tile(s,x,8,1,6,7);
    star(s,x,15,7);
  }
}
inline void parcel(TFT_eSprite& s,int x,int y,int color,int ribbon) {
  tile(s,x,y,7,6,color); tile(s,x-1,y,9,1,ribbon);
  tile(s,x+3,y-1,1,7,ribbon);
  tile(s,x+1,y-2,2,1,ribbon); tile(s,x+4,y-2,2,1,ribbon);
}
inline void festiveShore(TFT_eSprite& s,float t) {
  // Snow-tipped fir and ornaments.
  tile(s,13,67,3,6,8);
  for(int tier=2;tier>=0;tier--) {
    int top=44+tier*6;
    for(int j=0;j<=9+tier*2;j++) {
      int r=(j*3)/4;
      tile(s,14-r,top+j,2*r+1,1,j==9+tier*2?5:13);
      if(j<9+tier*2) tile(s,14-r,top+j,r+1,1,14);
    }
  }
  for(int i=0;i<12;i++) {
    int row=i/3, x=14+(i%3-1)*(2+row)+row%2;
    tile(s,x,49+row*5+i%3,2,2,(i+int(t*2))%6==0?6:i%2?9:7);
  }
  // Five-point topper with a bright centre.
  tile(s,14,38,1,2,7); tile(s,13,40,3,4,7);
  tile(s,10,41,9,1,7); tile(s,11,42,7,1,7);
  tile(s,12,43,2,2,7); tile(s,15,43,2,2,7); tile(s,14,41,1,2,6);
  parcel(s,21,68,9,7); parcel(s,55,68,11,5); parcel(s,64,66,9,7);
  // Striped candy cane, hooked toward the cabin.
  for(int j=0;j<16;j++) tile(s,70,53+j,3,1,j%4<2?6:9);
  tile(s,68,51,4,3,6); tile(s,64,50,5,3,9); tile(s,62,51,4,3,6);
  tile(s,61,53,3,3,9); tile(s,61,56,3,2,6);
  tile(s,45,51,3,8,10); tile(s,44,50,5,2,6);
  for(int j=0;j<3;j++) {
    int rise=(int(4*t)+j*4)%12;
    tile(s,46+rise/4,48-rise,2,1, rise<6?5:4);
  }
}
inline void snowyRoof(TFT_eSprite& s,float t) {
  tile(s,37,52,6,2,6);
  for(int j=0;j<9;j++) {
    tile(s,36-j,53+j,3,1,6); tile(s,41+j,53+j,3,1,6);
  }
  tile(s,28,62,24,1,5);
  for(int i=0;i<8;i++) tile(s,29+3*i,63,1,1,(int(t*2)+i)%4==0?6:i%2?7:14);
  tile(s,39,57,2,2,7);
}
}
