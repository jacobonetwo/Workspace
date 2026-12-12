/* =====================================================================
   DIGITAL LIFE SOUP
   A block of memory with 65,536 cells. Each cell holds one instruction.
   Tiny programs live in it, side by side. The first one was written by
   hand, and all it does is copy itself into empty memory, over and over.

   Nobody decides who is "good". Copying sometimes goes wrong, so some
   children are different from their parents. When memory fills up, the
   oldest programs get deleted. That's all it takes for evolution:
   whoever copies best ends up everywhere.

   The trick that makes parasites possible: a program may only WRITE in its
   own memory, but it can READ and RUN anyone's. So a program that lost its
   copying code can still survive, by running its neighbour's.

   Based on Tom Ray's Tierra (1990).
   ===================================================================== */
#ifdef TEST                        /* on the PC, to try out rules quickly */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#else                              /* on the router */
#include "tiny.h"
#endif

/* ---------- THE RULES OF THE WORLD (change these to change how life goes) ---------- */
#define CELLS       65536          /* size of the world */
#define MAXLIFE     4000           /* most programs alive at once */
#define COPY_ERROR  1500           /* 1 in this many copied cells comes out wrong */
#define COSMIC_RAY  60000          /* every this many steps, one random cell anywhere gets scrambled */
#define SLIP        12000          /* 1 in this many sums comes out wrong by one */
#define REACH       600            /* how far a program can look for a place to jump to */
#define OLD_AGE     200000         /* steps a program can go without having a child before it dies */
#define SMALLEST    16             /* no living thing can be shorter than this */

/* ---------- THE LANGUAGE: 32 instructions ----------
   Each program has 4 number boxes (a b c d), a small pile to put numbers on, and "ip" = where it's up to.
   NOP0 and NOP1 do nothing. They're labels: "jump 0011" means "go to the nearest place that says 1100". */
enum { NOP0, NOP1, FLIP, DOUBLE, ZERO, IFZERO, C_IS_A_MINUS_B, A_MINUS_C, INC_A, INC_B, DEC_C, INC_C,
       PUSH_A, PUSH_B, PUSH_C, PUSH_D, POP_A, POP_B, POP_C, POP_D, JUMP, JUMP_BACK, CALL, RETURN,
       D_IS_C, B_IS_A, COPY, FIND, FIND_BACK, FIND_AHEAD, GET_MEMORY, BIRTH };

/* ---------- THE FIRST LIVING THING (80 instructions) ---------- */
static const uint8_t adam[] = {
  NOP1, NOP1, NOP1, NOP1,                       /* label 1111: my beginning */
  ZERO, FLIP, DOUBLE, DOUBLE, D_IS_C,           /* c = 4 (how long labels are) */
  FIND_BACK, NOP0, NOP0, NOP0, NOP0,            /* where do I begin? */
  A_MINUS_C, B_IS_A,                            /* b = my first cell */
  FIND_AHEAD, NOP0, NOP0, NOP0, NOP1,           /* where do I end? */
  INC_A, C_IS_A_MINUS_B,                        /* c = my size */
  NOP1, NOP1, NOP0, NOP1,                       /* label 1101: have a child */
  GET_MEMORY,                                   /* a = some empty memory, c cells long */
  CALL, NOP0, NOP0, NOP1, NOP1,                 /* run the copying part */
  BIRTH,                                        /* let the child go */
  JUMP, NOP0, NOP0, NOP1, NOP0,                 /* and do it again */
  IFZERO,
  NOP1, NOP1, NOP0, NOP0,                       /* label 1100: THE COPYING PART */
  PUSH_A, PUSH_B, PUSH_C,
  NOP1, NOP0, NOP1, NOP0,                       /* label 1010: copy one cell */
  COPY, DEC_C,
  IFZERO, JUMP, NOP0, NOP1, NOP0, NOP0,         /* none left? go to the end */
  INC_A, INC_B,
  JUMP, NOP0, NOP1, NOP0, NOP1,                 /* next cell */
  IFZERO,
  NOP1, NOP0, NOP1, NOP1,                       /* label 1011: finished copying */
  POP_C, POP_B, POP_A, RETURN,
  NOP1, NOP1, NOP1, NOP0,                       /* label 1110: my end */
  IFZERO };

