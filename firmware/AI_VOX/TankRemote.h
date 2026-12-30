#pragma once
#include <atomic>
#include <WebSocketsClient.h>
#include <cJSON.h>
#include "TankRoots.h"

namespace TankRemote {
enum Input { Feed=1, Add=2, Lab=4, BackStyle=8, Invert=16, Whistle=32, Blow=64, Buttons=128 };
struct Policy { uint8_t themes=31, inputs=255; } policy;
using TankWifi::Connection;
struct Command { int revision; Policy value; char presets[TankArt::Count+1]; PixelBay::Backdrop background; };
Preferences storage;
QueueHandle_t commands, replies;
WebSocketsClient ws;
char id[13];
std::atomic<bool> cloudOnline{false};
bool networkStarted=false;
const char* netStatus() {
  if(!wifiEnabled || !wifiSsid[0]) return "NO WIFI SET";
  if(WiFi.status()!=WL_CONNECTED) return wifiConnectionFailed?"WIFI FAILED":"WIFI CONNECT";
  if(!link.port) return "WIFI ONLY";
  if(!networkStarted) return "WSS TASK ERR";
  if(time(nullptr)<1700000000) return "WIFI OK / NTP";
  return cloudOnline ? "CLOUD ONLINE" : "WIFI OK / WSS";
}
void report() {
  static String previous;
  static uint32_t last=0;
  const char* state=netStatus();
  if(previous==state && millis()-last<10000) return;
  previous=state; last=millis();
  Serial.printf("NET %s | remote=%d wifi=%d heap=%u largest=%u\n",state,link.port!=0,
                int(WiFi.status()),ESP.getFreeHeap(),ESP.getMaxAllocHeap());
}
bool enabled(Input flag) { return policy.inputs & flag; }
uint8_t next(uint8_t current) {
  do current=(current+1)%TankArt::Count; while (!(policy.themes & (1<<current)));
  return current;
}
const char* text(cJSON* obj,const char* key) {
  return cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(obj,key));
}
int number(cJSON* obj,const char* key,int maxValue) {
  auto v=cJSON_GetObjectItemCaseSensitive(obj,key);
  return cJSON_IsNumber(v) && v->valuedouble==v->valueint && v->valueint>=0 && v->valueint<=maxValue ? v->valueint : -1;
}
void event(WStype_t type,uint8_t* payload,size_t len) {
  if(type==WStype_DISCONNECTED) { cloudOnline=false; Serial.println("NET WSS disconnected"); }
  if(type==WStype_CONNECTED) Serial.println("NET WSS connected");
  if(type!=WStype_TEXT || len>7168) return;
  auto m=cJSON_ParseWithLength((char*)payload,len);
  const char* op=text(m,"type");
  int rev=number(m,"revision",INT_MAX), themes=number(m,"themes",31), inputs=number(m,"inputs",255);
  if(op && !strcmp(op,"config") && rev>0 && themes>0 && inputs>=0) {
    static Command cmd;
    cmd.revision=rev;
    cmd.value={uint8_t(themes),uint8_t(inputs)};
    // One character per theme, '-' leaves that theme under local control.
    const char* presets=text(m,"presets");
    if(!presets) presets="-----";
    bool valid=strlen(presets)==TankArt::Count;
    for(int i=0;valid && i<TankArt::Count;i++) {
      int count=i==TankArt::Classic ? BACKGROUND_CYCLE_STYLE_COUNT : TankArt::presetCount(i);
      valid=presets[i]=='-' || (presets[i]>='0' && presets[i]<'0'+count);
    }
    if(valid && cmd.background.decode(text(m,"background"))) {
      strcpy(cmd.presets,presets);
      cloudOnline=true;
      xQueueOverwrite(commands,&cmd);
    }
  }
  cJSON_Delete(m);
}
// TLS handshakes and reconnects must not stall audio or drawing.
void network(void*) {
  ws.beginSslWithCA(link.host,link.port,"/device/ws",ROOTS,"");
  ws.setExtraHeaders((String("Authorization: Bearer ")+link.token).c_str());
  ws.onEvent(event);
  ws.setReconnectInterval(8000);
  ws.enableHeartbeat(20000,10000,2);
  for(;;) {
    if(WiFi.status()==WL_CONNECTED && time(nullptr)>1700000000) {
      ws.loop();
      int rev;
      if(ws.isConnected() && xQueueReceive(replies,&rev,0)) {
        String ack=String("{\"type\":\"ack\",\"presetSupport\":true,\"revision\":")+rev+"}";
        if(!ws.sendTXT(ack)) ws.disconnect();
      }
    } else if(ws.isConnected()) ws.disconnect();
    delay(15);
  }
}
void initStorage() {
  snprintf(id,sizeof id,"%012llx",ESP.getEfuseMac() & 0xffffffffffffULL);
  if(!storage.begin("tank-web",false)) return;
  if(storage.isKey("policy") && storage.getBytes("policy",&policy,sizeof policy)!=sizeof policy) policy=Policy{};
  auto& bg=PixelBay::backdrop;
  if(storage.isKey("bay") && storage.getBytes("bay",&bg,sizeof bg)!=sizeof bg) bg={};
  if(!policy.themes || policy.themes>31) policy=Policy{};
}
void begin() {
  if(!storage.isKey("link")) return;
  const size_t size=storage.getBytesLength("link");
  if((size!=TankWifi::legacySize && size!=sizeof link) || storage.getBytes("link",&link,size)!=size) return;
  wifiEnabled=true;
  strcpy(wifiSsid,link.primary.ssid); strcpy(wifiPass,link.primary.pass);
  startWifiConnect(wifiSsid,wifiPass,false);
  if(!link.port) return;
  commands=xQueueCreate(1,sizeof(Command)); replies=xQueueCreate(1,sizeof(int));
  if(commands && replies) networkStarted=xTaskCreate(network,"tank-wss",14336,nullptr,1,nullptr)==pdPASS;
}
bool provision(cJSON* m) {
  auto device=text(m,"id"), host=text(m,"host"), token=text(m,"token");
  int port=number(m,"port",65535);
  Connection c{};
  if(!device || strcmp(device,id)) return false;
  auto networks=cJSON_GetObjectItemCaseSensitive(m,"networks");
  if(networks) {
    int count=cJSON_GetArraySize(networks);
    if(!cJSON_IsArray(networks) || count<1 || count>Connection::capacity) return false;
    for(int i=0;i<count;i++) {
      auto entry=cJSON_GetArrayItem(networks,i);
      if(!c.set(i,text(entry,"ssid"),text(entry,"pass"))) return false;
    }
  } else if(!c.set(0,text(m,"ssid"),text(m,"pass"))) return false;
  // A network change never removes an existing server binding.
  if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(m,"wifiOnly"))) {
    if(storage.isKey("link")) {
      strcpy(c.host,link.host); strcpy(c.token,link.token); c.port=link.port;
    }
  } else {
    if(!host || !*host || strlen(host)>=sizeof c.host ||
     strspn(host,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")!=strlen(host) || port<1 ||
     !token || strlen(token)!=64 || strspn(token,"0123456789abcdef")!=64) return false;
    strcpy(c.host,host); strcpy(c.token,token); c.port=port;
  }
  return storage.putBytes("link",&c,sizeof c)==sizeof c;
}
void poll() {
  static Command cmd;
  if(commands && replies && xQueueReceive(commands,&cmd,0)) {
    auto& bg=PixelBay::backdrop;
    if(memcmp(&bg,&cmd.background,sizeof bg) && storage.putBytes("bay",&cmd.background,sizeof bg)!=sizeof bg) return;
    bg=cmd.background;
    if(memcmp(&policy,&cmd.value,sizeof policy) && storage.putBytes("policy",&cmd.value,sizeof policy)!=sizeof policy) return;
    policy=cmd.value;
    if(!enabled(Lab)) labMode=false;
    if(!(policy.themes & (1<<tankStyle))) {
      tankStyle=static_cast<TankArt::Style>(next(tankStyle)); markSettingsDirty();
    }
    // Reconnects can replay the same revision after a button or blow gesture.
    static int lastRevision=0;
    if(lastRevision!=cmd.revision) {
      for(int i=0;i<TankArt::Count;i++) {
        if(cmd.presets[i]=='-' || !(policy.themes & (1<<i))) continue;
        int preset=cmd.presets[i]-'0';
        if(i==TankArt::Classic) {
          int delta=preset-backgroundCycleIndex(backgroundStyle);
          if(delta) cycleBackgroundStyle(delta);
        } else if(tankPreset[i]!=preset) {
          tankPreset[i]=preset;
          markSettingsDirty();
        }
      }
      lastRevision=cmd.revision;
    }
    xQueueOverwrite(replies,&cmd.revision);
  }
}
}
