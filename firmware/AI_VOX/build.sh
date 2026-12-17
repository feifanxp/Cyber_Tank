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
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,CDCOnBoot=cdc --library "$PWD/.deps/$lib" --output-dir "$PWD/build" .
