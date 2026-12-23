// Retro Synth: a small synthesizer that plays the Studio composer's notes with oscillators instead of samples.
// One RetroSynth per role. Three voicings: 0 analog (saw, filters), 1 chip (pulse and triangle), 2 soft (sine, triangle, bells).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace retro {

static const float SRATE = 44100.0f;
enum { W_SINE = 0, W_TRI, W_SAW, W_PULSE, W_NONE, W_SUB };

struct Patch {
  int w1, w2; float det;          // waves and the second one's detune in cents
  float pw, pwm;                  // pulse width and its slow modulation
  float a, d, s, r;               // amplitude envelope (seconds, sustain level)
  float cut, cenv, cdec;          // low-pass cutoff (Hz; >= 15000 = off), envelope amount in octaves, decay time
  float vib, vdel;                // vibrato depth (fraction of pitch) and delay in seconds
  float gain;
};

// [voicing][role]; role order is the composer's: drums (unused here), bass, chords, melody, pad, extra
static const Patch PATCHES[3][6] = {
  { // analog: warm saw voices, filter opens on each note and closes again
    {0},
    {W_SAW, W_SUB, 0, 0.5f, 0, 0.004f, 0.25f, 0.70f, 0.14f, 560.0f, 2.2f, 0.20f, 0, 0, 0.55f},
    {W_SAW, W_PULSE, 7, 0.35f, 0.0f, 0.020f, 0.50f, 0.60f, 0.38f, 1700.0f, 1.2f, 0.45f, 0, 0, 0.26f},
    {W_SAW, W_SAW, 9, 0.5f, 0, 0.012f, 0.30f, 0.80f, 0.28f, 3200.0f, 1.0f, 0.35f, 0.0035f, 0.22f, 0.30f},
    {W_SAW, W_SAW, 14, 0.5f, 0, 0.700f, 1.00f, 0.85f, 1.60f, 1200.0f, 0.4f, 1.00f, 0.0f, 0, 0.18f},
    {W_PULSE, W_SAW, 5, 0.5f, 0.2f, 0.012f, 0.40f, 0.55f, 0.36f, 2600.0f, 1.0f, 0.40f, 0.0028f, 0.2f, 0.20f},
  },
  { // chip: punchy on purpose, but with a short tail so notes do not click shut
    {0},
    {W_TRI, W_NONE, 0, 0.5f, 0, 0.002f, 0.02f, 1.00f, 0.06f, 20000.0f, 0, 1, 0, 0, 0.60f},
    {W_PULSE, W_NONE, 0, 0.125f, 0, 0.002f, 0.20f, 0.30f, 0.08f, 20000.0f, 0, 1, 0, 0, 0.22f},
    {W_PULSE, W_NONE, 0, 0.25f, 0, 0.002f, 0.12f, 0.85f, 0.08f, 20000.0f, 0, 1, 0.0030f, 0.2f, 0.24f},
    {W_PULSE, W_NONE, 0, 0.5f, 0, 0.030f, 0.12f, 0.70f, 0.16f, 20000.0f, 0, 1, 0, 0, 0.12f},
    {W_PULSE, W_NONE, 0, 0.5f, 0, 0.002f, 0.18f, 0.50f, 0.08f, 20000.0f, 0, 1, 0, 0, 0.16f},
  },
  { // soft: sine and triangle, slow edges, long tails
    {0},
    {W_SINE, W_TRI, 0, 0.5f, 0, 0.012f, 0.30f, 0.80f, 0.35f, 20000.0f, 0, 1, 0, 0, 0.60f},
    {W_TRI, W_SINE, 3, 0.5f, 0, 0.025f, 0.80f, 0.55f, 0.90f, 2400.0f, 0.5f, 0.8f, 0, 0, 0.30f},
    {W_SINE, W_TRI, 4, 0.5f, 0, 0.025f, 0.40f, 0.70f, 0.55f, 20000.0f, 0, 1, 0.0035f, 0.25f, 0.30f},
    {W_TRI, W_SINE, 10, 0.5f, 0, 1.100f, 1.00f, 0.90f, 2.20f, 1500.0f, 0.3f, 1.0f, 0, 0, 0.22f},
    {W_SINE, W_SINE, 1200, 0.5f, 0, 0.005f, 1.50f, 0.00f, 1.20f, 20000.0f, 0, 1, 0, 0, 0.14f},
  },
};

