#pragma once
namespace PixelBay {
using TankArt::rgb;
// Same indexed palette as the browser preview.
constexpr uint32_t ink[]={0,0x10152e,0x223764,0x3466a4,0x48b8da,0xa2f7ef,0xfff5d6,0xffd25e,
  0xf58a45,0xe44958,0x923961,0x995adb,0xf69bd6,0x15766e,0x39cd88,0x9beb60};
inline void tile(TFT_eSprite& s,int x,int y,int w,int h,int color) {
  s.fillRect(x*3,y*3,w*3,h*3,rgb(ink[color]));
}
}
