// studio_test style seed seconds out.wav [volume]  — renders a Studio song and prints stats
#include "../app/src/main/cpp/studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
extern int gStudioMute, gStudioNoShape; void st_debug_dump(int, uint32_t);
int main(int argc, char **argv) {
  if (getenv("NOSHAPE")) gStudioNoShape = 1;
  if (getenv("MUTE")) gStudioMute = atoi(getenv("MUTE"));
  if (getenv("DUMP")) { st_debug_dump(atoi(argv[1]), (uint32_t)atoll(argv[2])); return 0; }
  if (getenv("MIDI")) { static unsigned char buf[1<<20]; int n = st_midi(atoi(argv[1]), (uint32_t)atoll(argv[2]), buf, sizeof buf); FILE *m = fopen(getenv("MIDI"), "wb"); fwrite(buf, 1, n, m); fclose(m); }
  if (argc < 5) { printf("usage: studio_test style seed seconds out.wav [vol]\n"); return 1; }
  int style = atoi(argv[1]); uint32_t seed = (uint32_t)atoll(argv[2]); int secs = atoi(argv[3]); int vol = argc > 5 ? atoi(argv[5]) : 128;
  if (!st_load_font("/home/claude/assets/GeneralUser-GS.sf2")) { puts("font load failed"); return 2; }
  if (getenv("PREMIUM")) printf("premium %d\n", (int)st_load_premium(getenv("PREMIUM")));
  st_init(0); st_set_volume(0, vol);
  if (getenv("STAGE")) { int w = 100, sp = 100, tn = 0; sscanf(getenv("STAGE"), "%d,%d,%d", &w, &sp, &tn); st_set_stage(0, w, sp, tn); }
  int full = st_song_seconds(style, seed);
  if (secs <= 0) secs = full;
  st_start(0, style, seed, false);
  uint32_t total = (uint32_t)secs * 44100; std::vector<int16_t> b(2 * 1000);
  FILE *f = fopen(argv[4], "wb"); uint32_t bytes = total * 4, riff = 36 + bytes, sr = 44100, br = 44100 * 4, fl = 16; uint16_t one = 1, two = 2, four = 4, sx = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fl, 4, 1, f); fwrite(&one, 2, 1, f); fwrite(&two, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&four, 2, 1, f); fwrite(&sx, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
  double e = 0; long cnt = 0; int peak = 0, clip = 0;
  for (uint32_t d = 0; d < total; d += 1000) {
    int n = total - d < 1000 ? total - d : 1000; st_render(0, b.data(), n); fwrite(b.data(), 2, n * 2, f);
    for (int i = 0; i < n * 2; i++) { int v = abs(b[i]); if (v > peak) peak = v; if (v >= 32000) clip++; e += (double)b[i] * b[i]; cnt++; }
  }
  fclose(f);
  int32_t info[10]; st_info(0, info);
  printf("%s seed=%u key=%d bpm=%d songlen=%ds rms=%.0f peak=%d clip=%d\n", st_style_name(style), seed, info[2], info[3], full, sqrt(e / cnt), peak, clip);
}
