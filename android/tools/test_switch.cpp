// Switching between styles and between Studio and Retro Synth through the public cb_* API.
#include "../app/src/main/cpp/engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
int main(int argc, char **argv) {
  bool font = argc < 2 || atoi(argv[1]);   // pass 0 to test with no SoundFont at all
  if (font) cb_load_font("/home/claude/assets/GeneralUser-GS.sf2");
  if (font && getenv("PREMIUM")) cb_load_premium(getenv("PREMIUM"));
  cb_init(0); cb_init(1); cb_set_volume(0, 255); cb_start(0, 3, 77, false);
  std::vector<int16_t> b(2 * 1024); int fails = 0; long clip = 0;
  int seq[] = {13 + 32, 5, 19, 18 + 32, 0, 14, 16 + 32, 12, 19 + 32, 17};
  for (int k = 0; k < 10; k++) {
    for (int i = 0; i < 60; i++) { cb_render(0, b.data(), 1024); for (int j = 0; j < 2048; j++) if (b[j] == 32767 || b[j] == -32768) clip++; }
    cb_request(0, seq[k], 1000 + k);
    for (int i = 0; i < 300; i++) cb_render(0, b.data(), 1024);
    int32_t inf[10]; cb_info(0, inf);
    int want = font ? seq[k] : (seq[k] | 32);
    if (inf[0] != want) { printf("after switch style %d wanted %d\n", inf[0], want); fails++; }
    printf("%s ok (%s)\n", cb_style_name(inf[0]), (inf[0] & 32) ? "retro" : "studio");
  }
  cb_start(1, 22, 5, false); for (int i = 0; i < 200; i++) cb_render(1, b.data(), 1024); cb_render(0, b.data(), 1024);
  printf("clip %ld, fails %d, styles %d\n", clip, fails, cb_style_count());
  return fails || clip;
}
