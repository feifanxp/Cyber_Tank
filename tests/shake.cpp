#include <cassert>
#include "../firmware/AI_VOX/Shake.h"
int main(){
  Shake s;
  assert(!s.edge(0) && !s.edge(12) && !s.edge(250));
  assert(!s.edge(1100) && !s.edge(1220) && s.edge(1340));
  assert(!s.edge(1600) && !s.edge(2800));
  assert(!s.edge(4500) && !s.edge(4750) && s.edge(5000));
  Shake rollover;
  assert(!rollover.edge(0xffffff00) && !rollover.edge(0xffffff80) && rollover.edge(50));
}
