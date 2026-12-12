#!/bin/sh
# THE TORTOISE (router pet) - /cgi-bin/pet            -> answers with the pet's numbers (JSON)
#              /cgi-bin/pet?name=Bob   -> renames it first
#
# Nothing runs in the background. When somebody opens the page, this script works out
# what the pet ate since last time, using the ad blocker's own counts:
#   /tmp/adblock/meta  = "<day> <ads blocked so far today>"
#   /tmp/adblock/hist  = one line per finished day (it keeps 30 days, so open the
#                        page at least once a month or the pet misses some meals!)
#
# The pet's save file is one line:
#   <born> <total ads> <growth> <day> <ads that day> <raw counter> <name>
#   growth is in hundredths of a day: 100 = one well-fed day.
RAM=/tmp/pet.save          # updated on every visit (RAM, so it never wears out)
FLASH=/etc/routerpet       # updated about once a day (survives a reboot)
FULL=40                    # ads that make one full day of growth

NOW=$(date +%s); TODAY=$(date +%F); YEAR=${TODAY%%-*}

# How many ads today? (the ad blocker starts again from 0 each day, and after a reboot)
MDAY=; RAWNOW=0
[ -f /tmp/adblock/meta ] && read MDAY RAWNOW < /tmp/adblock/meta
[ "$MDAY" = "$TODAY" ] || RAWNOW=0

# ---------- LOAD THE PET (or hatch a new one) ----------
if [ -f $RAM ]; then SAVE=$(cat $RAM); elif [ -f $FLASH ]; then SAVE=$(cat $FLASH); else SAVE=; fi
OLDFLASH=$(cat $FLASH 2>/dev/null)
[ -n "$SAVE" ] || SAVE="$NOW 0 0 $TODAY 0 $RAWNOW The Tortoise"
read BORN TOTAL GROWTH DAY COUNT RAW NAME <<EOF
$SAVE
EOF

# ---------- RENAME ----------
RENAMED=
case "$QUERY_STRING" in name=*)
	N=$(echo "${QUERY_STRING#name=}" | sed 's/+/ /g;s/%20/ /g' | tr -cd 'A-Za-z0-9 _-' | cut -c1-12)
	[ -n "$N" ] && NAME=$N && RENAMED=1 ;;
esac

# ---------- FEED IT ----------
# Right after a reboot the router doesn't know the date yet (it has no battery clock),
# so skip this until the year makes sense.
if [ "$YEAR" -ge 2026 ]; then
	[ -f /tmp/adblock/hist ] && H=/tmp/adblock/hist || H=/dev/null
	set -- $(awk -v total=$TOTAL -v growth=$GROWTH -v day=$DAY -v count=$COUNT -v raw=$RAW \
		-v today=$TODAY -v now=$RAWNOW -v full=$FULL '
		# n = what the ad counter says. If it went DOWN, the router rebooted and it started from 0.
		function eat(n,  more) { more = (n >= raw) ? n - raw : n; count += more; total += more; raw = n }
		# a day is over: turn the ads it ate into growth (never more than 1 day per day)
		function endday() { growth += (count >= full) ? 100 : int(count * 100 / full); count = 0; raw = 0 }
		$1 >= day && $1 < today { if ($1 > day) { endday(); day = $1 }; eat($2) }
		END { if (day < today) { endday(); day = today }; eat(now); print total, growth, day, count, raw }' $H)
	OLDDAY=$DAY
	TOTAL=$1; GROWTH=$2; DAY=$3; COUNT=$4; RAW=$5
	LINE="$BORN $TOTAL $GROWTH $DAY $COUNT $RAW $NAME"
	# write to a temporary name then rename, so two phones can't leave a half-written file
	echo "$LINE" > $RAM.$$ && mv $RAM.$$ $RAM
	if [ -z "$OLDFLASH" ] || [ "$OLDDAY" != "$DAY" ] || [ -n "$RENAMED" ]; then
		echo "$LINE" > $FLASH.new && mv $FLASH.new $FLASH
	fi
fi

# ---------- ANSWER ----------
# growth shown = finished days + how much of today it has earned so far
PART=$((COUNT * 100 / FULL)); [ $PART -gt 100 ] && PART=100
PAUSED=true; [ -f /tmp/dnsmasq.d/adblock.conf ] && PAUSED=false
set -- $(tail -n 7 /tmp/adblock/hist 2>/dev/null | awk '{s+=$2; y=$2} END{print y+0, (NR ? int(s/NR) : 0)}')
FOODS=$(sort -k2 -nr /tmp/adblock/dom 2>/dev/null | head -8 | awk '{printf "%s\"%s\"", (NR>1?",":""), $1}')
set -- $1 $2 $(date '+%H %M')
echo "Content-Type: application/json"
echo "Cache-Control: no-cache"
echo
echo "{\"name\":\"$NAME\",\"born\":$BORN,\"now\":$NOW,\"total\":$TOTAL,\"growth\":$((GROWTH + PART)),\"ateToday\":$COUNT,\"adsToday\":$RAWNOW,\"yesterday\":$1,\"avg7\":$2,\"hour\":${3#0},\"minute\":${4#0},\"paused\":$PAUSED,\"foods\":[$FOODS]}"
