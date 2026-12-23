// bank_probe BANK.sf2 PRESET KEY VEL SECONDS OUT.wav   -> plays one note (note-off at 80% of SECONDS)
#define TSF_IMPLEMENTATION
#include "../app/src/main/cpp/tsf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
  if (argc < 7) { fprintf(stderr, "usage\n"); return 1; }
  tsf *f = tsf_load_filename(argv[1]); if (!f) { fprintf(stderr, "load failed\n"); return 2; }
  int preset = atoi(argv[2]), key = atoi(argv[3]); float vel = atoi(argv[4]) / 127.0f; float secs = atof(argv[5]);
  if (preset >= tsf_get_presetcount(f)) { fprintf(stderr, "no preset\n"); return 3; }
  tsf_set_output(f, TSF_STEREO_INTERLEAVED, 44100, 0);
  tsf_note_on(f, preset, key, vel);
  int n = (int)(secs * 44100); float *buf = (float *)calloc(n * 2, sizeof(float));
  int off = (int)(n * 0.8);
  tsf_render_float(f, buf, off, 0);
  tsf_note_off(f, preset, key);
  tsf_render_float(f, buf + off * 2, n - off, 0);
  FILE *o = fopen(argv[6], "wb"); short *s = (short *)malloc(n * 4);
  for (int i = 0; i < n * 2; i++) { float x = buf[i] * 32767; s[i] = (short)(x > 32767 ? 32767 : (x < -32768 ? -32768 : x)); }
  unsigned ds = n * 4, rate = 44100, br = 44100 * 4; unsigned short fmt = 1, ch = 2, ba = 4, bits = 16; unsigned fl = 16, riff = 36 + ds;
  fwrite("RIFF", 1, 4, o); fwrite(&riff, 4, 1, o); fwrite("WAVEfmt ", 1, 8, o); fwrite(&fl, 4, 1, o); fwrite(&fmt, 2, 1, o); fwrite(&ch, 2, 1, o);
  fwrite(&rate, 4, 1, o); fwrite(&br, 4, 1, o); fwrite(&ba, 2, 1, o); fwrite(&bits, 2, 1, o); fwrite("data", 1, 4, o); fwrite(&ds, 4, 1, o); fwrite(s, 4, n, o); fclose(o);
  if (argc > 7) for (int i = 0; i < tsf_get_presetcount(f); i++) printf("%d %s\n", i, tsf_get_presetname(f, i));
  return 0;
}
