#!/bin/bash
set -eu
cd "$(dirname "$0")"
base="$PWD/../AI_VOX"
mkdir -p build/SoundLab
cp SoundLab.ino "$base/Detector.h" "$base/VoxDisplay.h" build/SoundLab/
# Stage an independent sketch; use the same pinned TFT library and board settings.
mkdir -p build/.deps
lib=TFT_eSPI-2.5.43
if [ ! -f build/.deps/tft.zip ]; then
  curl -fsSL "https://downloads.arduino.cc/libraries/github.com/Bodmer/$lib.zip" -o build/.deps/tft.zip
fi
echo '277a05b523f839e37309fc4de4dfcf0910d4eb0895b7335d10f4940aaf8e17fc  build/.deps/tft.zip' | shasum -a 256 -c -
unzip -qo build/.deps/tft.zip -d build/.deps
cp "$base/User_Setup.h" "build/.deps/$lib/User_Setup.h"
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,CDCOnBoot=cdc --library "$PWD/build/.deps/$lib" --output-dir "$PWD/build/out" "$PWD/build/SoundLab"
