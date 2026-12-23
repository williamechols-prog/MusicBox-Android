#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define __not_in_flash_func(f) f
#define HOST_TEST 1
static void noteLog(int voice, int midi);
#include "../app/src/main/cpp/engine_core.inc"
static long hist[NUM_VOICES][16]; static long nn[NUM_VOICES]; static int lo[NUM_VOICES], hi[NUM_VOICES];
static void noteLog(int voice, int midi) { hist[voice][(song.step ? song.step - 1 : 0) % 16]++; nn[voice]++; if (!nn[voice]||midi<lo[voice]) lo[voice]=midi; if (midi>hi[voice]) hi[voice]=midi; }
int main(int argc, char **argv) {
  int st = atoi(argv[1]); int secs = atoi(argv[2]); initTables();
  rngState = 4242 + st; autoMode = false; startSong(st); fade = 65535; fadeDir = 0;
  for (int v = 0; v < NUM_VOICES; v++) { lo[v] = 999; hi[v] = 0; }
  int16_t l, r; for (long i = 0; i < (long)secs * SAMPLE_RATE; i++) renderFrame(&l, &r);
  static const char *vn[NUM_VOICES] = {"lead", "bass", "pad0", "pad1", "pad2", "kick", "noise", "arp", "hat"};
  printf("%s: %d bpm, layers %02x, swing %d\n step:      ", cur.name, song.bpm, song.layers, cur.swing);
  for (int k = 0; k < 16; k++) printf("%3d", k); printf("\n");
  for (int v = 0; v < NUM_VOICES; v++) { if (!nn[v]) continue; printf(" %-6s %4ld ", vn[v], nn[v]); for (int k = 0; k < 16; k++) printf("%3ld", hist[v][k]); printf("   notes %d..%d\n", lo[v], hi[v]); }
}
