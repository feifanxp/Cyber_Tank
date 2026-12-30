#pragma once

namespace TankArt {
enum Style : uint8_t { Classic, Matrix, Tropical, Abyss, Pixel, Count };
constexpr int presets = 3;
constexpr int pixelNoel = presets;
constexpr int presetCount(int style) { return style==Pixel ? presets+1 : presets; }
struct Palette { uint32_t top, bottom, plant, bright, a, b, c; };
constexpr Palette colors[][presets] = {
  {{0x081735,0x030916,0x14796f,0x28ffc1,0xff5569,0x4becff,0xffcc50},
   {0x320e44,0x0d041f,0x702d98,0xff53cc,0x3cffff,0xff8932,0xce90ff},
   {0x062b25,0x020e0e,0x287053,0x86ff79,0xd4ff79,0x4dffce,0xffb03d}},
  {{0x41c7c7,0x032e46,0x126256,0x8dc849,0xff8326,0x55e6ef,0xffdf55},
   {0xffb879,0x382458,0x593858,0xe2756b,0xff6042,0x70eddd,0xffcf48},
   {0x468fdf,0x081637,0x174277,0x46aaae,0xffb038,0xa0e6ff,0xec6697}},
  {{0x071637,0x020313,0x143c70,0x5be5ff,0x68eaff,0xb889ff,0x5d94ff},
   {0x230e3b,0x090218,0x622676,0xff9beb,0xff70ba,0xb591ff,0xffc7b0},
   {0x03282f,0x010b14,0x125559,0x9ffff2,0x40ffca,0x6bbaff,0xb0ff7b}}
};
inline uint16_t rgb(uint32_t c) { return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31); }
inline uint32_t mix(uint32_t a,uint32_t b,int k) {
  const uint32_t rb=0xff00ff, g=0xff00;
  return ((((a&rb)*(256-k)+(b&rb)*k)>>8)&rb) | ((((a&g)*(256-k)+(b&g)*k)>>8)&g);
}
inline uint32_t tone(const Palette& p,int i) { return i%3==0?p.a:i%3==1?p.b:p.c; }
inline void dot(TFT_eSprite& s,int x,int y,uint32_t c) { s.fillRect(x,y,3,3,rgb(c)); }
inline void water(TFT_eSprite& s,Style style,const Palette& p,float t) {
  if (style==Matrix) {
    s.fillRect(0,0,240,240,0);
    for(int y=0;y<240;y+=4) {
      uint32_t c=mix(p.top,p.bottom,y);
      for(int x=0;x<240;x+=4) dot(s,x,y,y<214+(x/16*7)%12?c:mix(p.bottom,p.c,40+(x*13+y*23)%135));
    }
    for(int i=0;i<11;i++) for(int j=0;j<6+(i*11)%16;j++) {
      int x=4*(1+(i*17)%58+int(1.7f*sinf(t+i+j*.41f)));
      dot(s,x,216-j*4,j%3?p.plant:p.bright);
    }
    return;
  }
  for(int y=0;y<240;y++) {
    uint32_t c=mix(p.top,p.bottom,y);
    s.drawFastHLine(0,y,240,rgb(c));
    if(style==Tropical && y<170) for(int i=0;i<5;i++) {
      int x=22+63*i-y/2+int(6*sinf(t*.45f+i));
      s.drawFastHLine(x,y,8+i*3,rgb(mix(c,0xffffd9,(170-y)/5)));
    }
  }
  if(style==Abyss) {
    for(int i=0;i<145;i++) {
      int y=239-(i*83+int(t*(2+i%6)))%240;
      s.drawPixel((i*137+i*i)%241,y,rgb(mix(p.bottom,p.bright,30+i%96)));
    }
    return;
  }
  for(int i=0;i<34;i++) {
    int x=(i%2?206:0)+(i*19)%37, h=28+(i*47)%138;
    int lean=int(14*sinf(t*.8f+i*.29f))+((i%2)?-14:14);
    uint16_t c=rgb(mix(p.plant,p.bright,(i*71)%212));
    s.fillTriangle(x,222,x+lean/2-6,222-h/2,x+lean,222-h,c);
    s.fillTriangle(x,222,x+lean/2+5,222-h/2,x+lean,222-h,c);
  }
  s.fillRect(0,219,240,21,rgb(p.bottom));
  for(int i=0;i<103;i++) {
    int x=i*71%241,y=216+i*13%26,w=3+i*11%8;
    s.fillEllipse(x,y,w,w/2+1,rgb(mix(p.bottom,0xf4cc8f,25+i*37%138)));
  }
}
inline void swimmer(TFT_eSprite& s,Style style,const Palette& p,int x,int y,int dir,int i,float phase) {
  uint32_t c=tone(p,i);
  int wag=int(3*sinf(phase));
  if(style==Matrix) {
    const uint8_t rows[]={0x8c,0x5e,0x3f,0x5e,0x8c};
    for(int j=0;j<5;j++) for(int k=0;k<8;k++) if(rows[j]&(128>>k))
      dot(s,(x/4+dir*(k-4))*4,(y/4+j-2+(k<2?wag/2:0))*4,
          j==1&&k==6?0xffffff:j>=3?mix(c,p.bottom,85):c);
  } else if(style==Tropical) {
    int w=9+(i*7)%8,h=i%3==1?4:w*2/3;
    int tail=x-dir*(w+7);
    s.fillTriangle(x-dir*(w-3),y,tail,y-h+wag,tail,y+h+wag,rgb(c));
    s.fillTriangle(x-dir*w,y,x-dir*w/2,y-h-3,x+dir*3,y,rgb(mix(c,p.bottom,74)));
    s.fillEllipse(x,y,w,h,rgb(c));
    if(i%3==1) s.drawFastHLine(x-w,y,2*w,rgb(0xe4ffff));
    else for(int j=-1;j<=0;j++) {
      int a=x+dir*(j*w/2+1);
      s.fillTriangle(a-2,y-h+1,a+2,y-h+1,a-dir*2,y+h-1,rgb(0xfff5dc));
    }
    s.fillCircle(x+dir*(w-4),y-1,2,rgb(0x102034));
    s.drawPixel(x+dir*(w-4),y-2,0xffff);
  } else {
    // Small lanternfish behind the bells.
    s.drawLine(x-dir*8,y+wag,x,y,rgb(p.plant));
    s.fillEllipse(x,y,4,2,rgb(mix(p.bottom,c,98)));
    s.drawPixel(x+dir*3,y-1,rgb(c));
  }
}
inline void medusa(TFT_eSprite& s,const Palette& p,float t,int i) {
  float phase=t*1.65f+i*2, pulse=sinf(phase);
  int x=(i==0?76:i==1?173:181)+int(15*sinf(.39f*t+i*3));
  int y=(i==0?88:i==1?147:44)+int(14*cosf(.51f*t+i)+4*pulse);
  int w=int((i==0?37:i==1?23:14)*(1+.12f*pulse)),h=int(w*(.76f-.19f*pulse));
  uint32_t c=tone(p,i);
  for(int j=-4;j<=4;j++) {
    int a=x+j*w/6,b=y;
    for(int k=1;k<=18;k++) {
      int u=x+j*w/6+int(k*.47f*sinf(phase-k*.44f+j*.52f));
      int v=y+k*(w*(9+(j*j)%5))/90;
      s.drawLine(a,b,u,v,rgb(mix(p.bottom,c,186-k*9)));a=u;b=v;
    }
  }
  for(int a=-w;a<=w;a++) {
    int height=int(h*sqrtf(1-float(a*a)/(w*w)));
    int edge=y-height;
    s.drawFastVLine(x+a,edge-4,4,rgb(mix(p.bottom,c,38)));
    s.drawFastVLine(x+a,edge-1,3,rgb(mix(p.bottom,c,117)));
    s.drawPixel(x+a,edge,rgb(c));
    for(int j=1;j<height;j++) if(((a+53)*157+j*71+j*j*17+a*j)%31<11)
      s.drawPixel(x+a,edge+j,rgb(mix(p.bottom,c,244-164*j/height)));
  }
  s.drawEllipse(x,y,w,w/7,rgb(c));
  s.drawEllipse(x,y-1,w-2,w/7,rgb(mix(p.bottom,c,115)));
}
} // namespace TankArt
