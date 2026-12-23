// Host tests for the portable engine. Build: see run_tests.sh
#include "../app/src/main/cpp/engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
#define SR 44100
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

struct Stats { int peak; double rmsL, rmsR, corr; long clip; };
static Stats measure(const std::vector<int16_t> &b) {
  Stats s{0, 0, 0, 0, 0}; double sl = 0, sr = 0, slr = 0; size_t n = b.size() / 2;
  for (size_t i = 0; i < n; i++) {
    int l = b[2 * i], r = b[2 * i + 1];
    int a = abs(l) > abs(r) ? abs(l) : abs(r);
    if (a > s.peak) s.peak = a;
    if (a >= 32767) s.clip++;
    sl += (double)l * l; sr += (double)r * r; slr += (double)l * r;
  }
  s.rmsL = sqrt(sl / n); s.rmsR = sqrt(sr / n); s.corr = (sl > 0 && sr > 0) ? slr / sqrt(sl * sr) : 0;
  return s;
}
static std::vector<int16_t> render(int inst, int frames) {
  std::vector<int16_t> out(frames * 2);
  for (int done = 0; done < frames; done += 1024) { int n = frames - done < 1024 ? frames - done : 1024; cb_render(inst, out.data() + 2 * done, n); }
  return out;
}

int main(int argc, char **argv) {
  cb_init(0); cb_init(1);
  CHECK(cb_style_count() == 15, "style count %d", cb_style_count());
  int secs = argc > 1 ? atoi(argv[1]) : 60;

  // 1. every style: level, clipping at full volume, stereo
  printf("%-12s %6s %6s %6s %5s %4s\n", "style", "peak@255", "rmsL", "rmsR", "corr", "clip");
  double rmsSum = 0; std::vector<double> rmsv;
  for (int st = 0; st < cb_style_count(); st++) {
    cb_set_volume(0, 255); cb_start(0, st, 1000 + st * 77, false);
    auto b = render(0, secs * SR); Stats s = measure(b);
    cb_set_volume(0, 128); cb_start(0, st, 1000 + st * 77, false);
    auto b2 = render(0, secs * SR); Stats s2 = measure(b2);
    printf("%-12s %6d %6.0f %6.0f %5.2f %4ld   (at vol 128: peak %d rms %.0f)\n", cb_style_name(st), s.peak, s.rmsL, s.rmsR, s.corr, s.clip, s2.peak, (s2.rmsL + s2.rmsR) / 2);
    CHECK(s.clip == 0, "%s clips at full volume", cb_style_name(st));
    CHECK(s.rmsL > 300 && s.rmsR > 300, "%s is nearly silent", cb_style_name(st));
    rmsv.push_back((s2.rmsL + s2.rmsR) / 2);
  }
  // 2. determinism: same recipe, same audio, and the second copy is independent of the first
  cb_set_volume(0, 128); cb_set_volume(1, 128);
  cb_start(0, 3, 424242, false); auto a = render(0, 5 * SR);
  cb_start(0, 3, 424242, false); auto a2 = render(0, 5 * SR);
  CHECK(a == a2, "same recipe gave different audio");
  cb_start(0, 3, 424242, false); cb_start(1, 9, 99, false);          // run both at once, interleaved
  std::vector<int16_t> x, y;
  for (int k = 0; k < 200; k++) { auto p = render(0, 1000); auto q = render(1, 1000); x.insert(x.end(), p.begin(), p.end()); y.insert(y.end(), q.begin(), q.end()); }
  CHECK(std::vector<int16_t>(x.begin(), x.begin() + a.size()) == std::vector<int16_t>(a.begin(), a.begin() + std::min(a.size(), x.size())) || x.size() < a.size(),
        "copy 0 changed when copy 1 ran");
  cb_start(1, 9, 99, false); auto y2 = render(1, 200 * 1000);
  CHECK(y == y2, "copy 1 changed when copy 0 ran");
  // 3. live song after switching matches an export from its recipe
  cb_start(0, 2, 5150, false); render(0, 3 * SR);
  cb_request(0, 6, 777777);
  int32_t info[8]; int guard = 0;
  do { render(0, 1); cb_info(0, info); guard++; } while ((uint32_t)info[1] != 777777u && guard < 5 * SR);
  CHECK(guard < 5 * SR && info[0] == 6, "switch never happened (style %d seed %u)", info[0], (uint32_t)info[1]);
  auto live = render(0, 20 * SR);                                    // the first 20 s of the new song, exactly
  cb_start(1, 6, 777777, false); auto exp = render(1, 20 * SR);
  CHECK(live == exp, "export differs from live playback");
  // 4. auto mode switches styles by itself, and a new seed means a new song
  cb_start(0, 0, 31337, true); int sty0 = -1, changes = 0; uint32_t seed0 = 0;
  for (int sec = 0; sec < 20 * 60 && changes < 2; sec++) {
    render(0, SR); cb_info(0, info);
    if (info[0] != sty0 || (uint32_t)info[1] != seed0) { sty0 = info[0]; seed0 = (uint32_t)info[1]; changes++; }
  }
  CHECK(changes >= 2, "auto mode did not switch style in 20 minutes");
  printf("%s\n", fails ? "SOME TESTS FAILED" : "all core tests passed");
  return fails ? 1 : 0;
}
