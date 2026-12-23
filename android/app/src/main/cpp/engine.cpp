// Thin layer between the JNI code and the Studio engine.
#include "engine.h"
#include "studio.h"

void cb_init(int inst) { st_init(inst); }
void cb_start(int inst, int style, uint32_t seed, bool autoOn) { st_start(inst, style, seed, autoOn); }
void cb_request(int inst, int style, uint32_t seed) { st_request(inst, style, seed); }
void cb_set_auto(int inst, bool on) { st_set_auto(inst, on); }
void cb_set_pool(int inst, const int *styles, int n, bool random) { st_set_pool(inst, styles, n, random); }
void cb_set_volume(int inst, int v) { st_set_volume(inst, v); }
void cb_set_stage(int inst, int width, int space, int tone) { st_set_stage(inst, width, space, tone); }
void cb_render(int inst, int16_t *out, int frames) { st_render(inst, out, frames); }
void cb_info(int inst, int32_t *out10) { st_info(inst, out10); }
const char *cb_style_name(int i) { return st_style_name(i); }
int cb_style_count() { return st_style_count(); }
bool cb_load_font(const char *path) { return st_load_font(path); }
bool cb_font_ready() { return st_font_loaded(); }
bool cb_load_premium(const char *path) { return st_load_premium(path); }
bool cb_premium_ready() { return st_premium_loaded(); }
int cb_midi(int style, uint32_t seed, uint8_t *out, int cap) { return st_midi(style, seed, out, cap); }
int cb_song_seconds(int style, uint32_t seed) { return st_song_seconds(style, seed); }