/* ---------- THE WORLD ---------- */
static uint8_t soup[CELLS];

/* A piece of memory somebody owns. They're kept in a chain, in order, so the gaps between them are the empty memory. */
typedef struct { uint16_t start, len, prev, next; } Piece;
static Piece piece[MAXLIFE * 2 + 1];                      /* number 0 is the start of the chain */
static uint16_t freePiece[MAXLIFE * 2 + 1]; static int freePieces;

/* A species = everybody with exactly the same instructions */
typedef struct { uint32_t id, children, bornAt; uint16_t len, alive, most; uint8_t hue, parasite; } Species;
#define KINDS 4096
static Species kind[KINDS];

typedef struct {
  uint32_t childless;                                     /* steps since my last child */
  uint16_t me, child;                                     /* my memory, and my unborn child's (0 = none) */
  uint16_t a, b, c, d, ip, pile[10]; uint8_t top;
  uint16_t kind, before, after, older, younger;           /* chains: whose turn is next, and who's oldest */
  uint16_t copied, borrowed;                              /* cells copied for this child, and how many using someone ELSE'S code */
  uint16_t lender;                                        /* where that borrowed code was */
} Life;
static Life life[MAXLIFE + 1];
static uint16_t freeLife[MAXLIFE + 1]; static int freeLives;
static int alive, turn, oldest, youngest;

static uint32_t millions, steps;                          /* how many steps the world has run: millions, and the rest */
static uint32_t births, deaths, rays;
static int kinds;

static uint32_t dice = 2463534242u;
static uint32_t roll(uint32_t n) { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (uint32_t)(((uint64_t)dice * n) >> 32); }

/* ---------- EVENTS: the story so far, for the page ---------- */
enum { E_START, E_PARASITES, E_IMMUNE, E_SMALLEST, E_LONGEST, E_RULER, E_EXTINCT };
typedef struct { uint32_t when, id; uint16_t len; uint8_t what, hue, parasite; } Event;
static Event event[40]; static int events;
static uint32_t lived;                                    /* seconds this world has existed */
static void announce(int what, Species *k) {
  if (events == 40) { memmove(event + 1, event + 2, 38 * sizeof *event); events--; }        /* always keep the very first */
  Event *e = &event[events++]; e->when = lived; e->what = what; e->id = k->id; e->len = k->len; e->hue = k->hue; e->parasite = k->parasite; }

/* ---------- MEMORY ---------- */
static int newPiece(int after, int start, int len) {
  int p = freePiece[--freePieces]; piece[p].start = start; piece[p].len = len;
  piece[p].prev = after; piece[p].next = piece[after].next; piece[piece[after].next].prev = p; piece[after].next = p; return p; }
static void dropPiece(int p) { piece[piece[p].prev].next = piece[p].next; piece[piece[p].next].prev = piece[p].prev; freePiece[freePieces++] = p; }
static int gapStart(int p) { return p ? piece[p].start + piece[p].len : 0; }                /* the empty space just after piece p */
static int gapSize(int p) { int n = piece[p].next; return (n ? piece[n].start : CELLS) - gapStart(p); }

/* ---------- SPECIES ---------- */
static int findKind(int start, int len, int parent) {
  uint32_t h = 2166136261u; int i, k;
  for (i = 0; i < len; i++) h = (h ^ soup[start + i]) * 16777619u;
  h ^= len; if (!h) h = 1;
  for (k = h % KINDS, i = 0; i < KINDS; i++, k = (k + 1) % KINDS) { if (kind[k].id == h && kind[k].alive) return k; if (!kind[k].id) break; }
  /* new species. It may reuse the spot of an extinct one */
  for (k = h % KINDS; kind[k].alive; k = (k + 1) % KINDS) ;
  memset(&kind[k], 0, sizeof kind[k]);
  kind[k].id = h; kind[k].len = len; kind[k].bornAt = lived; kinds++;
  if (parent >= 0) { kind[k].hue = kind[parent].hue + roll(13) - 6; kind[k].parasite = kind[parent].parasite; }     /* children look like their parents */
  else kind[k].hue = 128;
  return k; }

