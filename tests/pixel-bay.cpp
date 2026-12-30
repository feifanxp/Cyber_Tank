#include "../firmware/AI_VOX/PixelBay.h"
#include <cassert>
#include <string>

int main() {
  PixelBay::Shelter s;
  auto blocks=[&](int n,float level){ while(n--) s.tick(level,5); };
  for(int i=0;i<5;i++) { blocks(8,120); blocks(20,5); }
  assert(!s.hiding);
  blocks(60,40); blocks(10,5); blocks(39,40);
  assert(!s.hiding);
  blocks(1,40); assert(s.hiding);
  blocks(80,50); assert(s.hiding);
  blocks(179,5); blocks(1,20); blocks(179,5);
  assert(s.hiding);
  blocks(1,5); assert(!s.hiding);
  PixelBay::Puffer fish;
  fish.advance(false,1);
  const int px=fish.x(), py=fish.y(), heading=fish.direction();
  assert(px!=120 && fish.puff==0);
  fish.advance(true,.15f);
  assert(fish.puff>0 && fish.puff<1);
  fish.advance(true,3);
  assert(fish.puff==1 && fish.x()==px && fish.y()==py);
  fish.advance(false,.6f);
  assert(fish.puff>0 && fish.puff<1);
  fish.advance(true,.35f);
  assert(fish.puff==1 && fish.direction()==heading);
  fish.advance(false,1.2f);
  assert(fish.puff==0 && fish.x()==px && fish.y()==py);
  fish.advance(false,.3f);
  assert(fish.x()!=px);
  using Swim=PixelBay::Swim;
  Swim early,late;
  float x=32,y=40,vx=1,vy=0, x2=170,y2=55,vx2=-1,vy2=0;
  auto low=[](float a,float){return a;};
  auto high=[](float,float b){return b;};
  auto step=[&](bool hide) {
    early.advance(hide,.02f,x,y,vx,vy,20,low);
    late.advance(hide,.02f,x2,y2,vx2,vy2,20,high);
  };
  step(true);
  assert(early.stage==Swim::Entering && late.stage==Swim::Waiting);
  for(int i=0;i<200;i++) step(true);
  assert(early.hidden() && late.hidden() && x==120 && y==205);
  for(int i=0;i<10;i++) step(false);
  assert(early.stage==Swim::Leaving && late.hidden());
  float lastX=x,lastY=y;
  step(true); // noise returns mid-exit: no teleport or extra departure
  assert(early.stage==Swim::Entering && hypotf(x-lastX,y-lastY)<2 && late.hidden());
  for(int i=0;i<100;i++) step(true);
  for(int i=0;i<220;i++) step(false);
  assert(early.stage==Swim::Free && late.stage==Swim::Free);
  assert(x<120 && x2>120 && y<205 && y2<205 && vx<0 && vx2>0);
  assert(hypotf(x-32,y-40)>20 && hypotf(x2-170,y2-55)>20);
  PixelBay::Backdrop b;
  std::string hex(6400,'0'); hex[0]='f';hex[1]='a';hex.back()='5';
  assert(b.decode(hex.c_str()) && b.at(0)==15 && b.at(1)==10 && b.at(6399)==5);
  assert(!b.decode((hex+"a").c_str()));
  assert(!b.decode("ff"));
  hex[400]='g';assert(!b.decode(hex.c_str()));
  assert(b.decode("") && !b.at(0) && !b.at(6399));
}
