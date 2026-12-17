#include "../firmware/AI_VOX/SoundActions.h"
#include <cassert>
int main(){
  SoundActions a;
  Detector d;
  d.ticks=200;
  auto run=[&](Detector::Label label,int frames) {
    int events=0;
    for(int i=0;i<frames;i++) {
      d.ticks+=2;d.label=label;d.wind=label==Detector::Blow;d.pure=label==Detector::Whistle;
      auto e=a.tick(d);
      if(e!=SoundActions::None) {
        assert(e==(d.wind?SoundActions::Theme:SoundActions::AddFish));++events;
      }
    }
    return events;
  };
  assert(run(Detector::Blow,100)==0);
  assert(run(Detector::Blow,1)==1);
  assert(run(Detector::Blow,250)==0);
  run(Detector::Quiet,25);
  for(int i=0;i<10;i++) { assert(!run(Detector::Blow,60));assert(!run(Detector::Voice,5)); }
  assert(run(Detector::Whistle,70)==1);
  run(Detector::Quiet,10);
  assert(!run(Detector::Whistle,10));
  run(Detector::Quiet,25);
  assert(run(Detector::Whistle,50)==1);
}