/* ---------- BEING BORN AND DYING ---------- */
static void enterQueue(int i) {                            /* new programs go last in the turn chain and are the youngest */
  if (!alive) { life[i].before = life[i].after = i; turn = i; }
  else { int b = life[turn].before; life[i].before = b; life[i].after = turn; life[b].after = i; life[turn].before = i; }
  life[i].older = youngest; life[i].younger = 0; if (youngest) life[youngest].younger = i; else oldest = i; youngest = i; }

static void hatch(int p, int parentKind) {
  int i = freeLife[--freeLives], k; Life *l = &life[i];
  memset(l, 0, sizeof *l); l->me = p; l->ip = piece[p].start;
  k = l->kind = findKind(piece[p].start, piece[p].len, parentKind);
  enterQueue(i); alive++; births++;
  if (++kind[k].alive > kind[k].most) kind[k].most = kind[k].alive; }

static void die(int i) {
  Life *l = &life[i];
  if (l->child) dropPiece(l->child);
  dropPiece(l->me);
  if (l->older) life[l->older].younger = l->younger; else oldest = l->younger;
  if (l->younger) life[l->younger].older = l->older; else youngest = l->older;
  life[l->before].after = l->after; life[l->after].before = l->before; if (turn == i) turn = l->after;
  if (!--kind[l->kind].alive) { kinds--; }
  l->me = 0; alive--; deaths++; freeLife[freeLives++] = i; }

/* Making a mistake moves you one place closer to death. Having a child moves you one place back. */
static void swapAge(int o, int y) {                         /* o is just older than y */
  int before = life[o].older, after = life[y].younger;
  life[y].older = before; life[y].younger = o; life[o].older = y; life[o].younger = after;
  if (before) life[before].younger = y; else oldest = y;
  if (after) life[after].older = o; else youngest = o; }
static void mistake(int i) { if (life[i].older) swapAge(life[i].older, i); }
static void success(int i) { if (life[i].younger) swapAge(i, life[i].younger); }

static int makeRoom(int i, int len) {                       /* find empty memory near program i. None left? The oldest ones die until there is */
  int f = life[i].me, b = piece[f].prev, tries;
  for (tries = 0; tries < 2 * alive + 2; tries++) {
    if (f >= 0) { if (gapSize(f) >= len) return newPiece(f, gapStart(f), len); f = piece[f].next; if (!f) f = -1; }
    if (b >= 0) { if (gapSize(b) >= len) return newPiece(b, gapStart(b) + gapSize(b) - len, len); b = b ? piece[b].prev : -1; }
    if (f < 0 && b < 0) break; }
  while (alive > 1) {
    int o = oldest; if (o == i) o = life[o].younger;
    int p = piece[life[o].me].prev; if (p && p == life[o].child) p = piece[p].prev;
    int c = life[o].child ? piece[life[o].child].prev : -1; if (c >= 0 && c == life[o].me) c = p;
    die(o);
    if (gapSize(p) >= len) return newPiece(p, gapStart(p), len);
    if (c >= 0 && gapSize(c) >= len) return newPiece(c, gapStart(c), len); }
  return 0; }

/* ---------- LABELS: find the nearest place with the opposite pattern of 0s and 1s ---------- */
static int labelLen(uint16_t at) { int n = 0; while (n < 10 && soup[(uint16_t)(at + n)] <= NOP1) n++; return n; }
static int looked;                                          /* how far the last search went. Looking far away uses up some of your turn */
static int search(uint16_t at, int n, int dir) {            /* dir: 1 ahead, -1 back, 0 both. Answers the cell just after the label, or -1 */
  int d, j; uint8_t want = !soup[at];
  for (d = 1; d < REACH; d++) {
    uint16_t p; looked = d;
    if (dir >= 0) { p = at + n + d - 1; if (soup[p] == want) { for (j = 1; j < n && soup[(uint16_t)(p + j)] == !soup[(uint16_t)(at + j)]; j++) ; if (j == n) return (uint16_t)(p + n); } }
    if (dir <= 0) { p = at - d; if (soup[p] == want) { for (j = 1; j < n && soup[(uint16_t)(p + j)] == !soup[(uint16_t)(at + j)]; j++) ; if (j == n) return (uint16_t)(p + n); } } }
  return -1; }