static inline float polyblep(float t, float dt) {
  if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
  if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
  return 0.0f;
}
static inline float osc(int w, float ph, float dt, float pw) {
  switch (w) {
    case W_SINE: return sinf(6.2831853f * ph);
    case W_TRI: return 4.0f * fabsf(ph - 0.5f) - 1.0f;
    case W_SAW: return 2.0f * ph - 1.0f - polyblep(ph, dt);
    case W_PULSE: { float v = ph < pw ? 1.0f : -1.0f; v += polyblep(ph, dt); float p2 = ph - pw; if (p2 < 0) p2 += 1.0f; v -= polyblep(p2, dt); return v; }
    default: return 0.0f;
  }
}

struct Voice {
  bool on = false, held = false; int key = 0; uint32_t age = 0;
  float f = 0, vel = 0, env = 0, t = 0, lp = 0, lpc = 1.0f, vph = 0, pwmPh = 0;
  float ph1 = 0, ph2 = 0, ph3 = 0; int stage = 0;
  // drums
  int type = 0; float x1 = 0, x2 = 0; uint32_t rng = 1; float held_n = 0; int hold = 0;
};

enum { D_KICK = 1, D_SNARE, D_CLAP, D_CHH, D_OHH, D_CRASH, D_RIDE, D_TOM, D_RIM, D_COW, D_TAMB, D_SHAK, D_TICK };

static inline int drumType(int k) {
  switch (k) {
    case 35: case 36: return D_KICK;
    case 38: case 40: return D_SNARE;
    case 39: return D_CLAP;
    case 42: case 44: return D_CHH;
    case 46: return D_OHH;
    case 49: case 52: case 55: case 57: return D_CRASH;
    case 51: case 53: case 59: return D_RIDE;
    case 41: case 43: case 45: case 47: case 48: case 50: return D_TOM;
    case 37: case 31: case 33: return D_RIM;
    case 56: return D_COW;
    case 54: return D_TAMB;
    case 69: case 70: return D_SHAK;
    default: return D_TICK;
  }
}

struct RetroSynth {
  static const int MAXV = 16;
  Voice v[MAXV]; int maxv = 12; int role = 1, kind = 0; uint32_t clock = 0; uint32_t seed = 12345;

  void reset(int voicing, int r) {
    kind = voicing < 0 ? 0 : (voicing > 2 ? 2 : voicing); role = r; clock = 0;
    for (int i = 0; i < MAXV; i++) v[i] = Voice();
    maxv = r == 0 ? 14 : (r == 4 ? 8 : (r == 1 ? 6 : 12));
  }
  inline uint32_t rnd() { seed = seed * 1664525u + 1013904223u; return seed; }

  void noteOn(int key, int vel) {
    int slot = -1;
    for (int i = 0; i < maxv; i++) if (!v[i].on) { slot = i; break; }
    if (slot < 0) { uint32_t best = 0xFFFFFFFFu; for (int i = 0; i < maxv; i++) if (v[i].age < best) { best = v[i].age; slot = i; } }
    Voice &o = v[slot]; o = Voice();
    o.on = true; o.held = true; o.key = key; o.vel = vel / 127.0f; o.age = ++clock; o.rng = rnd() | 1u;
    if (role == 0) {   // drums
      o.type = drumType(key);
      if (o.type == D_TOM) o.f = key == 41 ? 78.0f : key == 43 ? 98.0f : key == 45 ? 120.0f : key == 47 ? 142.0f : key == 48 ? 166.0f : 192.0f;
      if (kind == 1) o.hold = 5;
      return;
    }
    o.f = 440.0f * powf(2.0f, (key - 69) / 12.0f);
    o.stage = 0; o.env = 0; o.lp = 0;
  }
  void noteOff(int key) {
    if (role == 0) return;
    for (int i = 0; i < maxv; i++) if (v[i].on && v[i].held && v[i].key == key) { v[i].held = false; v[i].stage = 3; }
  }

