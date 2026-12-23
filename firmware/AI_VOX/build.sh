#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p .deps
lib=TFT_eSPI-2.5.43
if [ ! -f .deps/tft.zip ]; then
  curl -fsSL "https://downloads.arduino.cc/libraries/github.com/Bodmer/$lib.zip" -o .deps/tft.zip
fi
echo '277a05b523f839e37309fc4de4dfcf0910d4eb0895b7335d10f4940aaf8e17fc  .deps/tft.zip' | shasum -a 256 -c -
unzip -qo .deps/tft.zip -d .deps
cp User_Setup.h ".deps/$lib/User_Setup.h"
# Use the codec driver from the board manufacturer's Arduino demo.
if [ ! -f .deps/vox3.zip ]; then
  curl -fsSL https://github.com/nulllaborg/esp32s3-audio-board/releases/download/V1.0.0.0/ai-vox3_arduino_test_demo.zip -o .deps/vox3.zip
fi
echo '3dc199825774153bf2eb2fc0e759affa263aa67ba82c13f72a249b44ff19ef4d  .deps/vox3.zip' | shasum -a 256 -c -
unzip -joq .deps/vox3.zip es8311_test/es8311.{c,h} es8311_test/es8311_reg.h -d .deps/ES8311
# The demo frees only the wrapper. Detach the device before releasing the bus.
sed -i.bak '/^void es8311_delete(es8311_handle_t dev) {/a\
  i2c_master_bus_rm_device(((es8311_dev_t *)dev)->i2c_dev_handle);
' .deps/ES8311/es8311.c
if [ ! -f .deps/ws.zip ]; then
  curl -fsSL https://downloads.arduino.cc/libraries/github.com/Links2004/WebSockets-2.7.1.zip -o .deps/ws.zip
fi
echo '15068e07936f50bcbdde7f507abf0f9698789a8a2e4eeacc02b75df64fc9e263  .deps/ws.zip' | shasum -a 256 -c -
unzip -qo .deps/ws.zip -d .deps
# Bound slow TLS handshakes and log only diagnostic codes (never request headers).
sed -i.bak '
/_client.ssl->setCACert(_CA_cert);/a\
                _client.ssl->setHandshakeTimeout(15);
/^            connectFailedCb();/i\
            if (_client.ssl) { char msg[128]={}; int code=_client.ssl->lastError(msg,sizeof msg); Serial.printf("NET TLS err=%d %s\\n",code,msg); }
/client->cCode = headerLine->substring/a\
            Serial.printf("NET WS HTTP %d\\n",client->cCode);
' .deps/WebSockets-2.7.1/src/WebSocketsClient.cpp
arduino-cli compile --library "$PWD/.deps/WebSockets-2.7.1" --library "$PWD/.deps/ES8311" --fqbn esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,CDCOnBoot=cdc --library "$PWD/.deps/$lib" --output-dir "$PWD/build" .
