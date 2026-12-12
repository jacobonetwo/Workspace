/* =====================================================================
   DOOM ON THE ROUTER - SPEED AND MEMORY TEST (no picture, no controls)
   Doom calls the DG_... functions below whenever it needs the outside
   world: "here's a finished picture", "what time is it?", "any buttons?"
   ===================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "doomgeneric.h"
#include "i_video.h"
#include "doomkeys.h"

static unsigned frames, startedAt;
uint32_t DG_GetTicksMs(void);

/* Print how much real RAM this program is using (Linux keeps count for us) */
static void report(const char *when) {
  char line[128]; FILE *f = fopen("/proc/self/status", "r");
  printf("[%s] picture %u, CPU time %.1f s\n", when, frames, (double)clock() / CLOCKS_PER_SEC);
  while (f && fgets(line, sizeof line, f))
    if (!strncmp(line, "VmRSS", 5) || !strncmp(line, "VmHWM", 5)) printf("   %s", line);
  if (f) fclose(f);
  fflush(stdout); }

/* Save one picture so we can check on the PC that Doom really drew something */
static void save_picture(const char *path) {
  FILE *f = fopen(path, "wb"); int i; if (!f) return;
  fprintf(f, "P6\n%d %d\n255\n", DOOMGENERIC_RESX, DOOMGENERIC_RESY);
  for (i = 0; i < DOOMGENERIC_RESX * DOOMGENERIC_RESY; i++) {
    struct color c = colors[DG_ScreenBuffer[i]]; fputc(c.r, f); fputc(c.g, f); fputc(c.b, f); }
  fclose(f); }

void DG_Init(void) {
  /* If the router runs out of memory, Linux must stop Doom first, never the Wi-Fi */
  FILE *f = fopen("/proc/self/oom_score_adj", "w");
  if (!f || fprintf(f, "1000") < 0 || fclose(f)) { printf("Could not set the safety switch, stopping.\n"); exit(1); }
  nice(10);                                             /* the router's own work goes first */
  report("start"); }

void DG_DrawFrame(void) {
  frames++;
  if (frames == 1) { report("first picture"); startedAt = DG_GetTicksMs(); }
  /* FRAMES=number: stop after that many pictures and print the score */
  if (getenv("FRAMES") && frames == (unsigned)atoi(getenv("FRAMES"))) {
    float seconds = (DG_GetTicksMs() - startedAt) / 1000.0f; report("finished");
    printf("RESULT %.1f pictures a second, using %.0f%% of the chip\n", frames / seconds, 100.0f * clock() / CLOCKS_PER_SEC / seconds); fflush(stdout); _exit(0); }
  if (frames % 500 == 0) report("playing");
  /* SHOT=folder saves pictures 1, 101, 201 ... up to 1401 */
  if (getenv("SHOT") && frames % 100 == 1 && frames < 1500) { char p[80]; snprintf(p, sizeof p, "%s/%u.ppm", getenv("SHOT"), frames); save_picture(p); } }

uint32_t DG_GetTicksMs(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000u + t.tv_nsec / 1000000; }
void DG_SleepMs(uint32_t ms) { usleep(ms * 1000); }

/* A simple robot player: types the can't-die cheat, then runs, turns, shoots and opens doors. (ROBOT=1) */
int DG_GetKey(int *pressed, unsigned char *key) {
  static const char cheat[] = "iddqd"; static unsigned step, last = 9999; static int held;
  if (!getenv("ROBOT") || frames < 20) return 0;
  if (step < 10) { *key = cheat[step / 2]; *pressed = !(step % 2); step++; return 1; }
  if (!held) { held = 1; *key = KEY_UPARROW; *pressed = 1; return 1; }                   /* always run forward */
  if (frames / 10 == last) return 0;
  last = frames / 10;                                                                    /* every 10 pictures, do one thing */
  switch (last % 8) {
    case 0: *key = KEY_FIRE; *pressed = 1; return 1;   case 1: *key = KEY_FIRE; *pressed = 0; return 1;
    case 2: *key = KEY_USE;  *pressed = 1; return 1;   case 3: *key = KEY_USE;  *pressed = 0; return 1;
    case 4: *key = (last / 8) % 3 ? KEY_RIGHTARROW : KEY_LEFTARROW; *pressed = 1; return 1;
    case 5: *key = (last / 8) % 3 ? KEY_RIGHTARROW : KEY_LEFTARROW; *pressed = 0; return 1; }
  return 0; }
void DG_SetWindowTitle(const char *title) { (void)title; }
int  main(int argc, char **argv) { doomgeneric_Create(argc, argv); for (;;) doomgeneric_Tick(); }
