#!/bin/sh
# Builds web/Meowdulator.html, one self-contained page. Needs: pip install ziglang fonttools brotli
set -e; cd "$(dirname "$0")/.."
python3 -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -std=c++17 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -msimd128 -Wl,--export-dynamic -Wl,-s -Wno-everything web/main.cpp -o /tmp/md.wasm
python3 - <<'P'
import base64,io
from fontTools.ttLib import TTFont
from fontTools import subset
b=lambda d:base64.b64encode(d).decode()
def font(p):
    o=subset.Options();o.flavor='woff2';f=subset.load_font(p,o);s=subset.Subsetter(o);s.populate(unicodes=range(32,127));s.subset(f);x=io.BytesIO();subset.save_font(f,x,o);return b(x.getvalue())
h=open('web/shell.html').read()
for k,v in {'@F5@':font('assets/BarlowCondensed-Medium.ttf'),'@F6@':font('assets/BarlowCondensed-SemiBold.ttf'),'@W@':b(open('/tmp/md.wasm','rb').read()),'@L@':b(open('assets/wood-left.jpg','rb').read()),'@R@':b(open('assets/wood-right.jpg','rb').read())}.items(): h=h.replace(k,v)
open('web/Meowdulator.html','w').write(h);print(len(h)//1024,'KB')
P
