#include <cassert>
#include "../firmware/AI_VOX/TankWifi.h"

int main() {
  struct Legacy { char ssid[33], pass[64], host[254], token[65]; uint16_t port; };
  Legacy old{"Home","password","example.org","test",443};
  static_assert(sizeof old == TankWifi::legacySize, "legacy record size changed");
  TankWifi::Connection c{};
  memcpy(&c,&old,sizeof old);
  assert(!strcmp(c.primary.ssid,"Home") && !strcmp(c.primary.pass,"password"));
  assert(c.port==443 && !strcmp(c.host,"example.org") && !strcmp(c.token,"test"));
  assert(!c.hasNext(0));
  assert(!c.set(1,"Home","password"));
  assert(!c.set(1,"",""));
  assert(!c.set(1,"Office","short"));
  assert(!c.set(1,"123456789012345678901234567890123",""));
  assert(c.set(1,"Office","password2"));
  assert(c.hasNext(0) && !c.hasNext(1));
  assert(c.set(2,"Hotspot",""));
  assert(!c.set(3,"Extra",""));
  const char *order[]={"Home","Office","Hotspot"};
  int i=0;
  do { assert(!strcmp(order[i],c.at(i).ssid)); } while(c.hasNext(i++));
  assert(i==3);
}
