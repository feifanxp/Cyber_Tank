#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace TankWifi {
struct Profile {
  char ssid[33], pass[64];
};
// Keep the old single-network blob as an exact prefix. Store the entire
// replacement (including the binding) in one NVS write.
struct Connection {
  Profile primary;
  char host[254], token[65];
  uint16_t port;
  Profile backups[2];

  static constexpr int capacity=3;
  const Profile& at(int i) const { return i ? backups[i-1] : primary; }
  bool set(int i, const char* ssid, const char* pass) {
    if(i<0 || i>=capacity || !ssid || !*ssid || strlen(ssid)>=sizeof primary.ssid ||
       !pass || (*pass && strlen(pass)<8) || strlen(pass)>=sizeof primary.pass) return false;
    for(int j=0;j<i;j++) if(!strcmp(at(j).ssid,ssid)) return false;
    Profile& p=i ? backups[i-1] : primary;
    strcpy(p.ssid,ssid); strcpy(p.pass,pass);
    return true;
  }
  bool hasNext(int i) const { return i+1<capacity && at(i+1).ssid[0]; }
};
constexpr size_t legacySize=offsetof(Connection,backups);
static_assert(legacySize==418,"Unexpected NVS layout");
}
