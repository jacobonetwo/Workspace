/* =====================================================================
   DOOM ON THE ROUTER - LIVE VERSION
   One program that does two jobs:
     1. plays Doom (all of Doom's own code is in source/)
     2. is a tiny web server on port 8666 that sends the page, then the
        pictures, and receives button presses

   router --> phone   each picture, squashed to only what changed
   phone  --> router  buttons, the stick, and "got that picture, thanks"

   If nobody is watching, the game freezes. After 5 minutes alone it quits.
   ===================================================================== */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include "doomgeneric.h"
#include "doomkeys.h"
#include "d_event.h"
#include "i_system.h"
#include "i_video.h"
#include "sha1.h"

#define PORT       8666
#define LONELY     300                       /* seconds with nobody watching before quitting */
#define W          320
#define H          200
#define PIXELS     (W * H)                   /* 64000: one byte for each dot on the screen */
#define MAX_SENT   2                         /* pictures allowed to be on their way at once (more = more delay) */

/* Bits of Doom we need to peek at */
extern boolean menuactive;
extern int messageToPrint, messageNeedsInput, saveStringEnter, saveSlot, key_nextweapon;
extern char savegamestrings[10][24];
#define KEY_NEXTGUN 0xf0

static int door = -1, player = -1;           /* door = where new visitors knock. player = the phone that's playing */
static unsigned drawn, sent, onTheWay;       /* counts, for the speed report */
extern int detailLevel;                      /* 0 = sharp, 1 = simple pictures (Doom's own "low detail") */
static unsigned long long bytesSent;

/* How long until the phone says "got it"? This is the delay the Wi-Fi and the phone add. */
static uint32_t leftAt[4], delaySum; static unsigned leftIn, leftOut, delayCount, delayNow, delayWorst, delaySlow;

/* =====================================================================
   THE CLOCK (it stops while the game is frozen)
   ===================================================================== */
static uint32_t frozenFor;
static uint32_t realMs(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000u + t.tv_nsec / 1000000; }
uint32_t DG_GetTicksMs(void) { return realMs() - frozenFor; }

/* =====================================================================
   BUTTONS: wait in a line here until Doom asks for them
   ===================================================================== */
static struct { unsigned char key, down; } line[64];
static unsigned lineIn, lineOut;
static unsigned char held[256];              /* which keys are down, so we can let go of them if the phone vanishes */
static int turn, pressedNow;                 /* turn = how far the stick is pushed sideways, -127 to 127 */

static void addKey(unsigned char key, int down) {
  if (lineIn - lineOut >= 64) return;
  held[key] = down; line[lineIn % 64].key = key; line[lineIn++ % 64].down = down; }
static void tapKey(unsigned char key) { addKey(key, 1); addKey(key, 0); }
static void letGo(void) { int k; turn = 0; for (k = 1; k < 256; k++) if (held[k]) addKey(k, 0); }

/* The FIRE button also means "OK" in menus and "yes" to questions, so the phone needs fewer buttons */
static void button(unsigned char key, int down) {
  if (key == KEY_FIRE && down && menuactive) {
    if (messageToPrint) tapKey(messageNeedsInput ? 'y' : ' ');
    else {
      if (saveStringEnter && !savegamestrings[saveSlot][0]) { tapKey('g'); tapKey('a'); tapKey('m'); tapKey('e'); }   /* phones can't type a save name */
      tapKey(KEY_ENTER); }
    return; }
  if (down || held[key]) addKey(key, down); }

/* Doom calls this again and again for every moment of the game, until we answer "that's all" (0) */
int DG_GetKey(int *pressed, unsigned char *key) {
  int more = lineOut != lineIn;
  /* a very quick tap must last at least one moment, or Doom never notices it */
  if (more && !line[lineOut % 64].down && pressedNow) more = 0;
  if (more) { *key = line[lineOut % 64].key; *pressed = line[lineOut++ % 64].down; if (*pressed) { pressedNow = 1; return 1; } }
  pressedNow = 0;
  /* Turning is sent to Doom as mouse movement, so a small push turns slowly and a big push turns fast */
  if (turn && !menuactive) { event_t e; memset(&e, 0, sizeof e); e.type = ev_mouse; e.data2 = turn; D_PostEvent(&e); }
  return more; }

/* =====================================================================
   SQUASHING PICTURES
   Goes along the picture looking for pieces the phone already has:
     - the same spot in the last picture (walls that didn't move, the status bar)
     - anywhere earlier in this picture (repeating bricks, flat colours)
   Each piece becomes "copy 50 dots from over there" in 3 or 4 bytes. Only
   new dots get sent in full. (This is the well-known LZ4 format.)
   ===================================================================== */
static unsigned char last[PIXELS], out[PIXELS + 2048];   /* last = the picture the phone has. out = what's being sent */
static unsigned short seen[4096];                       /* where we last saw each 4-dot pattern */
static int outLen, outPos;

