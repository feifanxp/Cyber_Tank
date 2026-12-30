#!/bin/bash
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
uv run --with ziglang==0.17.1 python -m ziglang c++ -target wasm32-freestanding -Oz -nostdlib -fno-exceptions -fno-rtti -Wl,--no-entry -Wl,--export=frame -Wl,--export=reset preview.cpp -o "$tmp/game.wasm"
python3 - "$tmp/game.wasm" <<'PY'
import sys,base64,pathlib
p=pathlib.Path
p('../../doc/concepts/k1/play.html').write_text(p('preview.html').read_text().replace('WASM_DATA',base64.b64encode(p(sys.argv[1]).read_bytes()).decode()))
PY
