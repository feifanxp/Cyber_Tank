#pragma once
#include <atomic>
#include <WebSocketsClient.h>
#include <cJSON.h>
#include "TankRoots.h"

namespace TankRemote {
enum Input { Feed=1, Add=2, Lab=4, ShakeStyle=8, Invert=16, Whistle=32, Blow=64, Buttons=128 };
struct Policy { uint8_t themes=15, inputs=255; } policy;
struct Connection {
  char ssid[33], pass[64], host[254], token[65];
  uint16_t port;
} link{};
struct Command { int revision; Policy value; };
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
  do current=(current+1)%4; while (!(policy.themes & (1<<current)));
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
  if(type!=WStype_TEXT || len>512) return;
  auto m=cJSON_ParseWithLength((char*)payload,len);
  const char* op=text(m,"type");
  int rev=number(m,"revision",INT_MAX), themes=number(m,"themes",15), inputs=number(m,"inputs",255);
  if(op && !strcmp(op,"config") && rev>0 && themes>0 && inputs>=0) {
    cloudOnline=true;
    Command cmd{rev,{uint8_t(themes),uint8_t(inputs)}};
    xQueueOverwrite(commands,&cmd);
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
        String ack=String("{\"type\":\"ack\",\"revision\":")+rev+"}";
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
  if(!policy.themes || policy.themes>15) policy=Policy{};
}
void begin() {
  if(!storage.isKey("link") || storage.getBytes("link",&link,sizeof link)!=sizeof link) return;
  wifiEnabled=true;
  strcpy(wifiSsid,link.ssid); strcpy(wifiPass,link.pass);
  startWifiConnect(wifiSsid,wifiPass,false);
  if(!link.port) return;
  commands=xQueueCreate(1,sizeof(Command)); replies=xQueueCreate(1,sizeof(int));
  if(commands && replies) networkStarted=xTaskCreate(network,"tank-wss",14336,nullptr,1,nullptr)==pdPASS;
}
bool provision(cJSON* m) {
  auto device=text(m,"id"), ssid=text(m,"ssid"), pass=text(m,"pass"), host=text(m,"host"), token=text(m,"token");
  int port=number(m,"port",65535);
  Connection c{};
  if(!device || strcmp(device,id) || !ssid || !*ssid || strlen(ssid)>=sizeof c.ssid || !pass ||
     (*pass && strlen(pass)<8) || strlen(pass)>=sizeof c.pass) return false;
  strcpy(c.ssid,ssid); strcpy(c.pass,pass);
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
  Command cmd;
  if(commands && replies && xQueueReceive(commands,&cmd,0)) {
    if(memcmp(&policy,&cmd.value,sizeof policy) && storage.putBytes("policy",&cmd.value,sizeof policy)!=sizeof policy) return;
    policy=cmd.value;
    if(!enabled(Lab)) labMode=false;
    if(!(policy.themes & (1<<tankStyle))) {
      tankStyle=static_cast<TankArt::Style>(next(tankStyle)); markSettingsDirty();
    }
    xQueueOverwrite(replies,&cmd.revision);
  }
}
}
