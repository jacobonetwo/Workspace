#!/bin/sh
# /cgi-bin/adblock?action=stats|pause|resume   -> always answers with stats.json
CONF=/tmp/dnsmasq.d/adblock.conf
KEEP=/tmp/adblock/paused.conf
mkdir -p /tmp/adblock
case "$QUERY_STRING" in
action=pause)
	if [ -f $CONF ]; then mv $CONF $KEEP; ( /etc/init.d/dnsmasq restart >/dev/null 2>&1 & ); sleep 3; fi ;;
action=resume)
	if [ ! -f $CONF ]; then
		if [ -f $KEEP ]; then mv $KEEP $CONF; else zcat /etc/adblock.conf.gz > $CONF; fi
		( /etc/init.d/dnsmasq restart >/dev/null 2>&1 & ); sleep 3
	fi ;;
esac
echo "Content-Type: application/json"
echo "Cache-Control: no-cache"
echo
P=true; [ -f $CONF ] && P=false
sed "s/\"paused\":[a-z]*/\"paused\":$P/" /tmp/adblock/stats.json 2>/dev/null || echo '{"today":0,"paused":false,"hist":[],"top":[],"dev":[]}'
