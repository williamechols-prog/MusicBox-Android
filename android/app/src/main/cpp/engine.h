#pragma once
#include <stdint.h>
// The sample rate is fixed at 44100 Hz, stereo, interleaved 16-bit.
// Styles 0..14 are the chip synth ("Chip"), 15 and up are the sampled-instrument engine ("Studio").
#define CHIP_STYLES 15
void cb_init(int inst);
void cb_start(int inst, int style, uint32_t seed, bool autoOn);
void cb_request(int inst, int style, uint32_t seed);
void cb_set_auto(int inst, bool on);
void cb_set_volume(int inst, int v);
void cb_set_stage(int inst, int width, int space, int tone);
void cb_render(int inst, int16_t *out, int frames);
void cb_info(int inst, int32_t *out8);   // style, seed, key, bpm, auto, layers, volume, changing
const char *cb_style_name(int i);
int cb_style_count();
bool cb_load_font(const char *path);     // the SoundFont the Studio styles play; false if it can't be read
bool cb_font_ready();
int cb_midi(int style, uint32_t seed, uint8_t *out, int cap);   // Studio styles only; -1 otherwise
int cb_song_seconds(int style, uint32_t seed);                   // Studio styles only; 0 otherwise
