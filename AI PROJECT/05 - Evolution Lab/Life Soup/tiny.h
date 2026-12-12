/* =====================================================================
   TINY SYSTEM
   Normally a C program carries a library with it, for opening files, telling the time and so on.
   That library took up 9 KB, and this router hardly has any room. So here are just the bits the soup
   needs, asking the router's system (Linux) directly. Each request has a number.
   ===================================================================== */
#include <stdint.h>

enum { O_RDONLY = 0, O_WRONLY = 1, O_CREAT = 0x100, O_TRUNC = 0x200 };      /* how to open a file: to read, to write, make it if missing, empty it first */

static long ask(long number, long a, long b, long c, long d) {
  register long v0 __asm__("$2") = number, a0 __asm__("$4") = a, a1 __asm__("$5") = b, a2 __asm__("$6") = c, a3 __asm__("$7") = d;
  __asm__ volatile("syscall" : "+r"(v0), "+r"(a3) : "r"(a0), "r"(a1), "r"(a2)
                   : "$1", "$3", "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "$25", "hi", "lo", "memory");
  return a3 ? -1 : v0; }                                  /* the system sets a3 when something went wrong */

static int  openFile(const char *name, int how)           { return ask(4005, (long)name, how, 0644, 0); }
static int  readFile(int f, void *to, int size)           { return ask(4003, f, (long)to, size, 0); }
static int  writeFile(int f, const void *from, int size)  { return ask(4004, f, (long)from, size, 0); }
static void closeFile(int f)                              { ask(4006, f, 0, 0, 0); }
static void deleteFile(const char *name)                  { ask(4010, (long)name, 0, 0, 0); }
static void renameFile(const char *from, const char *to)  { ask(4038, (long)from, (long)to, 0, 0); }
static void makeFolder(const char *name)                  { ask(4039, (long)name, 0755, 0, 0); }
static int  exists(const char *name)                      { return ask(4033, (long)name, 0, 0, 0) == 0; }
static void bePolite(void)                                { ask(4034, 19, 0, 0, 0); }          /* everything else on the router goes first */
static uint32_t now(void)  { long t[2]; ask(4263, 1, (long)t, 0, 0); return (uint32_t)t[0] * 1000u + t[1] / 1000000; }      /* thousandths of a second */
static void rest(int ms)   { long t[2] = { ms / 1000, ms % 1000 * 1000000L }; ask(4166, (long)t, 0, 0, 0); }
static void whenToldTo(int signal, void (*doThis)(int)) { struct { uint32_t flags; void (*what)(int); uint32_t mask[4]; } s = { 0, doThis, { 0 } }; ask(4194, signal, (long)&s, 0, 16); }

/* Copying and clearing memory */
void *memcpy(void *to, const void *from, unsigned n)  { char *t = to; const char *f = from; while (n--) { *t++ = *f++; __asm__ volatile(""); } return to; }
void *memmove(void *to, const void *from, unsigned n) { char *t = to; const char *f = from; if (t < f) return memcpy(to, from, n); while (n--) { t[n] = f[n]; __asm__ volatile(""); } return to; }
void *memset(void *to, int v, unsigned n)             { char *t = to; while (n--) { *t++ = v; __asm__ volatile(""); } return to; }

/* Where the router starts running the program */
int main(void);
__attribute__((used, noreturn)) void tinyStart(void) { ask(4001, main(), 0, 0, 0); for (;;) ; }
__asm__(".set push\n.set noreorder\n.globl __start\n__start:\n addiu $29,$29,-32\n addiu $8,$0,-8\n and $29,$29,$8\n jal tinyStart\n nop\n.set pop\n");
