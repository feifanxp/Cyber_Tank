#pragma once
#include <BLEServer.h>
#include <BLESecurity.h>
#include <atomic>

namespace TankBle {
constexpr char serviceId[]="f29c0001-6148-42a7-a3a1-4f6b6274b630";
constexpr char statusId[] ="f29c0002-6148-42a7-a3a1-4f6b6274b630";
constexpr char writeId[]  ="f29c0003-6148-42a7-a3a1-4f6b6274b630";
BLECharacteristic *status;
std::atomic<bool> saved{false};
std::atomic<uint32_t> pairingCode{0};
std::atomic<bool> pending{false};
String name;
// One central, one bounded transaction. A new START discards partial writes.
struct Receiver : BLECharacteristicCallbacks, BLEServerCallbacks {
  char json[1025]{};
  size_t used=0;
  bool active=false;
  void clear() { memset(json,0,sizeof json); used=0; active=false; }
  void onConnect(BLEServer*) override {
    const uint32_t pin=100000+esp_random()%900000;
    BLESecurity::setPassKey(true,pin);
    pairingCode=pin;
  }
  void onRead(BLECharacteristic *ch) override {
    pairingCode=0;
    if(awaitingResult && !pending) ch->setValue(String(saved?"SAVED":"ERROR"));
  }
  bool awaitingResult=false;
  void onDisconnect(BLEServer*) override {
    pairingCode=0;
    awaitingResult=false;
    clear();
    if(!saved) status->setValue(String(TankRemote::id));
  }
  void onWrite(BLECharacteristic *ch) override {
    if(saved || pending) return;
    String packet=ch->getValue();
    if(packet=="START") {
      clear(); awaitingResult=false; active=true; status->setValue(String("READY")); return;
    }
    if(active && packet.length()>1 && packet[0]=='+' && used+packet.length()-1<sizeof json) {
      memcpy(json+used,packet.c_str()+1,packet.length()-1);
      used+=packet.length()-1;
      return;
    }
    if(active && packet=="END") {
      // Let the main loop parse and commit; keep the NimBLE callback short.
      status->setValue(String("BUSY"));
      memcpy(message,json,used+1);
      awaitingResult=true;
      pending=true;
    } else status->setValue(String("ERROR"));
    clear();
  }
  char message[1025]{};
} receiver;
void display(const String &name, uint32_t code) {
  if(g_panel) ESP_ERROR_CHECK(esp_lcd_panel_mirror(g_panel,!displayFlip180,displayFlip180));
  for(int y=0;y<SCREEN_H;y+=mainCanvasRenderHeight) {
    stripRenderActive=mainCanvasRenderHeight<SCREEN_H; stripRenderY=y;
    applyRenderViewport(canvas);
    canvas.setRotation(2);
    canvas.fillSprite(0x0927); canvas.setTextSize(1); canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(0x47df); canvas.drawCentreString("BLUETOOTH SETUP",120,22,2);
    canvas.setTextColor(TFT_WHITE); canvas.drawCentreString(name,120,57,4);
    canvas.drawCentreString("PAIRING CODE",120,101,2);
    canvas.setTextColor(0x47df); canvas.drawCentreString(String(code),120,126,4);
    canvas.setTextColor(TFT_WHITE); canvas.drawCentreString("Enter on your phone or PC",120,192,2);
    canvas.setRotation(0); canvas.resetViewport(); stripRenderActive=false;
    sendRows(canvas.getPointer(),y,min(mainCanvasRenderHeight,SCREEN_H-y));
  }
}
void begin() {
  name=String("CyberTank-")+String(TankRemote::id).substring(0,4);
  if(!BLEDevice::init(name.c_str())) { Serial.println("BLE init failed"); return; }
  BLESecurity::setCapability(ESP_IO_CAP_OUT);
  BLESecurity::setAuthenticationMode(false,true,true);
  auto server=BLEDevice::createServer();
  server->setCallbacks(&receiver);
  server->advertiseOnDisconnect(true);
  auto service=server->createService(serviceId);
  using C=BLECharacteristic;
  status=service->createCharacteristic(statusId,C::PROPERTY_READ|C::PROPERTY_READ_ENC|C::PROPERTY_READ_AUTHEN);
  status->setValue(String(TankRemote::id));
  status->setCallbacks(&receiver);
  auto input=service->createCharacteristic(writeId,C::PROPERTY_WRITE|C::PROPERTY_WRITE_ENC|C::PROPERTY_WRITE_AUTHEN);
  input->setCallbacks(&receiver);
  service->start();
  auto adv=BLEDevice::getAdvertising();
  adv->addServiceUUID(serviceId);
  adv->setScanResponse(true);
  if(!adv->start()) Serial.println("BLE advertising failed");
  else Serial.printf("BLE advertising: %s\n",name.c_str());
}
// Called even in sound lab. Only pause drawing during OS pairing.
bool poll() {
  static uint32_t lastPin=0, restartAt=0, shownAt=0;
  if(pending) {
    auto m=cJSON_ParseWithOpts(receiver.message,nullptr,true);
    const bool ok=m && TankRemote::provision(m);
    cJSON_Delete(m);
    memset(receiver.message,0,sizeof receiver.message);
    saved=ok;
    if(ok) restartAt=millis()+2000;
    pending=false;
  }
  if(saved && int32_t(millis()-restartAt)>=0) ESP.restart();
  uint32_t pin=pairingCode.load();
  if(pin && pin!=lastPin && spriteReady) { shownAt=millis(); display(name,pin); }
  lastPin=pin;
  return pin!=0 && millis()-shownAt<45000;
}
}
