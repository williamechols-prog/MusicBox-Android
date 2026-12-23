// Two independent copies of each engine: 0 for live playback, 1 for rendering a song to a file
// while the first keeps playing. The chip engine lives in its own namespace per copy, so all of its
// global state is duplicated; the Studio engine keeps its state in per-copy objects.
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <mutex>
#include "engine.h"
#include "studio.h"

#define __not_in_flash_func(f) f

namespace inst0 {
#include "engine_core.inc"
#include "engine_api.inc"
}
namespace inst1 {
#include "engine_core.inc"
#include "engine_api.inc"
}

static std::mutex gLock[2];
static int gFam[2] = {0, 0};            // 0 = chip engine is playing, 1 = studio engine

// Switching between the two engines: fade the old one out, then start the new one.
struct Switch { bool pending; int style; uint32_t seed; bool autoOn; int ramp; };
static Switch gSw[2];
static const int RAMP = 7000;           // frames of fade-out

#define DISPATCH(i, call) do { if ((i) == 0) { inst0::call; } else { inst1::call; } } while (0)

static int fixStyle(int style) {
  if (style < 0) style = 0;
  if (style >= CHIP_STYLES && !st_font_loaded()) style %= CHIP_STYLES;      // no sound bank: play the chip version
  if (style >= CHIP_STYLES + st_style_count()) style = 0;
  return style;
}

static void startNow(int i, int style, uint32_t seed, bool autoOn) {
  style = fixStyle(style);
  if (style >= CHIP_STYLES) { gFam[i] = 1; st_start(i, style - CHIP_STYLES, seed, autoOn); }
  else { gFam[i] = 0; DISPATCH(i, eStart(style, seed, autoOn)); }
}

void cb_init(int inst) {
  int i = inst & 1; std::lock_guard<std::mutex> g(gLock[i]);
  DISPATCH(i, eReset()); st_init(i); gSw[i].pending = false;
}
void cb_start(int inst, int style, uint32_t seed, bool a) {
  int i = inst & 1; std::lock_guard<std::mutex> g(gLock[i]);
  gSw[i].pending = false; startNow(i, style, seed, a);
}
void cb_request(int inst, int style, uint32_t seed) {
  int i = inst & 1; std::lock_guard<std::mutex> g(gLock[i]);
  style = fixStyle(style);
  int fam = style >= CHIP_STYLES ? 1 : 0;
  if (fam == gFam[i] && !gSw[i].pending) {
    if (fam) st_request(i, style - CHIP_STYLES, seed); else DISPATCH(i, eRequest(style, seed));
  } else {
    int32_t info[8]; if (gFam[i]) st_info(i, info); else DISPATCH(i, eInfo(info));
    gSw[i] = {true, style, seed, info[4] != 0, RAMP};
  }
}
void cb_set_auto(int inst, bool on) {
  int i = inst & 1; std::lock_guard<std::mutex> g(gLock[i]);
  if (gFam[i]) st_set_auto(i, on); else DISPATCH(i, eSetAuto(on));
  gSw[i].autoOn = on;
}
void cb_set_volume(int inst, int v) {
  int i = inst & 1; std::lock_guard<std::mutex> g(gLock[i]);
  DISPATCH(i, eSetVolume(v)); st_set_volume(i, v);
}
static int gWidth[2] = {100, 100};
void cb_set_stage(int inst, int width, int space, int tone) {
  int i = inst & 1; std::lock_guard<std::mutex> g(gLock[i]);
  gWidth[i] = width < 0 ? 0 : (width > 200 ? 200 : width);
  st_set_stage(i, width, space, tone);
}
void cb_render(int inst, int16_t *out, int frames) {
  int i = inst & 1; std::lock_guard<std::mutex> g(gLock[i]);
  Switch &sw = gSw[i];
  if (gFam[i]) st_render(i, out, frames); else {
    DISPATCH(i, eRender(out, frames));
    if (gWidth[i] != 100) {   // chip songs: width only, by scaling the side signal
      float w = gWidth[i] / 100.0f, sg = w <= 1.0f ? w : 1.0f + (w - 1.0f) * 0.6f;
      for (int k = 0; k < frames; k++) {
        float l = out[2 * k], r = out[2 * k + 1], m = 0.5f * (l + r), s2 = 0.5f * (l - r) * sg;
        float a = m + s2, b = m - s2;
        out[2 * k] = (int16_t)(a > 32767 ? 32767 : (a < -32768 ? -32768 : a));
        out[2 * k + 1] = (int16_t)(b > 32767 ? 32767 : (b < -32768 ? -32768 : b));
      }
    }
  }
  if (sw.pending) {
    for (int k = 0; k < frames; k++) {
      float gain = sw.ramp > 0 ? (float)sw.ramp / RAMP : 0.0f;
      if (sw.ramp > 0) sw.ramp--;
      out[2 * k] = (int16_t)(out[2 * k] * gain); out[2 * k + 1] = (int16_t)(out[2 * k + 1] * gain);
    }
    if (sw.ramp <= 0) { sw.pending = false; startNow(i, sw.style, sw.seed, sw.autoOn); }
  }
}
void cb_info(int inst, int32_t *o) {
  int i = inst & 1; std::lock_guard<std::mutex> g(gLock[i]);
  if (gSw[i].pending) {   // report the style that is about to play
    if (gFam[i]) st_info(i, o); else DISPATCH(i, eInfo(o));
    o[0] = gSw[i].style; o[7] = 1; return;
  }
  if (gFam[i]) { st_info(i, o); o[0] += CHIP_STYLES; } else DISPATCH(i, eInfo(o));
}
const char *cb_style_name(int i) { return i < CHIP_STYLES ? inst0::eStyleName(i) : st_style_name(i - CHIP_STYLES); }
int cb_style_count() { return CHIP_STYLES + st_style_count(); }
bool cb_load_font(const char *path) { return st_load_font(path); }
bool cb_font_ready() { return st_font_loaded(); }
int cb_midi(int style, uint32_t seed, uint8_t *out, int cap) { return style >= CHIP_STYLES ? st_midi(style - CHIP_STYLES, seed, out, cap) : -1; }
int cb_song_seconds(int style, uint32_t seed) { return style >= CHIP_STYLES ? st_song_seconds(style - CHIP_STYLES, seed) : 0; }