  inline float noise(Voice &o) {
    o.rng ^= o.rng << 13; o.rng ^= o.rng >> 17; o.rng ^= o.rng << 5;
    float n = (o.rng >> 8) * (1.0f / 8388608.0f) - 1.0f;
    if (o.hold > 0) { if (--o.x2 <= 0) { o.held_n = n; o.x2 = (float)o.hold; } return o.held_n; }
    return n;
  }

  float drumSample(Voice &o) {
    float t = o.t; o.t += 1.0f / SRATE;
    float s = 0, amp = 0;
    const bool chip = kind == 1;
    switch (o.type) {
      case D_KICK: {
        float f = 46.0f + 120.0f * expf(-t / 0.032f);
        o.ph1 += f / SRATE; if (o.ph1 >= 1) o.ph1 -= 1;
        float body = chip ? (4.0f * fabsf(o.ph1 - 0.5f) - 1.0f) : sinf(6.2831853f * o.ph1);
        amp = expf(-t / (chip ? 0.16f : 0.26f)); s = body * amp * 1.5f + (t < 0.003f ? noise(o) * 0.5f : 0.0f);
        if (t > 0.9f) o.on = false; break; }
      case D_SNARE: {
        o.ph1 += 190.0f / SRATE; if (o.ph1 >= 1) o.ph1 -= 1;
        float n = noise(o); o.lp += 0.7f * (n - o.lp); float hpn = n - o.lp * 0.6f;
        s = hpn * expf(-t / (chip ? 0.09f : 0.12f)) * 0.9f + sinf(6.2831853f * o.ph1) * expf(-t / 0.06f) * 0.6f;
        if (t > 0.6f) o.on = false; break; }
      case D_CLAP: {
        float e = expf(-t / 0.10f) * 0.5f;
        for (int k = 0; k < 3; k++) { float tt = t - 0.011f * k; if (tt >= 0) e += expf(-tt / 0.006f); }
        float n = noise(o); o.lp += 0.5f * (n - o.lp); s = (n - o.lp) * e * 0.7f;
        if (t > 0.5f) o.on = false; break; }
      case D_CHH: case D_OHH: case D_SHAK: case D_TAMB: {
        float n = noise(o); o.lp += 0.8f * (n - o.lp); float hpn = n - o.lp;
        float dec = o.type == D_OHH ? 0.22f : (o.type == D_CHH ? 0.035f : (o.type == D_TAMB ? 0.09f : 0.05f));
        s = hpn * expf(-t / dec) * (o.type == D_SHAK ? 0.8f : 1.0f);
        if (t > dec * 8) o.on = false; break; }
      case D_CRASH: case D_RIDE: {
        float n = noise(o); o.lp += 0.85f * (n - o.lp); float hpn = n - o.lp;
        float dec = o.type == D_CRASH ? 0.9f : 0.42f;
        o.ph1 += 3150.0f / SRATE; o.ph2 += 4730.0f / SRATE; o.ph3 += 6510.0f / SRATE;
        if (o.ph1 >= 1) o.ph1 -= 1; if (o.ph2 >= 1) o.ph2 -= 1; if (o.ph3 >= 1) o.ph3 -= 1;
        float met = ((o.ph1 < 0.5f ? 1 : -1) + (o.ph2 < 0.5f ? 1 : -1) + (o.ph3 < 0.5f ? 1 : -1)) * 0.08f;
        s = (hpn * 0.7f + (o.type == D_RIDE ? met : met * 0.3f)) * expf(-t / dec);
        if (t > dec * 7) o.on = false; break; }
      case D_TOM: {
        float f = o.f * (1.0f + 0.7f * expf(-t / 0.05f));
        o.ph1 += f / SRATE; if (o.ph1 >= 1) o.ph1 -= 1;
        s = (chip ? (4.0f * fabsf(o.ph1 - 0.5f) - 1.0f) : sinf(6.2831853f * o.ph1)) * expf(-t / 0.22f) * 1.2f;
        if (t > 1.2f) o.on = false; break; }
      case D_RIM: {
        o.ph1 += 1700.0f / SRATE; if (o.ph1 >= 1) o.ph1 -= 1;
        s = (sinf(6.2831853f * o.ph1) * 0.6f + noise(o) * 0.3f) * expf(-t / 0.012f);
        if (t > 0.15f) o.on = false; break; }
      case D_COW: {
        o.ph1 += 560.0f / SRATE; o.ph2 += 845.0f / SRATE; if (o.ph1 >= 1) o.ph1 -= 1; if (o.ph2 >= 1) o.ph2 -= 1;
        s = ((o.ph1 < 0.5f ? 1 : -1) + (o.ph2 < 0.5f ? 1 : -1)) * 0.3f * expf(-t / 0.12f);
        if (t > 1.0f) o.on = false; break; }
      default: {
        s = noise(o) * expf(-t / 0.03f) * 0.6f; if (t > 0.3f) o.on = false; break; }
    }
    (void)amp;
    return s * o.vel * 0.9f;
  }