/* ---------- IS IT A PARASITE? ----------
   A parasite copies itself using the code of a different, clearly bigger program.
   (Twins often run each other's identical code by accident. That's not being a parasite.) */
static int bigger(Life *l) {
  int me = l->me, p, n, owner = 0;
  for (p = me, n = 0; n < 40 && !owner; n++) { p = piece[p].next; if (p && l->lender >= piece[p].start && l->lender < piece[p].start + piece[p].len) owner = p; }
  for (p = me, n = 0; n < 40 && !owner; n++) { p = piece[p].prev; if (p && l->lender >= piece[p].start && l->lender < piece[p].start + piece[p].len) owner = p; }
  return owner && piece[owner].len * 4 > piece[me].len * 5; }

/* ---------- ONE TURN: run a program for a little while ---------- */
static int slipIn = SLIP, badCopyIn = COPY_ERROR;
static int inside(int p, uint16_t at) { return p && at >= piece[p].start && at < piece[p].start + piece[p].len; }

static void run(int i, int n) {
  Life *l = &life[i]; if ((steps += n) >= 1000000) { steps -= 1000000; millions++; }
  while (n-- > 0) {
    uint16_t here = l->ip; int op = soup[here], slip = 0, t, f;
    l->ip++;
    if (!--slipIn) { slipIn = 1 + roll(SLIP * 2); slip = roll(2) ? 1 : -1; }
    switch (op) {
      case FLIP: l->c ^= 1; l->c += slip; break;            case DOUBLE: l->c = (l->c << 1) + slip; break;
      case ZERO: l->c = slip; break;                        case IFZERO: if (l->c != 0) l->ip++; break;
      case C_IS_A_MINUS_B: l->c = l->a - l->b + slip; break; case A_MINUS_C: l->a -= l->c + slip; break;
      case INC_A: l->a += 1 + slip; break;                  case INC_B: l->b += 1 + slip; break;
      case DEC_C: l->c -= 1 + slip; break;                  case INC_C: l->c += 1 + slip; break;
      case PUSH_A: case PUSH_B: case PUSH_C: case PUSH_D: if (l->top < 10) l->pile[l->top++] = (&l->a)[op - PUSH_A]; else mistake(i); break;
      case POP_A: case POP_B: case POP_C: case POP_D: if (l->top) (&l->a)[op - POP_A] = l->pile[--l->top]; else mistake(i); break;
      case RETURN: if (l->top) l->ip = l->pile[--l->top]; else mistake(i); break;
      case D_IS_C: l->d = l->c + slip; break;               case B_IS_A: l->b = l->a + slip; break;
      case JUMP: case JUMP_BACK: case CALL:
        t = labelLen(l->ip);
        if (op == CALL) { if (l->top < 10) l->pile[l->top++] = l->ip + t; else mistake(i); }
        if (!t) break;
        f = search(l->ip, t, op == JUMP_BACK ? -1 : 0); n -= looked / 16;
        if (f < 0) { mistake(i); l->ip += t; } else l->ip = f;
        break;
      case FIND: case FIND_BACK: case FIND_AHEAD:
        t = labelLen(l->ip); if (!t) { mistake(i); break; }
        f = search(l->ip, t, op == FIND ? 0 : op == FIND_BACK ? -1 : 1); l->ip += t; n -= looked / 16;
        if (f < 0) mistake(i); else { l->a = f + slip; l->c = t; }
        break;
      case COPY:
        if (inside(l->child, l->a) || inside(l->me, l->a)) {
          uint8_t v = soup[l->b];
          if (!--badCopyIn) { badCopyIn = 1 + roll(COPY_ERROR * 2); v = roll(32); }        /* a copying mistake: this is where new life comes from */
          soup[l->a] = v;
          if (inside(l->child, l->a)) { l->copied++; if (!inside(l->me, here)) { l->borrowed++; l->lender = here; } }
        } else mistake(i);
        break;
      case GET_MEMORY:
        if (l->child) { dropPiece(l->child); l->child = 0; }
        if (l->c < SMALLEST || l->c > 3 * piece[l->me].len || l->c > 2000 || freePieces < 4) { mistake(i); break; }
        l->child = makeRoom(i, l->c); l->copied = l->borrowed = 0;
        if (l->child) l->a = piece[l->child].start; else mistake(i);
        break;
      case BIRTH:
        if (l->child && l->copied * 10 >= piece[l->child].len * 7) {
          int p = l->child, pk = l->kind; l->child = 0;
          if (!freeLives) { int o = oldest == i ? life[i].younger : oldest; die(o); }       /* world full: the oldest makes way */
          kind[pk].children++; kind[pk].parasite = l->borrowed * 2 > l->copied && bigger(l);
          hatch(p, pk); success(i); life[i].childless = 0;
        } else mistake(i);
        break; } } }

