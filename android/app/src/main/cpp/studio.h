#pragma once
#include <stdint.h>
// "Studio" engine: a note composer driving a SoundFont (sampled) synthesizer with a mastering chain.
// Fixed 44100 Hz stereo 16-bit interleaved output, like the chip engine.
bool st_load_font(const char *path);           // once per process; false if the file can't be read
bool st_font_loaded();
bool st_load_premium(const char *path);
bool st_premium_loaded();
void st_init(int inst);
void st_start(int inst, int style, uint32_t seed, bool autoOn);
void st_request(int inst, int style, uint32_t seed);
void st_set_auto(int inst, bool on);
// A preset: when a song ends the next one comes from this list (style numbers, +32 for Retro), in order or at random. n = 0 clears it.
void st_set_pool(int inst, const int *styles, int n, bool random);
void st_set_volume(int inst, int v);
void st_set_stage(int inst, int width, int space, int tone);   // percent, percent, dB
void st_render(int inst, int16_t *out, int frames);
void st_info(int inst, int32_t *out10);         // style(local), seed, key, bpm, auto, layers, elapsed s, changing, length s, minor
const char *st_style_name(int i);
int st_style_count();
int st_midi(int style, uint32_t seed, uint8_t *out, int cap);  // Standard MIDI File of a song; bytes written, or -1
int st_song_seconds(int style, uint32_t seed);                  // length of the song incl. reverb tail
