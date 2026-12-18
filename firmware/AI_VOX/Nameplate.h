#pragma once
#include "fonts/TankGlyphs.h"
#include "RadioFish.h"
#include "CompanyNames.h"
struct Nameplate {
  const uint16_t* glyphs[RadioFish::nameLen]{};
  int length=0,width=0;
  // Hide token-like local names without dropping the corresponding fish.
  static bool looksEncoded(const char* text) {
    int upper=0,lower=0,digit=0;
    for(const unsigned char* p=(const unsigned char*)text;*p;++p) {
      unsigned char c=*p;
      if(c>='A' && c<='Z') ++upper;
      else if(c>='a' && c<='z') ++lower;
      else if(c>='0' && c<='9') ++digit;
      else if(c!='+' && c!='/' && c!='=' && c!='_' && c!='-') return false;
    }
    return upper+lower+digit>=18 && upper>=3 && lower>=3 && digit>=2;
  }
  bool set(const char* text) {
    length=width=0;
    if(looksEncoded(text)) return false;
    for(const unsigned char* p=(const unsigned char*)text;*p;p++) {
      if(*p<32 || *p>126 || length==RadioFish::nameLen) {length=0;return false;}
      glyphs[length++]=tankGlyphs[*p-32];
    }
    width=length*6;
    return length>0;
  }
  bool assign(const RadioFish::Name& n) {
    if(set(n.text)) return true;
    set(RadioFish::companyName(n.company));
    return false;
  }
};
