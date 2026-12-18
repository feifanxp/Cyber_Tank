#include "../firmware/AI_VOX/SoundActions.h"
#include <cassert>
int main(){
  SoundActions a;
  Detector d;d.ticks=200;
  auto frame=[&](Detector::Label label,bool wind,bool whistle=false){
    d.ticks+=2;d.label=label;d.wind=wind?12:0;d.pure=whistle?9:0;return a.tick(d);
  };
  // Fewer than 2 seconds of wind never changes theme.
  for(int i=0;i<100;i++) assert(frame(Detector::Blow,true)==SoundActions::None);
  // Short VOICE classification gaps do not discard confirmed wind evidence.
  for(int i=0;i<3;i++) assert(frame(Detector::Voice,false)==SoundActions::None);
  assert(frame(Detector::Blow,true)==SoundActions::Color);
  // A continuous blow is one gesture, not repeated theme cycling.
  for(int i=0;i<180;i++) assert(frame(Detector::Blow,true)==SoundActions::None);
  for(int round=0;round<12;round++) {
  for(int i=0;i<35;i++) {
    d.ticks+=2;d.label=Detector::Quiet;d.wind=(i%7==0);d.pure=(i%9==0);
    assert(a.tick(d)==SoundActions::None);
  }
  // Raw spectral noise must not leave the event permanently latched.
  for(int i=0;i<100;i++) assert(frame(Detector::Blow,true)==SoundActions::None);
  assert(frame(Detector::Blow,true)==SoundActions::Color);
  }
  // Whistle adds only once until the signal is released.
  SoundActions w; d.ticks=200;d.label=Detector::Quiet;d.wind=d.pure=0;w.tick(d);
  d.ticks+=2;d.label=Detector::Whistle;d.pure=10;
  assert(w.tick(d)==SoundActions::AddFish);
  for(int i=0;i<100;i++){d.ticks+=2;d.label=Detector::Whistle;d.pure=10;assert(w.tick(d)==SoundActions::None);}
}
