#!/bin/sh
# pong - tiny mailbox + leaderboard CGI for the router Pong game.
# Plain POSIX sh (busybox ash safe). Live data lives in RAM (/tmp); only the
# leaderboard is saved to flash, and only when a game ends.
#
#   ?a=join&n=NAME        -> OK|slot|finalname   or FULL
#   ?a=put&s=1&d=DATA     -> OK|age_of_other|other_name|other_data
#   ?a=leave&s=1          -> OK
#   ?a=win&w=NAME&l=NAME  -> OK     (updates the leaderboard)
#   ?a=top                -> lines of name|wins|losses

D=${PONG_DIR:-/tmp/pong}
BOARD=${PONG_BOARD:-/etc/pong-board}
mkdir -p "$D"

A= S= N= DATA= W= L=
IFS='&'
for kv in $QUERY_STRING; do
  case $kv in
    a=*) A=${kv#a=};;
    s=*) S=${kv#s=};;
    n=*) N=${kv#n=};;
    d=*) DATA=${kv#d=};;
    w=*) W=${kv#w=};;
    l=*) L=${kv#l=};;
  esac
done
unset IFS

printf 'Content-Type: text/plain\r\nCache-Control: no-store\r\n\r\n'

NOW=$(date +%s)

# read slot $1 into T (timestamp), NM (name), V (data)
rd() {
  T=0; NM=; V=
  if [ -r "$D/s$1" ]; then IFS='|' read -r T NM V < "$D/s$1"; fi
  case $T in ''|*[!0-9]*) T=0;; esac
}

goodname() {  # letters, digits, _ and - only, 1..12 chars
  case $1 in ''|*[!A-Za-z0-9_-]*) return 1;; esac
  [ ${#1} -le 12 ]
}

case $A in
  join)
    goodname "$N" || { echo "ERR|name"; exit 0; }
    for i in 1 2; do
      rd $i
      if [ $((NOW - T)) -gt 8 ]; then
        j=$((3 - i)); rd $j
        FN=$N
        if [ $((NOW - T)) -le 8 ] && [ "$NM" = "$N" ]; then FN=$(echo "$N" | cut -c1-11)2; fi
        echo "$NOW|$FN|" > "$D/s$i"
        echo "OK|$i|$FN"
        exit 0
      fi
    done
    echo "FULL"
    ;;
  put)
    case $S in 1) O=2;; 2) O=1;; *) echo "ERR"; exit 0;; esac
    case $DATA in *[!0-9.,-]*) echo "ERR"; exit 0;; esac
    rd $S; MYN=$NM
    echo "$NOW|$MYN|$DATA" > "$D/s$S"
    rd $O
    echo "OK|$((NOW - T))|$NM|$V"
    ;;
  leave)
    case $S in 1|2) rm -f "$D/s$S";; esac
    echo "OK"
    ;;
  win)
    goodname "$W" || { echo "ERR"; exit 0; }
    if [ -n "$L" ]; then goodname "$L" || { echo "ERR"; exit 0; }; fi
    [ "$L" = "$W" ] && L=
    LW=0; [ -r "$D/lastwin" ] && read -r LW < "$D/lastwin"
    case $LW in ''|*[!0-9]*) LW=0;; esac
    if [ $((NOW - LW)) -lt 10 ]; then echo "OK"; exit 0; fi   # ignore repeats
    echo "$NOW" > "$D/lastwin"
    [ -f "$BOARD" ] || : > "$BOARD"
    awk -v w="$W" -v l="$L" 'BEGIN{FS="|"}
      {n[++c]=$1; wn[c]=$2; ls[c]=$3}
      END{
        for(i=1;i<=c;i++){ if(n[i]==w){wn[i]++;fw=1} if(l!=""&&n[i]==l){ls[i]++;fl=1} }
        if(!fw){c++;n[c]=w;wn[c]=1;ls[c]=0}
        if(l!=""&&!fl){c++;n[c]=l;wn[c]=0;ls[c]=1}
        for(i=1;i<=c;i++)for(j=i+1;j<=c;j++)
          if(wn[j]>wn[i]||(wn[j]==wn[i]&&ls[j]<ls[i])){
            t=n[i];n[i]=n[j];n[j]=t; t=wn[i];wn[i]=wn[j];wn[j]=t; t=ls[i];ls[i]=ls[j];ls[j]=t }
        for(i=1;i<=c&&i<=10;i++) print n[i]"|"wn[i]"|"ls[i]
      }' "$BOARD" > "$D/board.new" && cat "$D/board.new" > "$BOARD"
    echo "OK"
    ;;
  top)
    [ -r "$BOARD" ] && cat "$BOARD"
    ;;
  *)
    echo "ERR"
    ;;
esac
exit 0
