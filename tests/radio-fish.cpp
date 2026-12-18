#include "../firmware/AI_VOX/RadioFish.h"
#include "../firmware/AI_VOX/Nameplate.h"
#include <cassert>
#include <algorithm>
#include <vector>
int main(){
  using namespace RadioFish;
  for(const char* sample:{"ihealth.bpm.bpx1","Apple Watch","M2","NGN8P"}) {
    uint8_t packet[31]={};size_t n=strlen(sample);assert(n<=nameLen);
    packet[0]=n+1;packet[1]=9;memcpy(packet+2,sample,n);
    Name name;name.read(packet,n+2);assert(name.complete && !strcmp(name.text,sample));
    Nameplate label;assert(label.set(name.text) && label.width<=174);
  }
  Nameplate plate;
  assert(!plate.set("AbC98dEFghIJKlmn5pQrST"));
  assert(plate.set("Studio Monitor 2026"));
  assert(!plate.set("费凡的 Apple Watch"));
  Ranking r;
  uint8_t addr[6]={};
  r.add(addr,0,127); assert(!r.count);
  r.add(addr,0,-80);r.add(addr,0,-50);r.add(addr,0,-60);
  assert(r.count==1 && r.entries[0].rssi==-50);
  r.clear();
  uint8_t shortName[]={2,1,6,3,8,'A','B'};
  uint8_t fullName[]={4,9,'A','B','C'};
  uint8_t broken[]={9,9,'Z'};
  r.add(addr,0,-80,shortName,sizeof shortName);
  assert(!strcmp(r.entries[0].name.text,"AB"));
  r.add(addr,0,-90,fullName,sizeof fullName);
  assert(!strcmp(r.entries[0].name.text,"ABC") && r.entries[0].rssi==-80);
  addr[0]=1;r.add(addr,0,-50,broken,sizeof broken);
  assert(!r.entries[0].name.text[0]);
  addr[0]=0;r.add(addr,0,-40);
  assert(!strcmp(r.entries[0].name.text,"ABC"));
  r.clear();
  uint8_t apple[]={3,255,76,0},ms[]={3,255,6,0},bad[]={2,255,76};
  r.add(addr,0,-50,bad,sizeof bad);assert(r.entries[0].name.company==unknown);
  r.add(addr,0,-70,apple,sizeof apple);assert(!plate.assign(r.entries[0].name) && plate.width==30);
  r.add(addr,0,-80,fullName,sizeof fullName);assert(plate.assign(r.entries[0].name) && plate.width==18);
  for(int i=1;i<60;i++){addr[0]=i;r.add(addr,0,-20-i,i<36?apple:ms,4);}
  SchoolColors c(r);assert(c.groups[0].devices==36 && c.groups[1].devices==24);
  assert(c.color(r.seen[0])==c.color(r.seen[1]) && c.color(r.seen[0])!=c.color(r.seen[59]));
  assert(!strcmp(companyName(6),"Microsoft") && !*companyName(unknown));
  r.clear();
  uint8_t bp[]={17,9,'i','H','e','a','l','t','h','.','b','p','m','.','b','p','x','1'};
  for(int i=0;i<3;i++) {addr[0]=i%2;r.add(addr,0,-80,bp,sizeof bp);bp[3]='h';}
  SchoolColors brands(r);
  assert(brands.iHealthCount==2 && brands.groups[0].id==iHealthGroup);
  assert(brands.color(r.entries[0])==brands.color(r.entries[1]));
  assert(plate.assign(r.entries[0].name) && plate.width==96);
  r.add(addr,0,-90,apple,sizeof apple);
  assert(r.entries[0].name.groupId()==76 && SchoolColors(r).iHealthCount==1);
  Name other;strcpy(other.text,"ihealth.");assert(other.groupId()==unknown);
  strcpy(other.text,"ihealthXbpm");assert(other.groupId()==unknown);
  r.clear();
  int best[200];std::fill_n(best,200,-128);
  for(int n=0;n<2000;n++){
    int id=n*37%200, db=-104+(n*71%79);
    addr[0]=id;
    r.add(addr,0,db);
    best[id]=std::max(best[id],db);
  }
  assert(r.count==limit);
  std::sort(best,best+200);
  for(int i=0;i<limit;i++) {
    assert(r.entries[i].rssi==best[199-i]);
    for(int j=0;j<i;j++)assert(r.entries[j].address[0]!=r.entries[i].address[0]);
  }
  for(int i=-127;i<20;i++) assert(sizeFor(i)<=sizeFor(i+1));
  r.clear();assert(!r.count);
}