/* ---------- SEASONS ----------
   Summer: everyone gets the same length of turn, so small quick programs do best.
   Winter: big programs get longer turns, so it pays to be big.
   The year never stops, so nobody can ever be perfect for long. */
static uint32_t YEAR = 3000;                                /* million steps in a year */
static int WARM = 0, COLD = 150;                            /* how much size counts, in percent, in midsummer and midwinter */
static int winter(void) {                                   /* 0 = midsummer, 100 = midwinter, sliding smoothly between them */
  uint32_t t = millions % YEAR * 100 / YEAR; return t < 50 ? t * 2 : 200 - t * 2; }
static void everybodyOnce(void) {                           /* one round of turns, plus cosmic rays */
  static int rayIn = COSMIC_RAY; int n = alive, power = WARM + (COLD - WARM) * winter() / 100;
  while (n-- > 0 && alive) {
    int i = turn, share = 40 + (piece[life[i].me].len - 40) * power / 100; if (share < 5) share = 5;
    turn = life[i].after; run(i, share); rayIn -= share;
    if ((life[i].childless += share) > OLD_AGE) die(i);
    if (rayIn <= 0) { rayIn += COSMIC_RAY; soup[roll(CELLS)] = roll(32); rays++; } } }

static void begin(void) {
  int i; alive = oldest = youngest = turn = kinds = 0; memset(kind, 0, sizeof kind); memset(life, 0, sizeof life);
  for (i = 0; i < CELLS; i++) soup[i] = roll(32);
  freePieces = freeLives = 0; piece[0].prev = piece[0].next = 0;
  for (i = MAXLIFE * 2; i > 0; i--) freePiece[freePieces++] = i;
  for (i = MAXLIFE; i > 0; i--) freeLife[freeLives++] = i; }
static void plant(const uint8_t *code, int len, int at) {   /* put a program into empty memory */
  int p = 0; while (piece[p].next && piece[piece[p].next].start <= at) p = piece[p].next;
  if (gapStart(p) > at || gapStart(p) + gapSize(p) < at + len) return;
  memcpy(soup + at, code, len); hatch(newPiece(p, at, len), -1); }

#ifdef TEST
static void check(void) {                                   /* is the world's bookkeeping still right? */
  int p, end = 0, n = 0, owned = 0, i; for (p = piece[0].next; p; p = piece[p].next) { if (piece[p].start < end) { printf("OVERLAP!\n"); exit(1); } end = piece[p].start + piece[p].len; n++; }
  for (i = 1; i <= MAXLIFE; i++) if (life[i].me) owned += 1 + !!life[i].child;
  if (n != owned || end > CELLS) { printf("LOST PIECES %d %d\n", n, owned); exit(1); } }