static inline uint32_t four(const unsigned char *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static unsigned char *number(unsigned char *o, int n) { while (n >= 255) { *o++ = 255; n -= 255; } *o++ = n; return o; }

/* Simple pictures have every dot doubled sideways. So we send columns 0,2,4... first, then 1,3,5...
   The second half is then almost a copy of the first, and costs nearly nothing to send. */
static int simple; static unsigned char split[PIXELS];
static void splitColumns(const unsigned char *p) { int i; for (i = 0; i < PIXELS / 2; i++) { split[i] = p[i * 2]; split[i + PIXELS / 2] = p[i * 2 + 1]; } }

static int squash(const unsigned char *now, unsigned char *o) {
  unsigned char *start = o, *token; int i = 0, from = 0, misses = 0, len, back, fresh;
  while (i < PIXELS - 8) {
    uint32_t v = four(now + i); const unsigned char *match;
    if (v == four(last + i)) { match = last + i; back = PIXELS; }
    else if (simple && i >= PIXELS / 2 && v == four(now + i - PIXELS / 2)) { match = now + i - PIXELS / 2; back = PIXELS / 2; }
    else {
      unsigned h = (v * 2654435761u) >> 20; int c = seen[h]; seen[h] = i;
      if (c >= i || four(now + c) != v) { i += 1 + (misses++ >> 4); continue; }      /* nothing found: step along, faster and faster */
      match = now + c; back = i - c; }
    misses = 0; len = 4;
    while (i + len + 4 <= PIXELS && four(now + i + len) == four(match + len)) len += 4;
    while (i + len < PIXELS && now[i + len] == match[len]) len++;
    fresh = i - from; token = o++;
    *token = (fresh < 15 ? fresh : 15) << 4 | (len - 4 < 15 ? len - 4 : 15);
    if (fresh >= 15) o = number(o, fresh - 15);
    memcpy(o, now + from, fresh); o += fresh;
    *o++ = back & 255; *o++ = back >> 8;
    if (len - 4 >= 15) o = number(o, len - 19);
    i += len; from = i; }
  fresh = PIXELS - from; *o++ = (fresh < 15 ? fresh : 15) << 4;                        /* whatever is left at the end */
  if (fresh >= 15) o = number(o, fresh - 15);
  memcpy(o, now + from, fresh);
  return o + fresh - start; }

/* =====================================================================
   TALKING TO THE PHONE (a "WebSocket": a web connection that stays open)
   ===================================================================== */
static unsigned char in[512]; static int inLen;

static void hangUp(void) { if (player >= 0) close(player); player = -1; outLen = outPos = inLen = 0; onTheWay = leftIn = leftOut = 0; letGo(); }

static void push(void) {                                 /* send as much as the Wi-Fi will take right now */
  while (player >= 0 && outPos < outLen) {
    int n = write(player, out + outPos, outLen - outPos);
    if (n > 0) { outPos += n; bytesSent += n; }
    else if (n < 0 && errno == EAGAIN) return;
    else { hangUp(); return; } }
  outLen = outPos = 0; }

/* Message = 1 byte: 1 if colours are included + 2 if the columns are split, 1 byte: the delay, the 256 colours (if they changed), then the squashed picture */
static void sendPicture(void) {
  unsigned char *body = out + 10, *o = body; const unsigned char *picture = DG_ScreenBuffer; int i, n;
  simple = detailLevel; if (simple) { splitColumns(picture); picture = split; }
  *o++ = (palette_changed ? 1 : 0) + simple * 2; *o++ = delayNow > 255 ? 255 : delayNow;
  if (palette_changed) for (i = 0; i < 256; i++) { *o++ = colors[i].r; *o++ = colors[i].g; *o++ = colors[i].b; }
  palette_changed = false;
  o += squash(picture, o); memcpy(last, picture, PIXELS);
  n = o - body;                                          /* in front goes "picture coming, n bytes long", in the shortest form that fits */
  if (n < 126)        { outPos = 8; out[8] = 0x82; out[9] = n; }
  else if (n < 65536) { outPos = 6; out[6] = 0x82; out[7] = 126; out[8] = n >> 8; out[9] = n; }
  else                { outPos = 0; memset(out, 0, 10); out[0] = 0x82; out[1] = 127; out[7] = n >> 16; out[8] = n >> 8; out[9] = n; }
  outLen = n + 10; onTheWay++; sent++; leftAt[leftIn++ % 4] = realMs(); push(); }

static void listenToPlayer(void) {
  int n = read(player, in + inLen, sizeof in - inLen);
  if (n == 0 || (n < 0 && errno != EAGAIN)) { hangUp(); return; }
  if (n > 0) inLen += n;
  while (inLen >= 6) {                                   /* every message: type, length, 4 scrambling bytes, contents */
    int len = in[1] & 127, i; unsigned char *m = in + 6;
    if (len > 125 || (in[0] & 15) == 8) { hangUp(); return; }            /* too long, or "goodbye" */
    if (inLen < 6 + len) return;
    for (i = 0; i < len; i++) m[i] ^= in[2 + i % 4];
    if ((in[0] & 15) == 2) {
      if (len == 1 && m[0] == 3 && onTheWay) {                           /* 3 = got a picture */
        uint32_t d = realMs() - leftAt[leftOut++ % 4]; onTheWay--;
        delayNow = (delayNow * 7 + d) / 8; delaySum += d; delayCount++; if (d > delayWorst) delayWorst = d; if (d > 100) delaySlow++; }
      if (len == 2 && m[0] == 4 && !menuactive && detailLevel != (m[1] == 1)) tapKey(KEY_F5);   /* 4 = simple pictures on or off */
      if (len == 2 && m[0] == 2) turn = (signed char)m[1];               /* 2 = stick */
      if (len == 3 && m[0] == 1 && m[1]) button(m[1], m[2] != 0); }      /* 1 = button */
    inLen -= 6 + len; memmove(in, in + 6 + len, inLen); } }

/* =====================================================================
   NEW VISITORS (the web server part)
   ===================================================================== */
static struct { int fd, len; uint32_t since; char text[1400]; } guest[4];   /* visitors who haven't finished asking */

static void reply(int fd, const char *type, const char *body, int len) {
  char head[200]; int n = snprintf(head, sizeof head, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %d\r\n"
    "Cache-Control: no-store\r\nAccess-Control-Allow-Origin: *\r\nConnection: close\r\n\r\n", type, len);
  if (write(fd, head, n) == n) while (len > 0) { n = write(fd, body, len); if (n <= 0) break; body += n; len -= n; } }

static void becomePlayer(int fd, char *key) {            /* the WebSocket secret handshake */
  static const char abc[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  char text[256], code[32]; sha1_context_t c; sha1_digest_t d; int i, n = 0, one = 1;
  key[strcspn(key, "\r\n")] = 0;
  snprintf(text, sizeof text, "%.80s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", key);
  SHA1_Init(&c); SHA1_Update(&c, (byte *)text, strlen(text)); SHA1_Final(d, &c);
  for (i = 0; i < 20; i += 3) {
    unsigned v = d[i] << 16 | (i + 1 < 20 ? d[i + 1] << 8 : 0) | (i + 2 < 20 ? d[i + 2] : 0);
    code[n++] = abc[v >> 18]; code[n++] = abc[v >> 12 & 63]; code[n++] = i + 1 < 20 ? abc[v >> 6 & 63] : '='; code[n++] = i + 2 < 20 ? abc[v & 63] : '='; }
  code[n] = 0;
  n = snprintf(text, sizeof text, "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n", code);
  if (player >= 0) { static const unsigned char bye[] = { 0x88, 2, 0x0f, 0xa1 }; if (!outLen) write(player, bye, 4); }   /* 4001 = someone else is playing now */
  hangUp();
  if (write(fd, text, n) != n) { close(fd); return; }
  fcntl(fd, F_SETFL, O_NONBLOCK); setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
  player = fd; memset(last, 0, PIXELS); palette_changed = true; }       /* they have no picture yet, so start from black */

static void answer(int g) {
  static char page[24000]; char *key, *t = guest[g].text; int fd = guest[g].fd; struct timeval two = { 2, 0 };
  guest[g].fd = -1; fcntl(fd, F_SETFL, 0); setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &two, sizeof two);
  key = strcasestr(t, "Sec-WebSocket-Key: ");
  if (key) {
    /* only our own page may play, not some other website open in the same browser */
    char *origin = strcasestr(t, "Origin: http://"), *host = strcasestr(t, "Host: ");
    int n = host ? strcspn(host + 6, "\r\n") : 0;
    if (origin && n && !strncmp(origin + 15, host + 6, n) && origin[15 + n] == '\r') { becomePlayer(fd, key + 19); return; }
  } else if (!strncmp(t, "GET /status", 11)) {
    char s[300]; int n = snprintf(s, sizeof s, "{\"playing\":%d,\"drawn\":%u,\"sent\":%u,\"bytes\":%llu,\"cpu\":%.2f,\"simple\":%d,\"delayAverage\":%u,\"delayWorst\":%u,\"over100ms\":%u}",
      player >= 0, drawn, sent, bytesSent, (double)clock() / CLOCKS_PER_SEC, detailLevel, delayCount ? delaySum / delayCount : 0, delayWorst, delaySlow);
    reply(fd, "application/json", s, n);
  } else if (!strncmp(t, "GET / ", 6)) {
    FILE *f = fopen("play.html", "rb"); int n = f ? fread(page, 1, sizeof page, f) : 0; if (f) fclose(f);
    reply(fd, "text/html; charset=utf-8", page, n);
  } else write(fd, "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", 65);
  close(fd); }

/* Wait up to ms thousandths of a second, dealing with anything that arrives */
static void attend(int ms) {
  struct pollfd p[6]; int i, g;
  p[0].fd = door; p[0].events = POLLIN;
  p[1].fd = player; p[1].events = POLLIN | (outPos < outLen ? POLLOUT : 0);
  for (i = 0; i < 4; i++) { p[2 + i].fd = guest[i].fd; p[2 + i].events = POLLIN; p[2 + i].revents = 0; }
  if (poll(p, 6, ms) <= 0) return;
  if (player >= 0 && p[1].revents & (POLLIN | POLLHUP | POLLERR)) listenToPlayer();
  if (player >= 0 && p[1].revents & POLLOUT) push();
  for (i = 0; i < 4; i++) if (guest[i].fd >= 0 && p[2 + i].revents) {
    int n = read(guest[i].fd, guest[i].text + guest[i].len, sizeof guest[i].text - 1 - guest[i].len);
    if (n <= 0) { close(guest[i].fd); guest[i].fd = -1; continue; }
    guest[i].len += n; guest[i].text[guest[i].len] = 0;
    if (strstr(guest[i].text, "\r\n\r\n")) answer(i);
    else if (guest[i].len >= (int)sizeof guest[i].text - 1) { close(guest[i].fd); guest[i].fd = -1; } }
  if (p[0].revents & POLLIN) {
    int fd = accept(door, 0, 0); if (fd < 0) return;
    for (g = 0, i = 0; i < 4; i++) { if (guest[i].fd < 0) { g = i; break; } if (guest[i].since < guest[g].since) g = i; }    /* full? the oldest one leaves */
    if (guest[g].fd >= 0) close(guest[g].fd);
    fcntl(fd, F_SETFL, O_NONBLOCK); guest[g].fd = fd; guest[g].len = 0; guest[g].since = realMs(); } }

/* =====================================================================
   WHAT DOOM CALLS
   ===================================================================== */
/* Doom was quit: say goodbye (code 4000), then wait for the phone to hang up so the message isn't lost */
static void leave(void) {
  static const unsigned char bye[] = { 0x88, 2, 0x0f, 0xa0 }; struct timeval one = { 1, 0 }; int tries = 20;
  if (player < 0) _exit(0);
  fcntl(player, F_SETFL, 0); setsockopt(player, SOL_SOCKET, SO_RCVTIMEO, &one, sizeof one); setsockopt(player, SOL_SOCKET, SO_SNDTIMEO, &one, sizeof one);
  push();
  if (player >= 0) { write(player, bye, 4); while (tries-- && read(player, in, sizeof in) > 0) ; }
  _exit(0); }

void DG_Init(void) {
  struct sockaddr_in a; int i, one = 1; FILE *f;
  /* If the router runs out of memory, Linux must stop Doom first, never the Wi-Fi */
  f = fopen("/proc/self/oom_score_adj", "w");
  if (!f || fprintf(f, "1000") < 0 || fclose(f)) { printf("Could not set the safety switch, stopping.\n"); exit(1); }
  nice(5);                                               /* the router's own work goes first */
  signal(SIGPIPE, SIG_IGN);
  for (i = 0; i < 4; i++) guest[i].fd = -1;
  key_nextweapon = KEY_NEXTGUN;
  memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(PORT);
  a.sin_addr.s_addr = inet_addr(getenv("ADDRESS") ? getenv("ADDRESS") : "192.168.2.1");      /* home network only, never the internet side */
  door = socket(AF_INET, SOCK_STREAM, 0); setsockopt(door, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  if (bind(door, (struct sockaddr *)&a, sizeof a) || listen(door, 8)) { perror("port 8666"); exit(1); }
  fcntl(door, F_SETFL, O_NONBLOCK);
  I_AtExit(leave, true); atexit(leave); }               /* Doom has two ways of quitting, so catch both */

void DG_DrawFrame(void) {
  drawn++; attend(0);
  if (player < 0) {                                      /* nobody's watching: freeze until somebody is */
    uint32_t since = realMs();
    while (player < 0) { attend(1000); if (realMs() - since > LONELY * 1000u) _exit(0); }
    frozenFor += realMs() - since; }
  /* Only send if the last one has left and the phone is keeping up. Otherwise skip this picture, so it never falls behind */
  if (outPos >= outLen && onTheWay < MAX_SENT) sendPicture(); }

void DG_SleepMs(uint32_t ms) { attend(ms); }
void DG_SetWindowTitle(const char *title) { (void)title; }
int  main(int argc, char **argv) { doomgeneric_Create(argc, argv); for (;;) doomgeneric_Tick(); }
