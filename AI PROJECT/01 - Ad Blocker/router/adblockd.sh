#!/bin/sh
# adblockd: counts blocked lookups from dnsmasq's log and writes stats.json.
# All state lives in RAM (/tmp/adblock); nothing here writes to flash.
LOG=/tmp/dnsmasq.log
D=/tmp/adblock
PIDF=/tmp/adblockd.pid
mkdir -p $D

# only one copy at a time
[ -f $PIDF ] && kill -0 "$(cat $PIDF)" 2>/dev/null && exit 0
echo $$ > $PIDF
[ -f $D/since ] || date '+%F %T' > $D/since
# history survives reboots: restore the copy saved in flash (written once a day)
[ -f $D/hist ] || { [ -f /etc/adblock-hist ] && cp /etc/adblock-hist $D/hist; }

write_json() {
	DAY=$1; TODAY=$2
	paused=true; [ -f /tmp/dnsmasq.d/adblock.conf ] && paused=false
	rules=$(wc -l < /tmp/dnsmasq.d/adblock.conf 2>/dev/null || echo 0)
	{
		printf '{"day":"%s","today":%s,"paused":%s,"rules":%s,"since":"%s","hist":[' \
			"$DAY" "$TODAY" "$paused" "${rules:-0}" "$(cat $D/since)"
		[ -f $D/hist ] && awk '{printf "%s[\"%s\",%s]",(NR>1?",":""),$1,$2}' $D/hist
		printf '],"top":['
		[ -s $D/dom ] && sort -k2 -nr $D/dom | head -10 | awk '{printf "%s[\"%s\",%s]",(NR>1?",":""),$1,$2}'
		printf '],"dev":['
		[ -s $D/dev ] && sort -k2 -nr $D/dev | head -10 | awk '
			BEGIN{while((getline l < "/tmp/dhcp.leases")>0){split(l,a," ");nm[a[3]]=(a[4]!="*"?a[4]:a[2])}}
			{printf "%s[\"%s\",%s]",(NR>1?",":""),($1 in nm?nm[$1]:$1),$2}'
		printf ']}\n'
	} > $D/stats.tmp && mv $D/stats.tmp $D/stats.json
}

while true; do
	DAY=$(date +%F)
	SDAY=; TODAY=0
	[ -f $D/meta ] && read SDAY TODAY < $D/meta
	TODAY=${TODAY:-0}
	# new day: archive yesterday, keep 30 days, reset per-day tables
	if [ -n "$SDAY" ] && [ "$SDAY" != "$DAY" ]; then
		# skip bogus dates from before the clock was set (no battery clock)
		[ "${SDAY%%-*}" -ge 2020 ] && echo "$SDAY $TODAY" >> $D/hist
		tail -n 30 $D/hist > $D/hist.t && mv $D/hist.t $D/hist
		cp $D/hist /etc/adblock-hist   # one tiny flash write per day
		: > $D/dom; : > $D/dev; TODAY=0
	fi
	if [ -s $LOG ]; then
		cp $LOG $D/chunk && : > $LOG
		awk -v D=$D -v day=$DAY -v today=$TODAY '
		BEGIN{
			while((getline l < (D"/dom"))>0){split(l,a," ");dom[a[1]]=a[2]}; close(D"/dom")
			while((getline l < (D"/dev"))>0){split(l,a," ");dev[a[1]]=a[2]}; close(D"/dev")
			n=today
		}
		$5=="query[A]" {cl[$6]=$8}
		$5=="config" && $8=="0.0.0.0" {n++; dom[$6]++; ip=(cl[$6]!=""?cl[$6]:"unknown"); dev[ip]++}
		END{
			for(k in dom) print k, dom[k] > (D"/dom"); close(D"/dom")
			for(k in dev) print k, dev[k] > (D"/dev"); close(D"/dev")
			print day, n > (D"/meta")
		}' $D/chunk
		# keep the domain table small
		sort -k2 -nr $D/dom | head -200 > $D/dom.t && mv $D/dom.t $D/dom
		read SDAY TODAY < $D/meta
	fi
	write_json "$DAY" "$TODAY"
	sleep 10
done