int main(int argc, char **argv) {
  int r, k; double goal = atof(argv[1]); if (argc > 2) dice = atoi(argv[2]) * 7919 + 1; if (argc > 3) YEAR = atoi(argv[3]); if (argc > 4) WARM = atoi(argv[4]); if (argc > 5) COLD = atoi(argv[5]); int rows = argc > 6 ? atoi(argv[6]) : 20;
  begin(); plant(adam, 80, 30000); double next = 0, gap = goal / rows; clock_t t = clock();
  int ends = 0; while (millions < goal) { if (!alive) { ends++; plant(adam, 80, 30000); } everybodyOnce();
    if (millions >= next) { next += gap; check(); long size = 0; int par = 0, best[4] = {0}, j;
      for (k = 0; k < KINDS; k++) if (kind[k].alive) { size += kind[k].alive * kind[k].len; if (kind[k].parasite) par += kind[k].alive;
        for (j = 0; j < 4; j++) if (!kind[best[j]].alive || kind[k].alive > kind[best[j]].alive) { memmove(best + j + 1, best + j, (3 - j) * sizeof(int)); best[j] = k; break; } }
      printf("%7.0fM winter %3d alive %4d kinds %4d size %5.1f parasites %3d%% |", (double)millions, winter(), alive, kinds, (double)size / alive, par * 100 / alive);
      for (j = 0; j < 4; j++) printf(" %d%s x%d", kind[best[j]].len, kind[best[j]].parasite ? "P" : "", kind[best[j]].alive); printf("\n"); } }
  printf("extinctions %d, births %u, %.1f million steps a second\n", ends, births, millions / ((double)(clock() - t) / CLOCKS_PER_SEC)); return 0; }

#else
/* =====================================================================
   RUNNING ON THE ROUTER
   ===================================================================== */
#define FOLDER   "/tmp/soup/"                               /* in memory. The page reads soup.json from here */
#ifndef SAVE
#define SAVE     "/etc/life-soup"                           /* on storage: the diary and the best survivors (about 1 KB) */
#endif
#define PAUSE    "/tmp/pongai/doom-is-on"                   /* Doom is running? Then wait */
#ifndef WORK_MS
#define WORK_MS  25                                         /* work this long... */
#define REST_MS  400                                        /* ...then rest this long (about 6% of the chip) */
#endif

static volatile int quit; static void onQuit(int n) { (void)n; quit = 1; }

/* ---------- WRITING TEXT (small, so the whole program stays small) ---------- */
static char text[4096]; static int used, file;
static void flush(void) { if (used) writeFile(file, text, used); used = 0; }
static void put(const char *t) { while (*t) { if (used == sizeof text) flush(); text[used++] = *t++; } }
static void num(uint32_t n) { char b[12]; int i = 11; b[11] = 0; do b[--i] = '0' + n % 10; while (n /= 10); put(b + i); }
static void item(const char *name, uint32_t n) { put("\""); put(name); put("\":"); num(n); put(","); }
static void list(const uint32_t *n, int count) { int i; put("["); for (i = 0; i < count; i++) { if (i) put(","); num(n[i]); } put("]"); }

/* ---------- KEEPING AN EYE ON THINGS ---------- */
static uint32_t oldSteps;                                   /* millions of steps in earlier runs, before a restart */
static uint16_t past[160][4]; static int pastLen; static uint32_t pastGap = 60, pastNext;     /* for the graph: alive, size, parasites %, winter */
static uint16_t smallest = 80, longest = 80; static uint32_t ruler, extinctions; static uint8_t infested;
static int avgSize, parasitePercent;