  void render(float *bus, int n) {   // stereo interleaved, overwritten
    memset(bus, 0, sizeof(float) * 2 * n);
    const Patch &P = PATCHES[kind][role < 0 || role > 5 ? 1 : role];
    for (int i = 0; i < maxv; i++) {
      Voice &o = v[i]; if (!o.on) continue;
      if (role == 0) {
        for (int k = 0; k < n; k++) { float s = drumSample(o); bus[2 * k] += s; bus[2 * k + 1] += s; if (!o.on) break; }
        continue;
      }
      const float dt1 = o.f / SRATE;
      const float f2 = o.f * powf(2.0f, P.det / 1200.0f), dt2 = f2 / SRATE;
      const float kd = 1.0f / (P.d * SRATE + 1.0f), kr = expf(-1.0f / (P.r * SRATE + 1.0f)), ka = 1.0f / (P.a * SRATE + 1.0f);
      const bool filt = P.cut < 15000.0f;
      for (int k = 0; k < n; k++) {
        switch (o.stage) {
          case 0: o.env += ka; if (o.env >= 1.0f) { o.env = 1.0f; o.stage = 1; } break;
          case 1: o.env += (P.s - o.env) * kd * 3.0f; if (o.env <= P.s + 0.002f) { o.env = P.s; o.stage = 2; } break;
          case 2: break;
          default: o.env *= kr; if (o.env < 0.0004f) { o.on = false; } break;
        }
        if (!o.on) break;
        float fm = 1.0f;
        if (P.vib > 0 && o.t > P.vdel) { o.vph += 5.2f / SRATE; if (o.vph >= 1) o.vph -= 1; fm += P.vib * sinf(6.2831853f * o.vph); }
        float pw = P.pw; if (P.pwm > 0) { o.pwmPh += 0.6f / SRATE; if (o.pwmPh >= 1) o.pwmPh -= 1; pw += P.pwm * sinf(6.2831853f * o.pwmPh); }
        o.ph1 += dt1 * fm; if (o.ph1 >= 1) o.ph1 -= 1;
        float s = osc(P.w1, o.ph1, dt1, pw);
        if (P.w2 == W_SUB) { o.ph3 += dt1 * 0.5f; if (o.ph3 >= 1) o.ph3 -= 1; s = s * 0.7f + sinf(6.2831853f * o.ph3) * 0.8f; }
        else if (P.w2 != W_NONE) { o.ph2 += dt2 * fm; if (o.ph2 >= 1) o.ph2 -= 1; s = (s + osc(P.w2, o.ph2, dt2, pw)) * 0.6f; }
        if (filt) {
          if ((k & 15) == 0) {
            float c = P.cut * exp2f(P.cenv * expf(-o.t / P.cdec)) * (0.6f + 0.8f * o.vel);
            if (c > 18000.0f) c = 18000.0f;
            o.lpc = 1.0f - expf(-6.2831853f * c / SRATE);
          }
          o.lp += o.lpc * (s - o.lp); s = o.lp;
        }
        o.t += 1.0f / SRATE;
        float out = s * o.env * o.vel * P.gain;
        bus[2 * k] += out; bus[2 * k + 1] += out;
      }
    }
  }
};

}  // namespace retro
