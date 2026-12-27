// Stress test for the Studio engine: determinism, switching, auto mode, extreme volume.
#include "../app/src/main/cpp/studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <math.h>
static uint64_t fnv(const int16_t *p, int n, uint64_t h) { for (int i = 0; i < n; i++) { h ^= (uint16_t)p[i]; h *= 1099511628211ull; } return h; }
int main() {
  if (!st_load_font("/home/claude/assets/GeneralUser-GS.sf2")) { puts("font fail"); return 1; }
  if (getenv("PREMIUM")) printf("premium %d\n", st_load_premium(getenv("PREMIUM")) ? 1 : 0);
  int fails = 0, N = st_style_count();
  std::vector<int16_t> b(2 * 777);
  // 1. same recipe -> same notes (MIDI bytes) and nearly identical audio however it is chunked
  static uint8_t m1[1 << 20], m2[1 << 20];
  for (int s2 = 0; s2 < 2 * N; s2++) {
    int s = (s2 % N) | (s2 >= N ? 32 : 0);   // every style, played by Studio and by Retro Synth
    int n1 = st_midi(s, 99, m1, sizeof m1), n2 = st_midi(s, 99, m2, sizeof m2);
    if (n1 != n2 || memcmp(m1, m2, n1)) { printf("FAIL midi determinism style %d\n", s); fails++; }
    st_init(0); st_init(1); st_set_volume(0, 200); st_set_volume(1, 200);
    st_start(0, s, 99, false); st_start(1, s, 99, false);
    std::vector<int16_t> x(2 * 40000), y(2 * 40000);
    for (int i = 0; i < 40; i++) st_render(0, &x[i * 2000], 1000);
    for (int i = 0; i < 160; i++) st_render(1, &y[i * 500], 250);
    double d = 0, e = 0; int mx = 0;
    for (int i = 0; i < 80000; i++) { double q = x[i] - y[i]; d += q * q; e += (double)x[i] * x[i]; if (abs((int)q) > mx) mx = abs((int)q); }
    if (d > e * 5e-3 + 1)   // block-rate controls (filters, vibrato) may differ a little with the chunk size; 5e-3 of the energy is far below hearing
     { printf("FAIL audio determinism style %d (diff rms %.1f, max %d)\n", s, sqrt(d / 80000), mx); fails++; }
  }
  // 2. long run with auto mode + requests + volume changes; check for clipping and silence
  st_init(0); st_set_auto(0, true); st_start(0, 0, 1, true); long clip = 0, silent = 0, frames = 0; int lastStyle = -1, changes = 0;
  for (int blk = 0; blk < 44100 * 60 * 6 / 777; blk++) {
    if (blk % 9000 == 100) st_request(0, ((blk / 9000) % N) | (((blk / 9000) & 1) ? 32 : 0), 0);
    if (blk % 5000 == 7) st_set_volume(0, (blk / 5000 * 37) % 256);
    st_render(0, b.data(), 777); frames += 777;
    int pk = 0; for (int i = 0; i < 2 * 777; i++) { int v = abs(b[i]); if (v > pk) pk = v; if (b[i] == 32767 || b[i] == -32768) clip++; }
    if (pk < 3) silent++;
    if (blk % 400 == 0) { int32_t inf[10]; st_info(0, inf); if (inf[0] != lastStyle) { lastStyle = inf[0]; changes++; } }
  }
  printf("6 min run: clip samples %ld, silent blocks %ld of %ld, style changes seen %d\n", clip, silent, frames / 777, changes);
  if (clip) fails++;
  // 3. midi export for each style
  static uint8_t mid[1 << 20];
  for (int s2 = 0; s2 < 2 * N; s2++) { int s = (s2 % N) | (s2 >= N ? 32 : 0); int n = st_midi(s, 12345 + s, mid, sizeof mid); if (n < 100 || memcmp(mid, "MThd", 4)) { printf("FAIL midi %d\n", s); fails++; } }
  printf(fails ? "FAILURES: %d\n" : "all studio tests passed\n", fails);
  return fails != 0;
}