static void look(void) {
  uint32_t size = 0, par = 0; int k, top = -1, topPar = -1;
  for (k = 0; k < KINDS; k++) if (kind[k].alive) {
    size += (uint32_t)kind[k].alive * kind[k].len;
    if (kind[k].parasite) { par += kind[k].alive; if (topPar < 0 || kind[k].alive > kind[topPar].alive) topPar = k; }
    if (top < 0 || kind[k].alive > kind[top].alive) top = k;
    /* a record only counts once there are enough of them to show it really works */
    if (kind[k].alive >= 20 && kind[k].len < smallest) { smallest = kind[k].len; announce(E_SMALLEST, &kind[k]); }
    if (kind[k].alive >= 3 && kind[k].len >= longest + longest / 4) { longest = kind[k].len; announce(E_LONGEST, &kind[k]); } }
  if (!alive) return;
  avgSize = size / alive; parasitePercent = par * 100 / alive;
  if (!infested && parasitePercent >= 25) { infested = 1; announce(E_PARASITES, &kind[topPar]); }
  if (infested && parasitePercent < 3) { infested = 0; announce(E_IMMUNE, &kind[top]); }
  if (kind[top].alive * 2 > alive && alive > 200 && kind[top].id != ruler) { ruler = kind[top].id; announce(E_RULER, &kind[top]); }
  if (lived >= pastNext) {
    pastNext = lived + pastGap;
    if (pastLen == 160) { int i; for (i = 0; i < 80; i++) memcpy(past[i], past[i * 2], sizeof past[0]); pastLen = 80; pastGap *= 2; }     /* full? keep every other one */
    uint16_t *h = past[pastLen++]; h[0] = alive; h[1] = avgSize; h[2] = parasitePercent; h[3] = winter(); } }

static void writePage(void) {
  static uint16_t row[KINDS], example[KINDS]; int i, j, k, rows = 0, first;
  file = openFile(FOLDER "soup.new", O_WRONLY | O_CREAT | O_TRUNC); if (file < 0) return;
  put("{"); item("lived", lived); item("steps", oldSteps + millions); item("alive", alive); item("kinds", kinds);
  item("size", avgSize); item("parasites", parasitePercent); item("winter", winter()); item("growing", millions % YEAR < YEAR / 2);
  item("births", births); item("smallest", smallest); item("longest", longest); item("extinctions", extinctions); item("gap", pastGap);
  for (i = 1; i <= MAXLIFE; i++) if (life[i].me) example[life[i].kind] = piece[life[i].me].start;
  put("\n\"species\":[");                                  /* [id, length, alive, children, hue, parasite, born at, "instructions"] */
  for (k = 0; k < KINDS; k++) if (kind[k].alive) {
    uint32_t v[7] = { kind[k].id, kind[k].len, kind[k].alive, kind[k].children, kind[k].hue, kind[k].parasite, kind[k].bornAt };
    if (rows) put(",\n"); row[k] = rows++; list(v, 7);
    if (kind[k].len <= 120 && kind[k].alive >= 3) {     /* send the code only for the commoner ones, to keep the file small */
      char c[2] = { 0, 0 }; used--; put(",\""); for (j = 0; j < kind[k].len; j++) { c[0] = "0123456789abcdefghijklmnopqrstuv"[soup[example[k] + j] & 31]; put(c); } put("\"]"); } }
  put("],\n\"map\":[");                                    /* for each living program: where it starts, and which species (row number above) */
  first = 1;
  for (i = 1; i <= MAXLIFE; i++) if (life[i].me) { if (!first) put(","); first = 0; num(piece[life[i].me].start); put(","); num(row[life[i].kind]); }
  put("],\n\"story\":[");
  for (i = 0; i < events; i++) { uint32_t v[6] = { event[i].when, event[i].what, event[i].id, event[i].len, event[i].hue, event[i].parasite }; if (i) put(","); list(v, 6); }
  put("],\n\"past\":[");
  for (i = 0; i < pastLen; i++) { uint32_t v[4] = { past[i][0], past[i][1], past[i][2], past[i][3] }; if (i) put(","); list(v, 4); }
  put("]}\n"); flush(); closeFile(file); renameFile(FOLDER "soup.new", FOLDER "soup.json"); }

