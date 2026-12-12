#!/bin/bash
# Builds Doom for the router and puts everything it needs in to-router/
cd "$(dirname "$0")"; NAME=${1:-router_live}; S=source/doomgeneric-master/doomgeneric
python -I port/patch.py $S || exit 1
FILES=$(grep '^SRC_DOOM' $S/Makefile | tr ' \r' '\n\n' | grep '\.o$' | grep -v xlib | sed "s#^#$S/#;s#\.o\$#.c#")
tools/zig*/zig.exe cc -target mips-linux-musleabi -mcpu=mips32r2+soft_float -O2 -static -s \
  -fno-sanitize=undefined -fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections -Wl,--gc-sections -w \
  -DCMAP256 -DDOOMGENERIC_RESX=320 -DDOOMGENERIC_RESY=200 -DNORMALUNIX -DLINUX -D_DEFAULT_SOURCE \
  -I$S -o build/$NAME port/$NAME.c $FILES && ls -l build/$NAME
if [ $NAME = router_live ] && [ -f build/router_live ]; then
  cp build/router_live to-router/doom/doom.new; cp game-file/newdoom1.wad to-router/doom/doom1.wad; cp port/play.html port/start.sh to-router/doom/; fi
