#pragma once
#include "RadioFish.h"
#include <atomic>
#include <BLEDevice.h>
#include <host/ble_gap.h>

namespace RadioFish {
// The GAP callback owns the ranking until it publishes Done. The animation
// loop consumes only a complete round and never blocks waiting for packets.
enum State { Idle, Scanning, Done, Failed };
static std::atomic<State> state{Idle};
static Ranking roundData;
static bool initialized=false, scheduled=false, discard=false;
static uint32_t nextScan=0;
static int onGap(struct ble_gap_event* e, void*) {
  if(e->type==BLE_GAP_EVENT_DISC) {
    const auto& r=e->disc;
    roundData.add(r.addr.val,r.addr.type,r.rssi,r.data,r.length_data);
  } else if(e->type==BLE_GAP_EVENT_DISC_COMPLETE) {
    state=e->disc_complete.reason==0 ? Done : Failed;
  }
  return 0;
}
static void clearUntilNextScan(uint32_t now){
  discard=true;scheduled=true;nextScan=now+intervalMs;
}
template<class Apply> void service(uint32_t now,bool enabled,Apply apply) {
  State current=state.load();
  if(current==Done || current==Failed) {
    if(current==Done && !discard) apply(roundData);
    if(current==Failed) Serial.println("BLE scan failed; retaining previous population");
    roundData.clear();state=Idle;
  }
  if(!enabled || state!=Idle || (scheduled && int32_t(now-nextScan)<0)) return;
  scheduled=true;nextScan=now+intervalMs;discard=false;
  if(!initialized) initialized=BLEDevice::init("");
  if(!initialized){state=Failed;return;}
  ble_gap_disc_params params{};
  params.passive=0; // Active scan: accept local names in scan responses.
  params.itvl=128; // 80 ms interval, 60 ms listening window
  params.window=96;
  state=Scanning;
  if(ble_gap_disc(BLE_OWN_ADDR_PUBLIC,scanSeconds*1000,&params,onGap,nullptr)!=0) state=Failed;
}
}
