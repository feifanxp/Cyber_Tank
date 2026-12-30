#pragma once
#include <BLEScan.h>
#include <host/ble_gap.h>
#include <host/ble_gatt.h>
#include "BubbleArt.h"

namespace BubbleK1 {
struct Event { BubbleBay::Reading value; uint32_t at; };
static QueueHandle_t events;
static BubbleBay::Game game;
static std::atomic<int> choices{0}, selected{-1};
static char names[6][24];
static int cursor=0;
static bool forgetBrush=false;
static std::atomic<uint32_t> notifications{0}, frames{0};
// Use a dedicated NimBLE central connection. The Arduino BLEClient also starts
// the tank's phone-provisioning pairing flow for every outgoing connection.
// All discovery state belongs to the NimBLE host task.
static std::atomic<bool> busy{false}, subscribed{false};
static uint16_t conn=BLE_HS_CONN_HANDLE_NONE, first,last,value,endValue,cccd;
static const ble_uuid16_t serviceId=BLE_UUID16_INIT(0xff01);
static void check(int rc,const char *stage) {
  if(!rc) return;
  Serial.printf("K1: %s failed rc=%d\n",stage,rc);
  ble_gap_terminate(conn,BLE_ERR_REM_USER_CONN_TERM);
}
static int written(uint16_t id,const ble_gatt_error *err,ble_gatt_attr*,void*) {
  if(id!=conn) return 0;
  if(err->status) check(err->status,"CCCD");
  else { subscribed=true; Serial.println("K1: FF02 subscribed"); }
  return 0;
}
static int descriptor(uint16_t id,const ble_gatt_error *err,uint16_t handle,const ble_gatt_dsc *d,void*) {
  if(id!=conn) return 0;
  if(!err->status) {
    if(handle==value && ble_uuid_u16(&d->uuid.u)==0x2902) cccd=d->handle;
  } else if(err->status==BLE_HS_EDONE && cccd) {
    const uint8_t enable[]={1,0};
    check(ble_gattc_write_flat(id,cccd,enable,sizeof enable,written,nullptr),"subscribe");
  } else check(err->status,"descriptor");
  return 0;
}
static int characteristic(uint16_t id,const ble_gatt_error *err,const ble_gatt_chr *ch,void*) {
  if(id!=conn) return 0;
  if(!err->status) {
    if(value && ch->def_handle>value && ch->def_handle<=endValue) endValue=ch->def_handle-1;
    if(ble_uuid_u16(&ch->uuid.u)==0xff02 && (ch->properties & BLE_GATT_CHR_PROP_NOTIFY)) value=ch->val_handle;
  } else if(err->status==BLE_HS_EDONE && value && endValue>value) {
    check(ble_gattc_disc_all_dscs(id,value,endValue,descriptor,nullptr),"descriptor start");
  } else check(err->status,"FF02");
  return 0;
}
static int service(uint16_t id,const ble_gatt_error *err,const ble_gatt_svc *svc,void*) {
  if(id!=conn) return 0;
  if(!err->status) { first=svc->start_handle; endValue=last=svc->end_handle; }
  else if(err->status==BLE_HS_EDONE && first) {
    check(ble_gattc_disc_all_chrs(id,first,last,characteristic,nullptr),"FF02 start");
  } else check(err->status,"FF01");
  return 0;
}
static int gap(ble_gap_event *ev,void*) {
  switch(ev->type) {
    case BLE_GAP_EVENT_CONNECT:
      Serial.printf("K1: connect status=%d\n",ev->connect.status);
      if(ev->connect.status) { busy=false; break; }
      conn=ev->connect.conn_handle;
      first=last=value=endValue=cccd=0;
      check(ble_gattc_disc_svc_by_uuid(conn,&serviceId.u,service,nullptr),"FF01 start");
      break;
    case BLE_GAP_EVENT_DISCONNECT:
      Serial.printf("K1: disconnected reason=%d\n",ev->disconnect.reason);
      conn=BLE_HS_CONN_HANDLE_NONE;
      subscribed=false; busy=false;
      break;
    case BLE_GAP_EVENT_NOTIFY_RX: {
      auto &rx=ev->notify_rx;
      if(rx.conn_handle!=conn || rx.attr_handle!=value) break;
      ++notifications;
      uint8_t b[12]; Event e{{},millis()};
      if(OS_MBUF_PKTLEN(rx.om)==sizeof b && os_mbuf_copydata(rx.om,0,sizeof b,b)==0 && BubbleBay::decode(b,sizeof b,e.value)) {
        ++frames; xQueueSend(events,&e,0);
      }
      break;
    }
  }
  return 0;
}
// All blocking GAP/GATT operations run outside the rendering and BLE callback tasks.
static void worker(void*) {
  Preferences prefs;
  bool storage=prefs.begin("bubble-k1",false);
  if(storage && forgetBrush) prefs.remove("brush");
  String bound=storage?prefs.getString("brush",""):String("");
  auto scan=BLEDevice::getScan();
  scan->setActiveScan(true); scan->setInterval(160); scan->setWindow(60);
  String pendingName;
  Serial.printf("K1: ready bound=%d\n",bound.length()!=0);
  for(;;) {
    delay(2000);
    if(subscribed && !bound.length()) {
      bound=pendingName;
      if(storage) prefs.putString("brush",bound);
    }
    if(busy || TankBle::pairingCode.load()) continue;
    auto found=scan->start(3,false);
    if(!found) continue;
    int indices[6],n=0;
    for(int i=0;i<found->getCount() && n<6;i++) {
      auto device=found->getDevice(i);
      String name=device.getName();
      if(!name.startsWith("LFTB01-C-") || name.length()!=13 || (bound.length() && name!=bound)) continue;
      bool suffix=true;
      for(int j=9;j<13;j++) if(!isxdigit(name[j])) suffix=false;
      if(!suffix) continue;
      name.toCharArray(names[n],sizeof names[n]); indices[n++]=i;
    }
    Serial.printf("K1: scan count=%d match=%d\n",found->getCount(),n);
    int index=0;
    if(n>1) {
      selected=-1; choices=n;
      for(int i=0;i<300 && selected.load()<0;i++) delay(100);
      choices=0; index=selected.load();
    }
    if(index<0 || index>=n) { scan->clearResults(); continue; }
    auto device=found->getDevice(indices[index]);
    auto addr=device.getAddress();
    ble_addr_t peer{};
    peer.type=device.getAddressType();
    memcpy(peer.val,addr.getNative(),sizeof peer.val);
    pendingName=device.getName();
    scan->clearResults();
    uint8_t own=0;
    int rc=ble_hs_id_infer_auto(0,&own);
    busy=true;
    if(!rc) rc=ble_gap_connect(own,&peer,6500,nullptr,gap,nullptr);
    if(rc) { busy=false; Serial.printf("K1: connect start failed rc=%d\n",rc); }
  }
}
static void begin() {
  if(!BLEDevice::getInitialized()) { Serial.println("K1: BLE not initialized"); return; }
  forgetBrush=keys[1].stable && keys[2].stable; // hold A+B during startup to change brushes
  events=xQueueCreate(24,sizeof(Event));
  if(!events || xTaskCreate(worker,"K1",6144,nullptr,1,nullptr)!=pdPASS) Serial.println("K1: unavailable");
}
static bool poll() {
  if(!events || !spriteReady) return false;
  Event e;
  while(xQueueReceive(events,&e,0)==pdTRUE) game.sample(e.value,e.at);
  uint32_t now=millis();
  static uint32_t report=0;
  if(now-report>=5000) {
    report=now;
    Serial.printf("K1: notify=%lu valid=%lu seconds=%d raw=%d age=%lu\n",(unsigned long)notifications.load(),(unsigned long)frames.load(),game.seconds,game.pressure,(unsigned long)(now-game.lastSample));
  }
  int n=choices.load();
  if(!game.tick(now) && !n) return false;
  if(n) {
    if(cursor>=n) cursor=0;
    if(keys[1].pressed(now)) cursor=(cursor+1)%n;
    if(keys[2].pressed(now)) selected=cursor;
  }
  static uint32_t lastDraw=0;
  if(now-lastDraw<40) return true;
  lastDraw=now;
  for(int y=0;y<SCREEN_H;y+=mainCanvasRenderHeight) {
    stripRenderActive=mainCanvasRenderHeight<SCREEN_H; stripRenderY=y;
    applyRenderViewport(canvas);
    BubbleBay::Paint<TFT_eSprite> art{canvas};
    if(n) {
      art.sea(now); art.label(60,30,10,'w');
      art.text(5,52,names[cursor],'y'); art.text(5,77,"A:NEXT  B:OK",'t');
    } else art.paint(game,now);
    canvas.resetViewport(); stripRenderActive=false;
    sendRows(canvas.getPointer(),y,min(mainCanvasRenderHeight,SCREEN_H-y));
  }
  return true;
}
}
