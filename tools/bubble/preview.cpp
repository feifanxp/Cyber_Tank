#include "../../firmware/AI_VOX/BubbleArt.h"
struct Screen {
  uint32_t pixels[240*240];
  void fillRect(int x,int y,int w,int h,uint16_t rgb) {
    uint32_t c=0xff000000u|((rgb&31)<<19)|((rgb&2016)<<5)|(rgb>>8&248);
    for(int j=y;j<y+h && j<240;j++) for(int i=x;i<x+w && i<240;i++)
      if(i>=0 && j>=0) pixels[j*240+i]=c;
  }
};
static Screen screen;
static BubbleBay::Game game;
extern "C" void reset() { game=BubbleBay::Game{}; }
extern "C" uint32_t *frame(unsigned now,unsigned seconds,int pressure) {
  if(pressure>=0) game.sample({uint16_t(seconds),uint16_t(pressure)},now);
  game.tick(now);
  BubbleBay::Paint<Screen>{screen}.paint(game,now);
  return screen.pixels;
}
