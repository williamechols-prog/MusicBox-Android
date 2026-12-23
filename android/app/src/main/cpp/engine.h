#pragma once
#include <stdint.h>
// The sample rate is fixed at 44100 Hz, stereo, interleaved 16-bit.
// A style number is the Studio style (0..19) plus 32 when Retro Synth should play it.
void cb_init(int inst);
void cb_start(int inst, int style, uint32_t seed, bool autoOn);
void cb_request(int inst, int style, uint32_t seed);
void cb_set_auto(int inst, bool on);
void cb_set_pool(int inst, const int *styles, int n, bool random);
void cb_set_volume(int inst, int v);
void cb_set_stage(int inst, int width, int space, int tone);
void cb_render(int inst, int16_t *out, int frames);
void cb_info(int inst, int32_t *out10);   // style(+32 if retro), seed, key, bpm, auto, layers, elapsed s, changing, length s, minor
const char *cb_style_name(int i);
int cb_style_count();
bool cb_load_font(const char *path);     // the SoundFont Studio plays; false if it can't be read
bool cb_font_ready();
bool cb_load_premium(const char *path);
bool cb_premium_ready();
int cb_midi(int style, uint32_t seed, uint8_t *out, int cap);
int cb_song_seconds(int style, uint32_t seed);
