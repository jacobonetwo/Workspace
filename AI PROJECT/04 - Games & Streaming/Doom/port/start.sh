#!/bin/sh
# Runs on the router. "Play Doom.bat" copies everything to /tmp/doom and starts this script.
# It pauses the AI trainer, runs Doom, and puts everything back when Doom ends.
cd /tmp/doom || exit 1
if [ "$1" != run ]; then                                   # PART 1: start part 2 in the background, then let go
	if [ -f pid ]; then OLD=$(cat pid); rm -f pid; kill "$OLD" 2>/dev/null; sleep 1; fi     # Doom already running? Replace it
	mv doom.new doom; chmod +x doom
	( trap "" HUP; sh /tmp/doom/start.sh run </dev/null >/dev/null 2>&1 & )
	exit 0
fi
# PART 2
[ -f /tmp/pongai/pid ] && { touch trainer-was-on; /etc/init.d/pongai stop; }
./doom -iwad doom1.wad -kb 2048 -nosound > log 2>&1 &      # 2048 = KB of memory for the game
ME=$!; echo $ME > pid
NOTE=/tmp/pongai/doom-is-on; echo yes > $NOTE               # the App Store page looks for this note
wait $ME; echo "Doom ended with code $?" >> log
[ "$(cat pid 2>/dev/null)" = "$ME" ] || exit 0             # a newer Doom took over, so leave its files alone
rm -f $NOTE pid doom doom1.wad play.html                      # free the RAM (saved games stay until the router restarts)
[ -f trainer-was-on ] && { rm -f trainer-was-on; /etc/init.d/pongai start; }
