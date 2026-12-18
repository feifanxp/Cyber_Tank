# Input: fusion-pixel-12px-monospaced-zh_hans.bdf, TakWolf v2026.11.10
from pathlib import Path
import sys
chars={}
for block in Path(sys.argv[1]).read_text().split('STARTCHAR ')[1:]:
    cp=int(block.split('ENCODING ')[1].splitlines()[0])
    if not 32<=cp<127:continue
    w,h,x,y=map(int,block.split('BBX ')[1].splitlines()[0].split())
    rows=[0]*12
    for i,row in enumerate(block.split('BITMAP\n')[1].splitlines()[:h]):
        offset=10-y-h+i
        if 0<=offset<12:rows[offset]=((int(row,16)<<12)>> (len(row)*4+x))&4095
    chars[cp]=rows
with Path(__file__).with_name('TankGlyphs.h').open('w') as f:
    f.write('// Tank glyph subset derived from Fusion Pixel Font. See OFL.txt and LICENSES.\n#pragma once\n#include <stdint.h>\nstatic const uint16_t tankGlyphs[][13]={\n')
    for cp,rows in sorted(chars.items()):f.write('{'+','.join(map(str,[cp]+rows))+'},\n')
    f.write('};\n')