/* ---------- SAVING: the diary, plus one of each of the most common species (so a restart doesn't undo evolution) ---------- */
#define SEEDS 4
static struct { uint32_t version, lived, steps, births, extinctions, ruler, pastGap; uint16_t smallest, longest, seedLen[SEEDS]; uint8_t infested, events; Event event[40]; uint8_t seed[SEEDS][128]; } keep;
static void save(void) {
  int s, i, k, f; uint16_t done[SEEDS] = { 0 };
  memset(&keep, 0, sizeof keep); keep.version = 1; keep.lived = lived; keep.steps = oldSteps + millions; keep.births = births; keep.extinctions = extinctions;
  keep.ruler = ruler; keep.smallest = smallest; keep.longest = longest; keep.infested = infested; keep.events = events; memcpy(keep.event, event, sizeof event);
  for (s = 0; s < SEEDS; s++) {
    int best = -1;
    for (k = 0; k < KINDS; k++) if (kind[k].alive && kind[k].len <= 128 && (best < 0 || kind[k].alive > kind[best].alive)) { for (i = 0; i < s; i++) if (done[i] == k + 1) break; if (i == s) best = k; }
    if (best < 0) break;
    done[s] = best + 1; keep.seedLen[s] = kind[best].len;
    for (i = 1; i <= MAXLIFE; i++) if (life[i].me && life[i].kind == best) { memcpy(keep.seed[s], soup + piece[life[i].me].start, kind[best].len); break; } }
  deleteFile(SAVE); f = openFile(SAVE, O_WRONLY | O_CREAT | O_TRUNC); if (f < 0) return;
  i = writeFile(f, &keep, sizeof keep); closeFile(f); if (i != sizeof keep) deleteFile(SAVE); }                /* didn't fit? half a save is no use */

static void load(void) {
  int s, i, f = openFile(SAVE, O_RDONLY);
  if (f >= 0) { i = readFile(f, &keep, sizeof keep); closeFile(f); if (i != sizeof keep || keep.version != 1) memset(&keep, 0, sizeof keep); }
  plant(adam, sizeof adam, 30000);
  if (!keep.version) { announce(E_START, &kind[life[turn].kind]); return; }
  lived = keep.lived; oldSteps = keep.steps; births = keep.births; extinctions = keep.extinctions; ruler = keep.ruler; smallest = keep.smallest; longest = keep.longest;
  infested = keep.infested; events = keep.events; memcpy(event, keep.event, sizeof event);
  for (s = 0; s < SEEDS; s++) if (keep.seedLen[s] >= SMALLEST && keep.seedLen[s] <= 128) for (i = 0; i < 5; i++) plant(keep.seed[s], keep.seedLen[s], 2000 + s * 12000 + i * 300); }

int main(void) {
  uint32_t last = now(), nextLook = 0, nextSave = 86400000, clock = 0;
  bePolite(); whenToldTo(15, onQuit); whenToldTo(2, onQuit);                 /* 15 = "please stop", 2 = Ctrl+C */
  file = openFile("/dev/urandom", O_RDONLY); readFile(file, &dice, 4); closeFile(file); if (!dice) dice = 1;
  makeFolder(FOLDER); begin(); load();
#ifdef RACE                                                  /* only for timing: run this many million steps, then stop */
  dice = 77; begin(); plant(adam, sizeof adam, 30000); while (millions < RACE) { if (!alive) plant(adam, sizeof adam, 30000); everybodyOnce(); } return kinds & 127;
#endif
  while (!quit) {
    uint32_t t = now(), passed;
    if (exists(PAUSE)) { rest(3000); last = now(); continue; }
    while (now() - t < WORK_MS) {
      if (!alive) { extinctions++; plant(adam, sizeof adam, 30000); if (alive) announce(E_EXTINCT, &kind[life[turn].kind]); }       /* everyone's gone: start again */
      everybodyOnce(); }
    rest(REST_MS);
    passed = now() - last; last += passed; clock += passed; while (clock >= 1000) { clock -= 1000; lived++; }
    nextLook += passed; if (nextLook >= 4000) { nextLook = 0; look(); writePage(); }
    if (nextSave <= passed) { nextSave = 86400000; save(); } else nextSave -= passed; }
  save(); return 0; }
#endif
