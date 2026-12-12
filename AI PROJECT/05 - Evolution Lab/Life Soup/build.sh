#!/bin/bash
# Builds the life soup. build/test.exe runs on this PC (fast, for trying out rules). router/lifesoup runs on the router.
cd "$(dirname "$0")"; ZIG=$(ls "../../04 - Games & Streaming/Doom/tools/"zig*/zig.exe)
"$ZIG" cc -O2 -fno-sanitize=undefined -DTEST -w -o build/test.exe soup.c
"$ZIG" cc -target mips-linux-musleabi -mcpu=mips32r2+soft_float ${OPT:--Oz} -flto -static -nostdlib -s -fno-builtin -fno-sanitize=undefined -fno-strict-aliasing -fwrapv -mno-abicalls -fno-pic \
  -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,-e,__start -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-stack-protector -w $EXTRA -o ${OUT:-router/lifesoup} soup.c
python -I strip.py ${OUT:-router/lifesoup}; ls -l build/test.exe router/
python -I "../../03 - Router Pet/shrink.py" page.html router/index.html
