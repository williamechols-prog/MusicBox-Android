// render_wav style seconds seed out.wav [volume]   (stereo 16-bit, 44.1 kHz, like the app's export)
#include "../app/src/main/cpp/engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
int main(int argc, char **argv) {
  if (argc < 5) { printf("usage: render_wav style seconds seed out.wav [volume]\n"); return 1; }
  int style = atoi(argv[1]); int secs = atoi(argv[2]); uint32_t seed = (uint32_t)atoll(argv[3]);
  cb_init(0); cb_set_volume(0, argc > 5 ? atoi(argv[5]) : 170); cb_start(0, style, seed, false);
  uint32_t total = secs * 44100, bytes = total * 4, riff = 36 + bytes, sr = 44100, br = 44100 * 4, fl = 16;
  uint16_t one = 1, two = 2, four = 4, sixteen = 16;
  FILE *f = fopen(argv[4], "wb");
  fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fl, 4, 1, f);
  fwrite(&one, 2, 1, f); fwrite(&two, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f);
  fwrite(&four, 2, 1, f); fwrite(&sixteen, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
  std::vector<int16_t> b(2048);
  for (uint32_t done = 0; done < total; done += 1024) {
    int n = total - done < 1024 ? total - done : 1024;
    cb_render(0, b.data(), n);
    for (int i = 0; i < n; i++) { long left = (long)total - (done + i); if (left < 3 * 44100) { float g = left / (3.0f * 44100); b[2*i] = (int16_t)(b[2*i] * g); b[2*i+1] = (int16_t)(b[2*i+1] * g); } }
    fwrite(b.data(), 2, n * 2, f);
  }
  fclose(f);
  printf("%s %s in %s\n", argv[4], cb_style_name(style), "done");
}
