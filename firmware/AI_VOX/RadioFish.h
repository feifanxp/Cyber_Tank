#pragma once
#include <stdint.h>
#include <string.h>

namespace RadioFish {
constexpr int limit=36; // configurable maximum ASCII population
static_assert(limit>=1 && limit<=100, "BLE fish limit must be 1..100");
constexpr uint32_t intervalMs=20000;
constexpr uint32_t scanSeconds=5;
constexpr int top=limit<5?limit:5;
constexpr int nameLen=29;
constexpr uint16_t unknown=0xffff;
constexpr uint32_t iHealthGroup=0x10000; // local group outside the 16-bit SIG range
struct Name {
  uint16_t company=unknown;
  char text[nameLen+1]{};
  bool complete=false;
  uint32_t groupId() const {
    if(company!=unknown) return company;
    constexpr char prefix[]="ihealth.";
    for(unsigned i=0;i<sizeof(prefix)-1;i++) {
      char c=text[i];
      if(c>='A' && c<='Z') c+='a'-'A';
      if(c!=prefix[i]) return unknown;
    }
    return text[sizeof(prefix)-1] ? iHealthGroup : unknown;
  }
  void read(const uint8_t* data,int bytes) {
    // AD structures: length (including type), type, value.
    for(int i=0;data && i<bytes;) {
      int n=data[i++];
      if(!n || n>bytes-i) break;
      uint8_t kind=data[i];
      if(kind==0xff && n>=3 && company==unknown) company=data[i+1] | (uint16_t(data[i+2])<<8);
      if((kind==0x09 || kind==0x08) && !complete) {
        char tmp[nameLen+1]={};int len=0;
        for(int j=1;j<n && len<nameLen;j++) {
          uint8_t c=data[i+j];
          if(!c) break;
          if(c<32 || c==127) {len=0;break;}
          if(c==' ' && !len) continue;
          tmp[len++]=char(c);
        }
        while(len && tmp[len-1]==' ') tmp[--len]=0;
        if(len && (kind==0x09 || !text[0])) {
          memcpy(text,tmp,sizeof text);complete=kind==0x09;
        }
      }
      i+=n;
    }
  }
};
// Keep packet metadata even for addresses outside the current display cut.
struct Ranking {
  struct Entry { uint8_t address[6],type; int8_t rssi; Name name; } entries[limit]{};
  static constexpr int capacity=512;
  Entry seen[capacity]{};
  int count=0,total=0;
  bool overflow=false;
  void add(const uint8_t* addr,uint8_t type,int rssi,const uint8_t* data=nullptr,int bytes=0) {
    if(rssi < -127 || rssi > 20) return;
    int j=0;
    while(j<total && (seen[j].type!=type || memcmp(seen[j].address,addr,6))) ++j;
    int i=0;
    while(i<count && (entries[i].type!=type || memcmp(entries[i].address,addr,6))) ++i;
    Entry item{};
    if(j<total) item=seen[j];
    else if(i<count) item=entries[i];
    else {memcpy(item.address,addr,6);item.type=type;item.rssi=rssi;}
    item.name.read(data,bytes);
    if(rssi>item.rssi) item.rssi=rssi;
    if(j<capacity) {seen[j]=item;if(j==total) ++total;}
    else overflow=true;
    if(i==count) {
      if(count<limit) ++count;
      else if(item.rssi<=entries[limit-1].rssi) return;
      else i=limit-1;
    }
    while(i && entries[i-1].rssi<item.rssi) {entries[i]=entries[i-1]; --i;}
    entries[i]=item;
  }
  void clear(){count=total=0;overflow=false;}
};
struct SchoolColors {
  int iHealthCount=0;
  struct Group {uint32_t id=unknown; int devices=0; int slot=0;} groups[3];
  explicit SchoolColors(const Ranking& r) {
    for(int i=0;i<r.total;i++) {
      Group g;g.id=r.seen[i].name.groupId();
      if(g.id==iHealthGroup) ++iHealthCount;
      if(g.id==unknown) continue;
      int j=0;
      while(j<i && r.seen[j].name.groupId()!=g.id) ++j;
      if(j<i) continue;
      for(;j<r.total;j++) if(r.seen[j].name.groupId()==g.id) ++g.devices;
      if(g.devices<2) continue;
      for(auto& a:groups) if(g.devices>a.devices || (g.devices==a.devices && g.id<a.id)) {
        Group old=a;a=g;g=old;
      }
    }
    // Allocate in ID order so swapping popularity ranks never swaps colors.
    unsigned used=0;
    for(auto& a:groups) a.slot=-1;
    for(int k=0;k<3;k++) {
      Group* next=nullptr;
      for(auto& a:groups) if(a.slot<0 && a.id!=unknown && (!next || a.id<next->id)) next=&a;
      if(!next) break;
      int slot=(next->id ^ (next->id>>8))%6;
      while(used & (1u<<slot)) slot=(slot+1)%6;
      used|=1u<<slot;next->slot=slot;
    }
  }
  uint16_t color(const Ranking::Entry& e) const {
    constexpr uint16_t mainColors[]={0x07ff,0xfd20,0xaf45,0xf99f,0xff60,0x74ff};
    constexpr uint16_t mixed[]={0xffff,0xfbd0,0xbbff,0x97f5,0xfeb6,0xb6ff};
    for(const auto& g:groups) if(g.slot>=0 && g.id==e.name.groupId()) return mainColors[g.slot];
    uint32_t h=e.type;
    for(auto b:e.address) h=h*31+b;
    return mixed[h%6];
  }
};
inline int sizeFor(int rssi) {
  return rssi>=-45?5:rssi>=-55?4:rssi>=-65?3:rssi>=-75?2:rssi>=-85?1:0;
}
}
