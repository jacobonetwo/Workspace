#!/bin/sh
# Runs on the router: run-test.sh <memory in KB> <time limit in seconds> <doom options...>
cd /tmp/doom || exit 1; KB=$1; LIMIT=$2; shift 2
SHOT=/tmp/doom/shot.ppm ./doom -iwad doom1.wad -kb $KB -nosound "$@" > log 2>&1 &
P=$!; echo $P > pid; T=0; LOW=99999
while kill -0 $P 2>/dev/null; do
	A=$(awk '/^MemFree|^Buffers|^Cached/{s+=$2} /^Shmem:/{s-=$2} END{print s}' /proc/meminfo)   # RAM that is free or can be freed
	[ "$A" -lt $LOW ] && LOW=$A
	T=$((T+2)); [ $T -gt $LIMIT ] && { echo "time limit, stopping"; kill $P; }
	sleep 2
done
echo "least spare RAM during the run: $LOW KB"; tail -25 log
