// Studio engine: composer + SoundFont synth + mastering. See studio.h.
#include <math.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <algorithm>
#include <mutex>
#include <vector>
#include "studio.h"
#include "studio_types.h"
#include "retro.h"

#define CHH_K 42
#define TSF_IMPLEMENTATION
#include "tsf.h"

static const int SR = 44100;
int gStudioMute = 0;   // test hook: bit per role to silence
int gStudioNoShape = 0; // test hook: skip the sustain shaping

// ===================================================================== random numbers
struct Rng {
  uint32_t s;
  void seed(uint32_t v) { s = v ? v : 0x9E3779B9u; for (int i = 0; i < 8; i++) next(); }
  uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  int r(int n) { return n <= 1 ? 0 : (int)(next() % (uint32_t)n); }
  float f() { return (next() >> 8) * (1.0f / 16777216.0f); }
  bool p(int pct) { return r(100) < pct; }
};

// ===================================================================== music theory
struct Chord { int root; int n; int iv[7]; };

static const int MAJOR_DEG[7] = {0, 2, 4, 5, 7, 9, 11};
static const int SCALES[SC_COUNT][8] = {
  {7, 0, 2, 4, 5, 7, 9, 11}, {7, 0, 2, 3, 5, 7, 8, 10}, {7, 0, 2, 3, 5, 7, 9, 10}, {7, 0, 2, 4, 5, 7, 9, 10},
  {7, 0, 2, 4, 6, 7, 9, 11}, {5, 0, 2, 4, 7, 9, 0, 0}, {5, 0, 3, 5, 7, 10, 0, 0}, {6, 0, 3, 5, 6, 7, 10, 0}};

static uint16_t scaleMask(int sc) {
  uint16_t m = 0;
  for (int i = 0; i < SCALES[sc][0]; i++) m |= (uint16_t)(1u << SCALES[sc][1 + i]);
  return m;
}

struct QDef { const char *s; int up; int n; int iv[6]; };
static const QDef QDEFS[] = {
  {"", 1, 3, {0, 4, 7}}, {"", 0, 3, {0, 3, 7}}, {"7", 1, 4, {0, 4, 7, 10}}, {"7", 0, 4, {0, 3, 7, 10}},
  {"maj7", 2, 4, {0, 4, 7, 11}}, {"m7", 2, 4, {0, 3, 7, 10}}, {"m7b5", 2, 4, {0, 3, 6, 10}}, {"dim", 2, 3, {0, 3, 6}},
  {"dim7", 2, 4, {0, 3, 6, 9}}, {"sus4", 2, 3, {0, 5, 7}}, {"7sus4", 2, 4, {0, 5, 7, 10}}, {"add9", 1, 4, {0, 4, 7, 14}},
  {"add9", 0, 4, {0, 3, 7, 14}}, {"6", 1, 4, {0, 4, 7, 9}}, {"6", 0, 4, {0, 3, 7, 9}}, {"9", 1, 5, {0, 4, 7, 10, 14}},
  {"9", 0, 5, {0, 3, 7, 10, 14}}, {"maj9", 2, 5, {0, 4, 7, 11, 14}}, {"aug", 2, 3, {0, 4, 8}}, {"5", 2, 2, {0, 7}},
  {"m6", 2, 4, {0, 3, 7, 9}}, {"m9", 2, 5, {0, 3, 7, 10, 14}}, {"7b9", 2, 5, {0, 4, 7, 10, 13}}, {"7#9", 2, 5, {0, 4, 7, 10, 15}},
  {"13", 1, 5, {0, 4, 10, 14, 21}}, {"69", 1, 5, {0, 4, 7, 9, 14}}, {"maj7#11", 2, 5, {0, 4, 7, 11, 18}}, {"mMaj7", 2, 4, {0, 3, 7, 11}},
  {"sus2", 2, 3, {0, 2, 7}}, {"m11", 2, 5, {0, 3, 7, 10, 17}}};

static bool parseChord(const char *s, int len, Chord &c) {
  int i = 0, acc = 0;
  if (i < len && s[i] == 'b') { acc = -1; i++; } else if (i < len && s[i] == '#') { acc = 1; i++; }
  char num[8]; int nn = 0;
  bool upper = true;
  int j = i;
  while (j < len && nn < 4 && strchr("IViv", s[j])) { if (nn == 0) upper = (s[j] == 'I' || s[j] == 'V'); num[nn++] = (char)toupper(s[j]); j++; }
  num[nn] = 0;
  int deg = 0;
  static const char *NUM[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};
  for (int k = 0; k < 7; k++) if (!strcmp(num, NUM[k])) deg = k + 1;
  if (!deg) return false;
  char suf[12]; int sl = len - j; if (sl > 10) sl = 10; memcpy(suf, s + j, sl); suf[sl] = 0;
  for (const QDef &q : QDEFS) {
    if (strcmp(q.s, suf)) continue;
    if (q.up != 2 && q.up != (upper ? 1 : 0)) continue;
    c.root = (MAJOR_DEG[deg - 1] + acc + 12) % 12; c.n = q.n;
    for (int k = 0; k < q.n; k++) c.iv[k] = q.iv[k];
    return true;
  }
  return false;
}

static int parseProg(const char *str, std::vector<Chord> *out2) {   // out2[0]/out2[1]: first and second half of each bar
  int bars = 0; const char *p = str;
  while (*p) {
    while (*p == ' ') p++;
    if (!*p) break;
    const char *e = p; while (*e && *e != ' ') e++;
    const char *comma = (const char *)memchr(p, ',', e - p);
    Chord a{}, b{};
    if (comma) { if (!parseChord(p, (int)(comma - p), a) || !parseChord(comma + 1, (int)(e - comma - 1), b)) return -1; }
    else { if (!parseChord(p, (int)(e - p), a)) return -1; b = a; }
    out2[0].push_back(a); out2[1].push_back(b); bars++;
    p = e;
  }
  return bars;
}

static inline bool inMask(int pitch, int tonic, uint16_t mask) { return (mask >> (((pitch - tonic) % 12 + 12) % 12)) & 1; }
static int moveScale(int p, int steps, int tonic, uint16_t mask) {
  int dir = steps < 0 ? -1 : 1; int n = steps < 0 ? -steps : steps;
  while (n > 0) { do { p += dir; } while (!inMask(p, tonic, mask)); n--; }
  return p;
}
static bool chordHas(const Chord &c, int tonic, int pitch) {
  int pc = ((pitch - tonic - c.root) % 12 + 12) % 12;
  for (int k = 0; k < c.n; k++) if (c.iv[k] % 12 == pc) return true;
  return false;
}
static int nearestChordTone(int p, const Chord &c, int tonic, int lo, int hi) {
  for (int d = 0; d <= 7; d++) {
    int a = p + d, b = p - d;
    if (a <= hi && chordHas(c, tonic, a)) return a;
    if (b >= lo && chordHas(c, tonic, b)) return b;
  }
  return p;
}

// ===================================================================== song
struct Sec { char type; int bar0, bars, energy, tonicShift, prog; int acts = -1; };   // acts: -1 = the style's roles for this energy; otherwise an override (varied intros)
struct Nt { float t0, t1; uint8_t role, key, vel; };
struct Ev { uint32_t t; uint8_t role, key, vel; };      // vel 0 = note off

struct Song {
  int style = 0, tonic = 0, minor = 0, bpm = 100, S = 16, nBars = 0;
  int retro = 0, feel = 0;          // Retro Synth flag and the style whose playing habits (timing, fills) apply
  StyleDef rsd;                      // the resolved style when it is built per song (Random)
  const StyleDef *sdp = nullptr;     // the style this song uses: a table entry, or &rsd
  float stepSec = 0.15f;
  std::vector<Sec> secs;
  std::vector<float> barT, barLen;
  std::vector<Chord> ch[2];
  std::vector<int> tonicOf, secOf;
  std::vector<Nt> notes;
  int prog[NR] = {0, 0, 0, 0, 0, 0, -1, -1, -1};
  int kit = 0;
  int ySwap = 0;                    // 1: the melody changes to a second instrument (role Y) in some sections
  int introMode = 0, formMode = 0;  // how this song begins and how its sections are arranged (kept for tests)
  float endSec = 0;
  uint32_t seed = 0;
};

struct MNote { int step, len, mv; };

struct Composer {
  const StyleDef *sd; Song *sg; Rng rng;
  int S; uint16_t scMask; int scIdx;
  std::vector<MNote> motA, motB, motC;
  int walkMode, cA, cB, cC, cI, bA, bB;
  int prevVoice[NR][8]; int prevN[NR];
  struct MelN { float g0, g1; int pitch, vel, energy; char type; };
  std::vector<MelN> mel;

  // ---- time helpers
  float swung(float g) const {
    if (S != 16) return g;
    int bar = (int)floorf(g / S); float st = g - bar * S; int is = (int)st;
    if (st == (float)is) { if ((is & 3) == 2) st += sd->sw8 / 100.0f; else if (is & 1) st += sd->sw16 / 100.0f; }
    return bar * S + st;
  }
  float timeOf(float g) const {
    int bar = (int)floorf(g / S); if (bar < 0) bar = 0; int mx = (int)sg->barT.size() - 1; if (bar > mx) bar = mx;
    return sg->barT[bar] + (g - bar * S) * sg->barLen[bar] / S;
  }
  float jit(int role) {
    static const float sc[NR] = {0.35f, 0.5f, 0.7f, 0.8f, 0.2f, 0.6f, 0.7f, 0.6f, 0.5f};
    return sd->humMs / 1000.0f * sc[role] * (rng.f() + rng.f() - 1.0f);
  }
  // Where each role sits against the beat, in ms (positive = behind), per style: the "pocket".
  float pocket(int role) const {
    static const int P[25][6] = {   // drums bass chord mel pad x
      {0, 3, 9, 12, 0, 8},   {0, 4, 0, 8, 0, 6},    {0, 6, 0, 10, 0, 8},    {0, 6, 0, 10, 0, 8},  {0, 4, 0, 8, 0, 6},
      {0, 6, 0, 10, 0, 8},   {0, 4, 0, 8, 0, 4},    {0, 5, 3, 9, 0, 6},     {0, 0, 0, 0, 0, 0},   {0, 0, 0, 2, 0, 2},
      {0, 2, 0, 5, 0, 4},    {0, -3, -2, 4, 0, 2},  {0, 3, 6, 10, 0, 6},
      {0, 0, 0, 0, 0, 0},    {0, 4, 0, 6, 0, 4},    {0, 0, 0, 3, 0, 2},     {0, 2, 0, 8, 0, 4},   {0, 3, 0, 4, 0, 3},   {0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0},    {0, 6, 0, 10, 0, 8},
      {0, 3, 8, 12, 0, 6},   {0, 0, 0, 0, 0, 0},    {0, 4, 0, 6, 0, 4},     {0, 2, 0, 2, 0, 2}};   // jazz piano, bpm trance, hymn, bpm deep
    int st = feel < 0 ? 0 : (feel > 24 ? 24 : feel);
    return P[st][role < 6 ? role : R_CHORD] / 1000.0f;
  }
  int feel = 0;
  std::vector<float> barDyn;
  float dynAt(int role, float g) const {
    int bar = (int)floorf(g / S); if (bar < 0) bar = 0; if (bar >= (int)barDyn.size()) return 1.0f;
    float f = barDyn[bar];
    if (role == R_DRUM) return 1.0f + (f - 1.0f) * 0.75f;
    if (role == R_PAD) return 1.0f + (f - 1.0f) * 0.55f;
    return f;
  }
  void put(int role, int key, int vel, float g0, float g1, float dt = 0, bool tight = false) {
    if (key < 0 || key > 127) return;
    if (!tight) dt += pocket(role);
    vel = (int)(vel * dynAt(role, g0) + 0.5f);
    float j = tight ? 0.0f : jit(role);
    float lag = role == R_DRUM ? sd->lagMs / 1000.0f : 0.0f;
    float a = timeOf(swung(g0)) + j + dt + lag, b = timeOf(swung(g1)) + j * 0.5f + dt + lag;
    if (b < a + 0.05f) b = a + 0.05f;
    if (a < 0) a = 0;
    vel += rng.r(9) - 4; if (vel < 1) vel = 1; if (vel > 127) vel = 127;
    sg->notes.push_back({a, b, (uint8_t)role, (uint8_t)key, (uint8_t)vel});
  }
  int secActs(const Sec &s) const { return s.acts >= 0 ? s.acts : energyActs(s.energy); }
  int energyActs(int energy) const { return sd->act[energy < 0 ? 0 : (energy > 2 ? 2 : energy)]; }

  // ---- chord helpers
  const Chord &chordAt(int bar, int step) const { return sg->ch[step * 2 >= S ? 1 : 0][bar]; }
  int rootPitch(const Chord &c, int tonic, int lo) const {    // lowest pitch >= lo with the chord root
    int pc = (tonic + c.root) % 12; int p = lo + (((pc - lo) % 12) + 12) % 12; return p;
  }

  int voice(const Chord &c, int tonic, int lo, int hi, int role, int *out, bool allowExt) {
    int iv[8]; int n = 0;
    bool seventh = false;
    for (int k = 0; k < c.n; k++) if (c.iv[k] == 10 || c.iv[k] == 11) seventh = true;
    for (int k = 0; k < c.n; k++) {
      if (sd->drop5 && c.n >= 4 && c.iv[k] == 7) continue;
      iv[n++] = c.iv[k];
    }
    if (allowExt && sd->ext9 && seventh && c.iv[c.n - 1] < 14 && rng.p(sd->ext9) && n < 6) iv[n++] = 14;
    int pcs[8];
    for (int k = 0; k < n; k++) pcs[k] = (tonic + c.root + iv[k]) % 12;
    int best[8], bestN = 0; float bestCost = 1e9f;
    int *pv = prevVoice[role]; int pn = prevN[role];
    for (int rot = 0; rot < n; rot++) {
      for (int oct = 0; oct < 2; oct++) {
        int cand[8];
        int base = lo + oct * 12;
        int p = base + (((pcs[rot] - base) % 12) + 12) % 12;
        cand[0] = p;
        for (int k = 1; k < n; k++) {
          int pc = pcs[(rot + k) % n];
          int q = cand[k - 1] + 1; q += (((pc - q) % 12) + 12) % 12; cand[k] = q;
        }
        if (cand[n - 1] > hi) continue;
        float cost = 0;
        if (pn > 0) {
          int m = pn < n ? pn : n;
          for (int k = 0; k < m; k++) cost += (float)abs(cand[k] - pv[k]);
          cost += 4.0f * abs(pn - n);
        } else {
          float mean = 0; for (int k = 0; k < n; k++) mean += cand[k]; mean /= n;
          cost = fabsf(mean - (lo + hi) * 0.5f);
        }
        float spread = (float)(cand[n - 1] - cand[0]); if (spread > 16) cost += (spread - 16) * 1.5f;
        if (cost < bestCost) { bestCost = cost; bestN = n; for (int k = 0; k < n; k++) best[k] = cand[k]; }
      }
    }
    if (!bestN) {   // range too tight: stack from lo
      bestN = n; for (int k = 0; k < n; k++) { int q = (k ? best[k - 1] + 1 : lo); q += (((pcs[k] - q) % 12) + 12) % 12; best[k] = q; }
    }
    for (int k = 0; k < bestN; k++) { out[k] = best[k]; pv[k] = best[k]; }
    prevN[role] = bestN;
    return bestN;
  }

  // ---- drums
  static bool isCymbal(int k) { return k == 49 || k == 51 || k == 53 || k == 55 || k == 57 || k == 46; }
  // fill families: 0 rock/pop, 1 jazz/bossa (soft snare comping), 2 shuffle blues, 3 orchestral/folk (toms and rims)
  int fillFamily() const {
    switch (feel) { case 0: case 21: case 12: case 7: return 1; case 4: case 5: case 6: case 9: case 10: case 16: case 1: case 2: return 3; default: return 0; }
  }
  void drumBar(int bar, int energy, bool fill, bool crash, bool first, int build) {
    const Lane *gr = sd->gr[energy >= 2 ? 1 : 0]; if (!gr) return;
    float base = (float)bar * S;
    float es = energy >= 2 ? 1.0f : 0.88f;
    int fam = fillFamily();
    int fillFrom = (fill || build == 2) ? S - (S == 16 ? 5 : 4) : S;
    if (build == 2) fillFrom = S - (S == 16 ? 8 : 6);       // the last bar before a chorus gets a longer roll
    int ghostPct = feel == 11 ? 14 : (feel == 12 || feel == 21 ? 4 : 0);
    for (const Lane *l = gr; l->key; l++) {
      int len = (int)strlen(l->pat);
      bool hat = l->key == CHH_K || l->key == 44;
      for (int st = 0; st < S && st < len; st++) {
        char c = l->pat[st]; if (c == '.') continue;
        if (st >= fillFrom) continue;
        if ((c == 'g' || c == 'o') && rng.p(10)) continue;                 // soft notes come and go a little
        float m = c == 'X' ? 1.2f : c == 'x' ? 1.0f : c == 'g' ? 0.72f : 0.45f;
        int v = (int)(l->vel * m * es);
        if (c == 'x' || c == 'X') v += (st % 4 == 0) ? 4 : 0;
        if (hat) v += (st % 4 == 0) ? 6 : ((st & 1) ? -6 : 0);              // hats breathe: down beats up, off beats down
        float dur = isCymbal(l->key) ? 10.0f : 2.0f;
        put(R_DRUM, l->key, v, base + st, base + st + dur, 0, (l->key == 36 || l->key == 38));
      }
    }
    // ghost snare notes between the written hits
    if (ghostPct) for (int st = 0; st < fillFrom && S == 16; st++)
      if ((st & 3) == 1 || (st & 3) == 3) if (rng.p(ghostPct)) put(R_DRUM, 38, 24 + rng.r(14), base + st, base + st + 1.0f, 0, true);
    // chorus build: the bar before gets busier hats, the bar before that gets a crescendo
    if (build == 1 && S == 16) for (int st = 1; st < S; st += 2) if (rng.p(60)) put(R_DRUM, CHH_K, 30 + st * 2, base + st, base + st + 1.0f, 0, false);
    if (fill || build == 2) {
      int ft = fam == 0 ? rng.r(4) : (fam == 3 ? rng.r(2) : 0);
      int n = S - fillFrom;
      if (build == 2 && fam != 1) ft = 1;
      if (fam == 1) {                      // jazz: soft snare comping that ends with a kick
        static const int pos[3] = {0, 2, 3};
        for (int i = 0; i < 3; i++) if (rng.p(80)) put(R_DRUM, 38, 46 + 10 * i + rng.r(8), base + S - 4 + pos[i] * (S == 16 ? 1 : 1), base + S - 3 + pos[i], 0, true);
        if (rng.p(55)) put(R_DRUM, 36, 64, base + S - 1, base + S, 0, true);
      } else if (fam == 2) {               // shuffle blues: snare on the triplet-ish eighths, rising
        for (int i = 0; i < 4; i++) { int st = S - 8 + i * 2; if (st >= 0) put(R_DRUM, 38, 56 + i * 9 + rng.r(6), base + st, base + st + 2, 0, true); }
        put(R_DRUM, 36, 84, base + S - 2, base + S, 0, true);
      } else if (ft == 0) {                // tom run down the kit
        static const int toms[5] = {50, 48, 47, 45, 43};
        int ti = 0;
        for (int st = fillFrom; st < S; st++) {
          if (!rng.p(65)) continue;
          int key = (rng.p(30)) ? 38 : toms[ti < 4 ? ti++ : 4];
          put(R_DRUM, key, 62 + (st - fillFrom) * 7 + rng.r(10), base + st, base + st + 2.0f, 0, true);
        }
        put(R_DRUM, 36, 80, base + fillFrom, base + fillFrom + 2.0f, 0, true);
      } else if (ft == 1) {                // snare roll crescendo
        for (int st = fillFrom; st < S; st++) put(R_DRUM, 38, 44 + (st - fillFrom) * (52 / (n > 0 ? n : 1)) + rng.r(6), base + st, base + st + 1.0f, 0, true);
        put(R_DRUM, 36, 78, base + S - 1, base + S, 0, true);
      } else if (ft == 2) {                // kick and snare pickup
        put(R_DRUM, 38, 78, base + S - 4, base + S - 3, 0, true);
        put(R_DRUM, 36, 84, base + S - 3, base + S - 2, 0, true);
        put(R_DRUM, 38, 88, base + S - 2, base + S - 1, 0, true);
        put(R_DRUM, 38, 96, base + S - 1, base + S, 0, true);
      } else {                             // stop: everything drops out except an open hat and a kick
        put(R_DRUM, 46, 70, base + S - 4, base + S - 1, 0, true);
        put(R_DRUM, 36, 86, base + S - 1, base + S, 0, true);
      }
      if (fam == 3 && feel == 5) put(R_DRUM, 45, 74, base + S - 3, base + S, 0, true);   // cinematic: a low tom thud
    }
    if (crash && first) put(R_DRUM, 49, 92, base, base + 12.0f, 0, true);
  }

  // ---- bass
  int bassNote(char c, const Chord &cur, const Chord *next, int tonic, int lo) {
    int base = rootPitch(cur, tonic, lo);
    int fifth = 7, third = 4, sev = 10;
    for (int k = 0; k < cur.n; k++) {
      int v = cur.iv[k];
      if (v == 6 || v == 7 || v == 8) fifth = v;
      if (v == 3 || v == 4 || v == 5) third = v;
      if (v == 9 && cur.n >= 4 && cur.iv[k] == 9 && false) sev = 9;
      if (v == 10 || v == 11) sev = v;
    }
    int p = base;
    switch (c) {
      case 'r': case 'g': break;
      case 'R': case '8': p = base + 12; break;
      case '5': p = base + fifth; break;
      case '3': p = base + third; break;
      case '7': p = base + sev; break;
      case '6': p = base + 9; break;
      case 'b': p = base + 10; break;
      case 'a': case 'A': {
        if (!next) { p = base + fifth; break; }
        int nr = rootPitch(*next, tonic, lo);
        // choose octave nearest to base
        while (nr - base > 6) nr -= 12; while (base - nr > 6) nr += 12;
        p = nr + (c == 'a' ? -1 : 1);
        break;
      }
      default: break;
    }
    while (p > lo + 19) p -= 12;
    while (p < lo) p += 12;
    return p;
  }

  void bassBar(int bar, int energy, bool lastBarOfSec) {
    float base = (float)bar * S;
    int tonic = sg->tonicOf[bar];
    int nextBar = bar + 1 < sg->nBars ? bar + 1 : bar;
    const Chord &c0 = sg->ch[0][bar], &c1 = sg->ch[1][bar];
    const Chord &nxt = sg->ch[0][nextBar];
    int tonicNext = sg->tonicOf[nextBar];
    float v = 70 + 10 * energy;
    if (walkMode && S == 16) {
      int lo = sd->bassLo;
      for (int half = 0; half < 2; half++) {
        const Chord &c = half ? c1 : c0;
        bool twoChords = memcmp(&c0, &c1, sizeof(Chord)) != 0;
        int beats = twoChords ? 2 : 4;
        if (!twoChords && half == 1) break;
        const Chord &target = (half == 1 || !twoChords) ? nxt : c1;
        int tTonic = (half == 1 || !twoChords) ? tonicNext : tonic;
        int rootP = rootPitch(c, tonic, lo);
        int targP = rootPitch(target, tTonic, lo);
        while (targP - rootP > 8) targP -= 12; while (rootP - targP > 8) targP += 12;
        int pitches[4]; pitches[0] = rootP;
        int fifth = 7, third = 4;
        for (int k = 0; k < c.n; k++) { if (c.iv[k] >= 6 && c.iv[k] <= 8) fifth = c.iv[k]; if (c.iv[k] >= 3 && c.iv[k] <= 4) third = c.iv[k]; }
        if (beats == 4) {
          int opts[3] = {rootP + third, rootP + fifth, rootP + 9};
          pitches[1] = opts[rng.r(2)];
          int dir = targP >= pitches[1] ? 1 : -1;
          int cand = pitches[1] + dir * (1 + rng.r(2) * 2);
          if (rng.p(50)) cand = rootP + (rng.p(50) ? fifth : third);
          if (cand == pitches[1]) cand += dir * 2;
          pitches[2] = cand;
          int ap = targP + (pitches[2] > targP ? 1 : -1);
          if (ap == pitches[2]) ap += (ap > targP ? 1 : -1);
          pitches[3] = ap;
        } else {
          pitches[1] = targP + (rootP > targP ? 1 : -1);
        }
        for (int b = 0; b < beats; b++) {
          int p = pitches[b];
          while (p > lo + 19) p -= 12; while (p < lo) p += 12;
          float s0 = half * (S / 2) + b * 4, s1 = s0 + 4;
          put(R_BASS, p, (int)v + (b == 0 ? 8 : 0), base + s0, base + s1 - 0.25f);
        }
      }
      return;
    }
    // pattern based
    const char *pat = sd->bassPat[(energy >= 2 && sd->bassPat[1]) ? bB : bA];
    if (!pat) return;
    int len = (int)strlen(pat);
    int hits[32], nh = 0;
    for (int st = 0; st < S && st < len; st++) if (pat[st] != '.') hits[nh++] = st;
    for (int i = 0; i < nh; i++) {
      int st = hits[i]; int next = i + 1 < nh ? hits[i + 1] : S;
      const Chord &c = chordAt(bar, st);
      const Chord *nc = (st * 2 >= S || (S - st) <= 4) ? &nxt : &c1;
      int p = bassNote(pat[st], c, nc, tonic, sd->bassLo);
      float gate = sd->bassGate ? sd->bassGate / 100.0f : 0.92f;
      float dur = (float)(next - st) * gate; if (dur > 12) dur = 12;
      if (sd->bassCap && dur > (float)sd->bassCap) dur = (float)sd->bassCap;
      if (dur < 1.0f) dur = 1.0f;
      int bv = (int)v + ((st % 4 == 0) ? 8 : 0);
      if (pat[st] == 'g') { bv = (int)(v * 0.5f); dur = 0.6f; }          // a ghost note: a muffled pluck between the real ones
      put(R_BASS, p, bv, base + st, base + st + dur);
    }
  }

  int pushPct() const { switch (feel) { case 0: return 22; case 21: return 18; case 1: return 12; case 11: return 18; case 12: return 10; case 7: return 8; default: return 0; } }

  // ---- chords (comp)
  // Five strings of an open-position guitar chord: low root, fifth, root, third, and the seventh or fifth on top.
  int guitarVoice(const Chord &c, int tonic, int *out) {
    int third = -1, fifth = 7, sev = -1;
    for (int k = 0; k < c.n; k++) {
      int iv = c.iv[k];
      if (iv >= 3 && iv <= 5) third = iv; else if (iv >= 6 && iv <= 8) fifth = iv; else if (iv >= 9 && iv <= 11) sev = iv;
    }
    int root = rootPitch(c, tonic, 40);          // E2 to D#3, an octave above the bass
    int n = 0;
    out[n++] = root; out[n++] = root + fifth; out[n++] = root + 12;
    if (third >= 0) out[n++] = root + 12 + third;
    out[n++] = root + 12 + (sev >= 0 ? sev : fifth);
    return n;
  }
  int chordVoicing(const Chord &c, int tonic, int *out) {
    if (sd->cv == 1) return guitarVoice(c, tonic, out);
    int n = voice(c, tonic, sd->chLo, sd->chHi, R_CHORD, out, true);
    if (sd->cv == 2 && n > 3) { for (int k = 0; k < 3; k++) out[k] = out[n - 3 + k]; n = 3; }   // the top three strings
    return n;
  }
  std::vector<char> skipFirst;
  void compBar(int bar, int energy, int compIdx) {
    const Comp &cp = sd->comp[compIdx];
    float base = (float)bar * S;
    int tonic = sg->tonicOf[bar];
    int len = (int)strlen(cp.pat);
    int hits[32], nh = 0;
    for (int st = 0; st < S && st < len; st++) if (cp.pat[st] != '.') hits[nh++] = st;
    if (bar < (int)skipFirst.size() && skipFirst[bar] && nh > 1 && hits[0] == 0) { memmove(hits, hits + 1, sizeof(int) * (nh - 1)); nh--; }   // this bar's first chord was already played a step early
    int vb = 54 + 12 * energy;
    int arpIdx = 0; bool down = true; int boom = 0, pick = 0;
    int vo[8]; int nv = 0; const Chord *lastC = nullptr; int lastHalf = -1;
    for (int i = 0; i < nh; i++) {
      int st = hits[i]; int nextSt = i + 1 < nh ? hits[i + 1] : S;
      int half = st * 2 >= S ? 1 : 0;
      const Chord *cptr = &sg->ch[half][bar];
      bool push = false;   // anticipation: the last chord of the bar jumps in a step early with the next bar's chord
      if (i == nh - 1 && st >= S - 4 && S == 16 && bar + 1 < sg->nBars - 1 && cp.mode == CM_BLOCK && pushPct() && rng.p(pushPct())) {
        push = true; cptr = &sg->ch[0][bar + 1]; if (bar + 1 >= (int)skipFirst.size()) skipFirst.resize(sg->nBars + 2, 0); skipFirst[bar + 1] = 1;
      }
      const Chord &c = *cptr;
      if (push) st = S - 1;
      if (half != lastHalf || lastC == nullptr || push) { nv = chordVoicing(c, tonic, vo); lastHalf = half; lastC = &c; }
      char ch = cp.pat[st];
      bool differs = memcmp(&sg->ch[0][bar], &sg->ch[1][bar], sizeof(Chord)) != 0;
      float limit = (half == 0 && differs) ? (float)(S / 2) : (float)S;
      if (push) limit = (float)S + 3.0f;
      float room = std::max(0.6f, limit - st - 0.2f);
      int vel = vb + (ch == 'X' ? 12 : ch == 'o' ? -16 : 0) + ((st % 4 == 0) ? 4 : 0);
      float gap = (float)(nextSt - st);
      if (push) gap = 4.0f;
      switch (cp.mode) {
        case CM_BLOCK: {
          float d = std::min(std::min(gap, 6.0f) * 0.9f, room);
          if (ch == 'o') d = std::min(d, 1.0f);
          for (int k = 0; k < nv; k++) put(R_CHORD, vo[k], vel - (k > 2 ? 6 : 0), base + st, base + st + d);
          break;
        }
        case CM_STRUM: {
          float d = std::min(std::min(gap, 4.0f) * (S == 12 ? 0.9f : 0.62f), room);
          for (int k = 0; k < nv; k++) {
            int idx = down ? k : nv - 1 - k;
            put(R_CHORD, vo[idx], vel - 4, base + st, base + st + d, 0.011f * k);
          }
          down = !down; break;
        }
        case CM_STAB: {        // short, dry chords: reggae skank, funk chops and the muted scratches between them
          bool mute = ch == 'o';
          float L = mute ? 0.35f : (sd->stabLen ? sd->stabLen / 10.0f : 0.8f);
          float d = std::min(L, room);
          int sv = vel + (mute ? -12 : 0);
          for (int k = 0; k < nv; k++) put(R_CHORD, vo[sd->cv == 2 ? nv - 1 - k : k], sv, base + st, base + st + d, 0.005f * k);
          break;
        }
        case CM_BOOM: {        // guitar: B = bass string (root, then fifth), x = down strum, u = up strum, p = a picked string
          if (nv < 3) break;
          if (ch == 'B') {
            int p = (boom++ & 1) ? vo[1] : vo[0];
            put(R_CHORD, p, vel + 2, base + st, base + st + std::min(gap * 0.9f, 4.0f));
          } else if (ch == 'x') {
            for (int k = 1; k < nv; k++) put(R_CHORD, vo[k], vel - 2, base + st, base + st + std::min(gap * 0.8f, 3.0f), 0.009f * k);
          } else if (ch == 'u') {
            for (int k = 0; k < 3; k++) put(R_CHORD, vo[nv - 1 - k], vel - 14, base + st, base + st + 1.3f, 0.007f * k);
          } else if (ch == 'p') {
            static const int ord[4] = {2, 3, 4, 3}; int idx = ord[pick++ & 3]; if (idx >= nv) idx = nv - 1;
            put(R_CHORD, vo[idx], vel - 6, base + st, base + st + std::min(gap * 1.3f, 3.5f));
          }
          break;
        }
        case CM_SUS: {
          float d = std::min(gap * 0.98f, room + 0.2f);
          for (int k = 0; k < nv; k++) put(R_CHORD, vo[k], vel - 8, base + st, base + st + d, 0.004f * k);
          break;
        }
        case CM_ARP: case CM_ARPUD: case CM_ALB: {
          int idx;
          if (cp.mode == CM_ARP) idx = arpIdx % nv;
          else if (cp.mode == CM_ARPUD) { int period = nv > 1 ? 2 * nv - 2 : 1; int q = arpIdx % period; idx = q < nv ? q : period - q; }
          else { static const int alb[4] = {0, -1, 1, -1}; int a = alb[arpIdx & 3]; idx = a < 0 ? nv - 1 : (a >= nv ? nv - 1 : a); if (nv >= 4 && a == 1) idx = 1; }
          arpIdx++;
          float d = std::min(std::min(gap * 2.2f, 10.0f), room);
          put(R_CHORD, vo[idx], vel - 4 + (idx == 0 ? 6 : 0), base + st, base + st + d);
          break;
        }
      }
    }
  }

  // ---- extra voices
  void arpGuitarBar(int bar, int energy) {      // R_Y: a clean guitar picking the chord in eighths
    float base = (float)bar * S; int tonic = sg->tonicOf[bar];
    static const int ord[8] = {0, 2, 3, 4, 3, 2, 3, 1};
    int vo[8]; int nv = 0; int half = -1;
    for (int k = 0; k < 8; k++) {
      int st = k * (S / 8); int h = st * 2 >= S ? 1 : 0;
      if (h != half) { nv = guitarVoice(sg->ch[h][bar], tonic, vo); half = h; }
      int idx = ord[k]; if (idx >= nv) idx = nv - 1;
      put(R_Y, vo[idx], 44 + 8 * energy + (k % 4 == 0 ? 6 : 0), base + st, base + st + 4.5f);
    }
  }
  void powerChordBar(int bar, int energy) {     // R_Z: distorted power chords (root, fifth, octave) held for the chord
    float base = (float)bar * S; int tonic = sg->tonicOf[bar];
    bool differs = memcmp(&sg->ch[0][bar], &sg->ch[1][bar], sizeof(Chord)) != 0;
    static const int ofs[3] = {0, 7, 12};
    for (int h = 0; h < 2; h++) {
      if (h == 1 && !differs) break;
      const Chord &c = sg->ch[h][bar];
      float from = h * (S / 2), len = differs ? S / 2 : S;
      int root = rootPitch(c, tonic, 40);
      for (int k = 0; k < 3; k++) put(R_Z, root + ofs[k], 74 + 6 * energy, base + from, base + from + len * 0.97f, 0.006f * k);
    }
  }

  // ---- pad
  void padSpan(int bar0, int bar1, int energy) {   // chord pad over [bar0, bar1), merging identical neighbouring chords
    int slots = (bar1 - bar0) * 2, i = 0;
    while (i < slots) {
      int b = bar0 + i / 2, h = i % 2;
      const Chord &c = sg->ch[h][b]; int tn = sg->tonicOf[b];
      int j = i + 1;
      while (j < slots) { int b2 = bar0 + j / 2, h2 = j % 2; if (memcmp(&sg->ch[h2][b2], &c, sizeof(Chord)) != 0 || sg->tonicOf[b2] != tn) break; j++; }
      float from = (float)(bar0 * S + i * (S / 2)), to = (float)(bar0 * S + j * (S / 2));
      int vo[8]; int nv = voice(c, tn, sd->padLo, sd->padLo + 17, R_PAD, vo, false);
      for (int k = 0; k < nv; k++) put(R_PAD, vo[k], 44 + 8 * energy, from, to - 0.05f, 0.0f, true);
      i = j;
    }
  }

  // ---- melody
  const int *weights() const {
    static const int W16[16] = {5, 1, 3, 1, 4, 1, 3, 1, 5, 1, 3, 1, 4, 1, 3, 1};
    static const int WJ[12] = {5, 1, 3, 1, 3, 1, 4, 1, 3, 1, 3, 1};
    static const int WW[12] = {5, 1, 2, 1, 3, 1, 2, 1, 3, 1, 2, 1};
    if (S == 16) return W16;
    return sd->bpmLo >= 130 ? WJ : WW;
  }
  void genMotif(std::vector<MNote> &m, int dens) {
    const int *w = weights();
    m.clear();
    for (int tries = 0; tries < 20; tries++) {
      m.clear();
      if (feel == 23) {          // Hymn: a congregational tune, mostly quarter notes with a half note or a dotted figure at the line ends
        static const int HP[6][8] = {{0, 4, 8, 12, 16, 20, 24, -1}, {0, 6, 8, 12, 16, 20, 24, -1}, {0, 4, 8, 12, 16, 20, 22, 24},
                                     {0, 8, 12, 16, 20, 24, -1, -1}, {0, 4, 8, 12, 16, 18, 20, 24}, {0, 4, 8, 14, 16, 20, 24, -1}};
        const int *hp = HP[rng.r(6)];
        for (int k = 0; k < 8 && hp[k] >= 0; k++) m.push_back({hp[k], 1, 0});
        break;
      }
      for (int b = 0; b < 2; b++)
        for (int s = 0; s < S; s++) {
          int p = dens * w[s] / 5 * (b == 1 ? 90 : 100) / 100;
          bool onset = rng.r(100) < p;
          if (s == 0 && b == 0 && rng.p(75)) onset = true;
          if (onset && !m.empty() && b * S + s - m.back().step < 1) onset = false;
          if (onset) m.push_back({b * S + s, 1, 0});
        }
      // breath at the end of the 2nd bar
      if (rng.p(55)) { while (m.size() > 3 && m.back().step >= 2 * S - S / 4) m.pop_back(); }
      if (m.size() >= 3 && m.size() <= 12) break;
    }
    if (m.size() < 3) { m.clear(); m.push_back({0, 1, 0}); m.push_back({S / 2, 1, 1}); m.push_back({S, 1, -1}); m.push_back({S + S / 2, 1, 1}); }
    for (size_t i = 0; i < m.size(); i++) {
      int next = i + 1 < m.size() ? m[i + 1].step : 2 * S;
      int len = next - m[i].step; int cap = (w[m[i].step % S] >= 4) ? (feel == 20 ? 16 : 8) : (feel == 20 ? 8 : 5); if (len > cap) len = cap;
      m[i].len = len < 1 ? 1 : len;
    }
    // contour
    int off = 0, lastv = 0;
    for (size_t i = 0; i < m.size(); i++) {
      int v;
      if (i == 0) { static const int st[5] = {0, 0, 1, -1, 2}; v = st[rng.r(5)]; }
      else {
        int roll = rng.r(100);
        if (abs(lastv) >= 3) v = lastv > 0 ? -1 - rng.r(2) : 1 + rng.r(2);
        else if (roll < 12) v = 0;
        else if (roll < 40) v = 1; else if (roll < 68) v = -1;
        else if (roll < 78) v = 2; else if (roll < 88) v = -2;
        else if (roll < 94) v = 3; else v = -3;
        if (off > 4 && v > 0) v = -v; if (off < -4 && v < 0) v = -v;
      }
      m[i].mv = v; off += v; lastv = v;
    }
  }

  // Plays a 2-bar motif starting at bar0. returns the last pitch.
  int playMotif(const std::vector<MNote> &m, int bar0, int anchor, int shift, bool invert, int cad, int energy, char type, bool thin) {
    int lo = sd->melLo, hi = sd->melHi;
    const int *w = weights();
    int prev = anchor;
    int n = (int)m.size();
    for (int i = 0; i < n; i++) {
      const MNote &mn = m[i];
      int bar = bar0 + mn.step / S; if (bar >= sg->nBars) break;
      int st = mn.step % S;
      if (thin && w[st] <= 1 && rng.p(55) && i != n - 1 && i != 0) continue;
      int tonic = sg->tonicOf[bar];
      const Chord &c = chordAt(bar, st);
      int mv = invert ? -mn.mv : mn.mv;
      int p;
      if (i == 0) { p = nearestChordTone(anchor, c, tonic, lo, hi); p = moveScale(p, shift + (invert ? -mv : mv) * 0, tonic, scMask); p = nearestChordTone(p, c, tonic, lo, hi); }
      else { p = moveScale(prev, mv, tonic, scMask); }
      while (p > hi) p -= 12; while (p < lo) p += 12;
      bool strong = w[st] >= 4 || mn.len >= 4;
      bool blues = sd->scMaj == SC_BLUES;
      if (strong && !(blues && rng.p(18))) { int q = nearestChordTone(p, c, tonic, lo, hi); if (abs(q - p) <= 3) p = q; }
      // avoid sitting a semitone away from a chord tone (except in the blues, where that is the sound)
      auto avoid = [&](int q) {
        if (blues) return false;
        for (int k = 0; k < c.n + (sd->ext9 > 50 ? 1 : 0); k++) {
          int iv = k < c.n ? c.iv[k] : 14;
          int d = ((q - tonic - c.root - iv) % 12 + 12) % 12;
          if (d == 1 || d == 11) return true;
        }
        return false;
      };
      if (!chordHas(c, tonic, p) && avoid(p)) {
        int dir = mv < 0 ? -1 : 1;
        int a = moveScale(p, dir, tonic, scMask), b2 = moveScale(p, -dir, tonic, scMask);
        if (!avoid(a)) p = a; else if (!avoid(b2)) p = b2;
      }
      // don't just repeat the previous note (unless the motif asks for it now and then)
      if (i > 0 && p == prev && !rng.p(feel == 11 ? 45 : 12)) {
        int dir = mv < 0 ? -1 : (mv > 0 ? 1 : (rng.p(50) ? 1 : -1));
        int q = p;
        if (strong) { for (int d = 1; d <= 7; d++) { int a = p + dir * d, b2 = p - dir * d; if (a >= lo && a <= hi && chordHas(c, tonic, a)) { q = a; break; } if (b2 >= lo && b2 <= hi && chordHas(c, tonic, b2)) { q = b2; break; } } }
        else q = moveScale(p, dir, tonic, scMask);
        p = q;
      }
      while (p > hi) p -= 12; while (p < lo) p += 12;
      // last note cadence
      if (i == n - 1 && cad) {
        const Chord &lc = c; int lt = tonic;
        int target = (lc.root + lt) % 12;
        int iv3 = 4; for (int k = 0; k < lc.n; k++) if (lc.iv[k] == 3 || lc.iv[k] == 4) iv3 = lc.iv[k];
        int pc = cad == 2 ? ((rng.p(60) ? target : (target + iv3) % 12)) : ((target + (rng.p(50) ? 7 : iv3)) % 12);
        int best = p, bd = 99;
        for (int q = lo; q <= hi; q++) if (q % 12 == pc && abs(q - p) < bd) { bd = abs(q - p); best = q; }
        p = best;
      }
      int len = mn.len;
      if (i == n - 1 && cad) len = std::max(len, S - st > 6 ? 6 : S - st);
      float g0 = (float)bar0 * S + mn.step, g1 = g0 + len * (sd->gate / 100.0f);
      if (g1 > g0 + len) g1 = g0 + len;
      int vel = 62 + 11 * energy + (w[st] >= 4 ? 8 : 0) + (i == n - 1 ? -4 : 0);
      { int lift = (p - anchor) / 2; if (lift > 5) lift = 5; if (lift < -5) lift = -5; vel += lift; if (len <= 1) vel -= 5; }
      // a chromatic "scoop" into some long, on-beat notes where the genre speaks that way
      if ((feel == 0 || feel == 11 || feel == 12 || feel == 21) && i > 0 && len >= 4 && w[st] >= 4 && rng.p(15) && g0 - 1.2f > (float)bar0 * S) {
        put(R_MEL, p - 1, vel - 20, g0 - 1.0f, g0 - 0.05f);
      }
      put(R_MEL, p, vel, g0, g1);
      mel.push_back({g0, g1, p, vel, energy, type});
      prev = p;
    }
    return prev;
  }

  void genMelody(const Sec &sec) {
    std::vector<MNote> &m = sec.type == 'B' ? motB : (sec.type == 'C' ? motC : motA);
    int lo = sd->melLo, hi = sd->melHi;
    int center = lo + (hi - lo) * 42 / 100 + (sec.type == 'B' ? 3 : (sec.type == 'C' ? 1 : 0));
    bool thin = sec.energy == 1 && sec.type != 'B' && sd->melDens > 40;
    static const int shifts[4] = {0, 1, 2, -1};
    int phrases = (sec.bars + 3) / 4;
    for (int ph = 0; ph < phrases; ph++) {
      int b0 = sec.bar0 + ph * 4;
      int nb = std::min(4, sec.bars - ph * 4);
      bool lastPh = ph == phrases - 1;
      bool invert = sec.type == 'C' && (ph & 1);
      int sh = sec.type == 'B' ? (ph == 1 ? 1 : 0) : shifts[ph % 4];
      int a = playMotif(m, b0, center, 0, invert, 0, sec.energy, sec.type, thin);
      if (nb >= 4) {
        playMotif(m, b0 + 2, a, sh, invert, lastPh ? 2 : 1, sec.energy, sec.type, thin);
      } else if (nb == 3) {
        playMotif(m, b0 + 2, a, sh, invert, lastPh ? 2 : 1, sec.energy, sec.type, thin);
      }
      center = std::max(lo + 3, std::min(hi - 4, a));
    }
  }

  // ---- form
  void parseForm(const char *f, std::vector<Sec> &out) {
    const char *p = f;
    while (*p) {
      while (*p == ' ') p++;
      if (!*p) break;
      char t = *p++; int n = atoi(p);
      while (*p && *p != ' ') p++;
      Sec s{}; s.type = t; s.bars = n;
      s.energy = (t == 'A') ? 1 : (t == 'B') ? 2 : (t == 'C') ? (feel == 20 ? 2 : 1) : 0;      // Power Ballad: the bridge is the guitar solo, at full energy
      out.push_back(s);
    }
  }

  // ---- sustain: lets notes ring and join the way a player's hands, pedal and bow would
  enum { C_TIGHT = 0, C_LEGATO, C_PEDAL, C_SUSTAIN };
  static int famOf(int p) {   // instrument family from a General MIDI program (1000+ are the premium piano and basses)
    if (p == 1001 || p == 1002) return 2;          // basses
    if (p == 1000 || p == 1003 || p == 1004 || (p >= 0 && p <= 5) || p == 7) return 1;   // piano
    if (p == 6) return 5;                          // harpsichord
    if ((p >= 8 && p <= 15) || p == 46) return 3;  // bells, mallets, harp: they ring on their own
    if (p >= 24 && p <= 31) return 4;              // guitars
    if (p >= 32 && p <= 39) return 2;
    if (p == 45) return 5;                         // pizzicato
    if (p >= 16 && p <= 23) return 6;              // organs and accordion
    if ((p >= 40 && p <= 44) || (p >= 48 && p <= 63) || (p >= 64 && p <= 95)) return 6;   // strings, choirs, brass, reeds, leads, pads
    return 5;
  }
  int catFor(int role) const {
    if (role == R_DRUM) return C_TIGHT;
    int kind = sd->retro, fam;
    if (sg->retro) {
      if (kind == 1) return role == R_PAD ? C_SUSTAIN : C_TIGHT;           // chip: punchy on purpose
      fam = role == R_CHORD ? (kind == 2 ? 1 : 6) : (role == R_BASS ? 2 : 6);
    } else {
      int p = sg->prog[role]; if (p < 0) return C_TIGHT; fam = famOf(p);
    }
    switch (role) {
      case R_CHORD: { static const bool hold[25] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 0}; if (!hold[feel < 0 ? 0 : (feel > 24 ? 24 : feel)]) return C_TIGHT;
        return fam == 1 ? C_PEDAL : (fam == 6 || fam == 4 || fam == 3) ? C_SUSTAIN : C_TIGHT; }
      case R_Y: if (sg->ySwap) return (fam == 5) ? C_TIGHT : C_LEGATO; return C_SUSTAIN;
      case R_PAD: case R_Z: case R_V: return C_SUSTAIN;
      case R_BASS: return feel == 11 ? C_TIGHT : C_LEGATO;               // funk bass stays choppy
      case R_X: if (sd->xMode == X_STAB || sd->xMode == X_ROLL) return C_TIGHT; return (fam == 5) ? C_TIGHT : C_LEGATO;
      case R_MEL: if (feel == 11) return C_TIGHT; return (fam == 5) ? C_TIGHT : C_LEGATO;   // funk lines stay staccato
      default: return (fam == 5) ? C_TIGHT : C_LEGATO;
    }
  }
  void shapeNotes() {
    std::vector<Nt> &nt = sg->notes;
    const float st = sg->stepSec;
    // where the chord changes
    std::vector<float> chg;
    const Chord *prev = nullptr;
    for (int b = 0; b < sg->nBars; b++) for (int h = 0; h < 2; h++) {
      const Chord &c = sg->ch[h][b];
      if (prev && (prev->root != c.root || prev->n != c.n || memcmp(prev->iv, c.iv, sizeof(int) * (c.n < 7 ? c.n : 7)) != 0))
        chg.push_back(h == 0 ? sg->barT[b] : sg->barT[b] + sg->barLen[b] * 0.5f);
      prev = &c;
    }
    const float barSec = st * S;
    const bool tightBass = (feel == 11 || feel == 13 || feel == 18 || feel == 22 || feel == 24);
    for (int r = 0; r < NR; r++) {
      int cat = catFor(r); if (cat == C_TIGHT) continue;
      std::vector<int> idx; for (int i = 0; i < (int)nt.size(); i++) if (nt[i].role == r) idx.push_back(i);   // already in time order
      for (size_t a = 0; a < idx.size(); a++) {
        Nt &n = nt[idx[a]];
        float nextOn = 1e9f;
        for (size_t b = a + 1; b < idx.size(); b++) if (nt[idx[b]].t0 > n.t0 + 0.09f) { nextOn = nt[idx[b]].t0; break; }
        float want = n.t1;
        if (cat == C_LEGATO) {
          float maxGap = (tightBass && r == R_BASS ? 1.2f : 3.5f) * st;
          if (nextOn < 1e8f && nextOn - n.t1 <= maxGap) want = nextOn + 0.04f;
          else want = n.t1 + 0.06f;                              // a little more breath before a longer rest
        } else if (cat == C_PEDAL) {
          float ce = 1e9f; for (float c : chg) if (c > n.t0 + 0.02f) { ce = c; break; }
          float cap = (n.t1 - n.t0 < 2.0f * st) ? 3.0f * st : 2.0f * barSec;     // short stabs are only helped a little
          float to = std::min(ce + 0.05f, n.t0 + cap);
          if (nextOn < 1e8f && S == 16 && nextOn - n.t0 < 1.9f * st) to = std::min(to, nextOn + 0.2f);   // busy figures keep their shape
          want = std::max(want, to);
        } else {   // sustain: held until the next hit, which it then overlaps
          float to = nextOn < 1e8f ? nextOn + 0.05f : n.t1 + 0.4f;
          want = std::max(want, std::min(to, n.t0 + 2.0f * barSec));
        }
        n.t1 = want;
      }
    }
  }

  // A wordless voice that turns up in some songs of a few styles: it either sings the melody ("vocalise"), or doubles the string pad as a choir, or both.
  // It is decided last, from the finished notes, so it never changes anything else in the song.
  void voxLayer(int style) {
    const bool choir = style == 23;                      // Hymn always has voices
    int chance = choir ? 100 : style == 4 ? 45 : style == 5 ? 50 : style == 9 ? 40 : style == 20 ? 55 : style == 6 ? 50 : style == 2 ? 30 : 0;
    if (chance <= 0 || sg->retro) return;
    if (!rng.p(chance)) return;
    int mode = rng.r(3);                      // 0 sings the melody, 1 choir under the chorus, 2 both
    if (choir) { int mp = sg->prog[R_MEL]; mode = (mp >= 52 && mp <= 54) ? 1 : 2; }     // the lead is already a voice: the choir sits under it
    if (!((sd->act[0] | sd->act[1] | sd->act[2]) & A_P)) mode = 0;     // no pad to double: the voice sings the melody
    sg->prog[R_V] = rng.r(2) ? 52 : 53;       // choir aahs or voice oohs
    size_t n0 = sg->notes.size();
    auto secType = [&](float t) {
      int b = 0; while (b + 1 < sg->nBars && sg->barT[b + 1] <= t) b++;
      return sg->secs[sg->secOf[b]].type;
    };
    for (size_t i = 0; i < n0; i++) {
      Nt n = sg->notes[i];
      char ty = secType(n.t0);
      const bool okMel = choir ? ty != 'I' : (ty == 'B' || ty == 'C'), okPad = choir ? ty != 'I' : (ty == 'B' || ty == 'C' || ty == 'O');
      if (n.role == R_MEL && mode != 1 && okMel) {
        int k = n.key; while (k > 79) k -= 12; while (k < 57) k += 12;
        sg->notes.push_back({n.t0, n.t1 + 0.05f, (uint8_t)R_V, (uint8_t)k, (uint8_t)std::max(30, (int)(n.vel * 0.72f))});
      } else if (n.role == R_PAD && mode != 0 && okPad) {
        int k = n.key; while (k > 76) k -= 12; while (k < 52) k += 12;
        sg->notes.push_back({n.t0, n.t1, (uint8_t)R_V, (uint8_t)k, (uint8_t)std::max(30, (int)(n.vel * 0.8f))});
      }
    }
  }

  // The second instrument a song hands its tune to in some sections (a different colour, never the same family as the first).
  int altProgram(int p) {
    static const int pianoAlt[5] = {73, 40, 11, 24, 71};          // flute, violin, vibes, nylon guitar, clarinet
    static const int pianoJazz[5] = {66, 59, 11, 26, 65};         // tenor sax, muted trumpet, vibes, jazz guitar, alto sax
    static const int gtrAlt[4] = {P_PIANO, 11, 73, 40};
    static const int strAlt[4] = {P_PIANO, 73, 71, 11};
    static const int windAlt[4] = {P_PIANO, 11, 40, 59};
    static const int malAlt[3] = {P_PIANO, 24, 73};
    static const int synAlt[4] = {81, 87, 98, P_PIANO};
    static const int brsAlt[3] = {73, 40, P_PIANO};
    const int *a = pianoAlt; int n = 5;
    const bool jazzy = feel == 0 || feel == 12 || feel == 21;
    if (p == 1000 || p == 1003 || p == 1004 || (p >= 0 && p <= 7)) { if (jazzy) { a = pianoJazz; n = 5; } }
    else if (p >= 8 && p <= 15) { a = malAlt; n = 3; }
    else if (p >= 24 && p <= 31) { a = gtrAlt; n = 4; }
    else if ((p >= 40 && p <= 51) || p == 52 || p == 53) { a = strAlt; n = 4; }
    else if (p >= 56 && p <= 63) { a = brsAlt; n = 3; }
    else if (p >= 64 && p <= 79) { a = windAlt; n = 4; }
    else if (p >= 80) { a = synAlt; n = 4; }
    else { a = windAlt; n = 4; }
    int q = a[rng.r(n)];
    if (q == p) q = a[(rng.r(n - 1) + 1 + (int)(q != a[0] ? 0 : 0)) % n];
    if (q == p) q = P_PIANO == p ? 73 : P_PIANO;
    return q;
  }

  void compose(Song &song, int style, uint32_t seed, const StyleDef *defs) {
    seed &= 0x7FFFFFFFu; if (!seed) seed = 1;
    const int retroFlag = (style >> 5) & 1; style &= 31;
    if (style > STYLE_LAST) style = 0;
    song = Song(); sg = &song;
    song.sdp = studio_resolve(style, seed, &song.rsd, &feel); sd = song.sdp; S = sd->S;
    song.feel = feel; song.retro = retroFlag;
    song.style = style; song.S = S; song.seed = seed;
    (void)defs;
    rng.seed(seed * 2654435761u ^ (uint32_t)(style + 1) * 0x9E3779B9u);
    memset(prevN, 0, sizeof(prevN)); memset(prevVoice, 0, sizeof(prevVoice)); mel.clear();
    song.bpm = sd->bpmLo + rng.r(sd->bpmHi - sd->bpmLo + 1);
    song.stepSec = 60.0f / (song.bpm * 4.0f);
    song.minor = rng.p(sd->minorPct) ? 1 : 0;
    song.tonic = rng.r(12);
    scIdx = song.minor ? sd->scMin : sd->scMaj; scMask = scaleMask(scIdx);
    auto pick = [&](const int *a) { int n = 0; while (a[n] >= 0 && n < 5) n++; return n ? a[rng.r(n)] : -1; };
    song.prog[R_MEL] = pick(sd->melProg); song.prog[R_CHORD] = pick(sd->chProg); song.prog[R_BASS] = pick(sd->bassProg);
    song.prog[R_PAD] = pick(sd->padProg); song.prog[R_X] = pick(sd->xProg); song.kit = pick(sd->kit);
    song.prog[R_Y] = -1; song.prog[R_Z] = -1; song.prog[R_V] = -1;
    { auto isPno = [](int p) { return p == 1000 || p == 1003 || p == 1004; };   // one piano plays both hands
      if (isPno(song.prog[R_MEL]) && isPno(song.prog[R_CHORD]) && rng.p(80)) song.prog[R_CHORD] = song.prog[R_MEL]; }
    { int any = sd->act[0] | sd->act[1] | sd->act[2];          // only styles that use the extra voices choose for them, so older songs are unchanged
      if (any & A_Y) song.prog[R_Y] = pick(sd->yProg);
      if (any & A_Z) song.prog[R_Z] = pick(sd->zProg); }
    walkMode = sd->walk == 2 ? rng.r(2) : sd->walk;
    int nComp = 0; while (nComp < 5 && sd->comp[nComp].pat) nComp++;
    cA = rng.r(nComp); cB = nComp > 1 ? (cA + 1 + rng.r(nComp - 1)) % nComp : cA; cC = rng.r(nComp); cI = cA;
    int nB = 0; while (nB < 5 && sd->bassPat[nB]) nB++;
    bA = nB ? rng.r(nB) : 0; bB = nB > 1 ? (bA + 1 + rng.r(nB - 1)) % nB : bA;
    // form
    int nF = 0; while (nF < 4 && sd->form[nF]) nF++;
    parseForm(sd->form[rng.r(nF)], song.secs);
    // ---- variety. Every style: the order of the sections, the way the song begins, and who plays the tune are decided per song.
    const int anyActs = sd->act[0] | sd->act[1] | sd->act[2];
    const bool fixedForm = feel == 23;                         // a hymn is sung through in its own order
    if (!fixedForm) {
      int r = rng.r(100), firstA = -1, firstB = -1, lastB = -1, hasC = -1;
      for (int i = 0; i < (int)song.secs.size(); i++) {
        char t = song.secs[i].type;
        if (t == 'A' && firstA < 0) firstA = i;
        if (t == 'B') { if (firstB < 0) firstB = i; lastB = i; }
        if (t == 'C' && hasC < 0) hasC = i;
      }
      if (r < 18 && firstA >= 0 && firstB > firstA) {          // the hook first: a short chorus before the first verse
        Sec h{}; h.type = 'B'; h.bars = 4; h.energy = 2;
        song.secs.insert(song.secs.begin() + firstA, h); song.formMode = 1;
      } else if (r < 36 && hasC < 0 && lastB > 0) {            // an instrumental solo before the last chorus
        Sec s2{}; s2.type = 'C'; s2.bars = song.secs[lastB].bars >= 8 ? 8 : 4; s2.energy = feel == 20 ? 2 : 1;
        song.secs.insert(song.secs.begin() + lastB, s2); song.formMode = 2;
      } else if (r < 50 && firstA >= 0 && firstB - firstA >= 2 && song.secs[firstA + 1].type == 'A') {   // the chorus comes sooner: one verse fewer
        song.secs.erase(song.secs.begin() + firstA + 1); song.formMode = 3;
      }
    }
    if (!song.secs.empty() && song.secs[0].type == 'I' && !fixedForm) {      // how the song begins
      const bool hasM = (anyActs & A_M) != 0, hasGroove = (anyActs & (A_D | A_B)) != 0;
      int r = rng.r(100);
      int m = r < 30 ? 0 : (r < 45 ? 1 : (r < 60 ? 2 : (r < 70 ? 3 : (r < 85 ? 4 : 5))));
      if (m == 1 && !hasM) m = 0;
      if (m == 2 && !hasGroove) m = 0;
      if (m == 4 && !(hasM && (anyActs & (A_C | A_P)))) m = 0;
      Sec &I = song.secs[0]; const int a0 = sd->act[0];
      switch (m) {
        case 1: I.energy = 1; I.acts = (a0 | A_M | (anyActs & (A_C | A_P))) & ~A_D; break;      // the tune first, over the chords
        case 2: I.energy = 1; I.acts = (a0 | (anyActs & (A_D | A_B | A_C))) & ~A_M; break;      // the groove first
        case 3: I.energy = 1; I.acts = sd->act[1]; break;                                          // everybody at once
        case 4: I.energy = 1; I.acts = (anyActs & (A_C | A_M)) | (a0 & A_P); break;               // a soloist and the chords
        case 5: song.secs.erase(song.secs.begin()); break;                                         // straight into the first verse
        default: break;
      }
      song.introMode = m;
    }
    // who plays the tune: in some songs it passes to a second instrument in the choruses or the solo
    int swapAlt = -1, swapMode = 0;
    if (!fixedForm && (anyActs & A_M) && !(anyActs & A_Y) && song.prog[R_MEL] >= 0 && rng.p(55)) {
      swapAlt = altProgram(song.prog[R_MEL]);
      swapMode = rng.r(4);       // 0 choruses, 1 the solo (and the last chorus), 2 choruses and solo, 3 the last chorus and the solo
    }
    // progression banks
    const char *const *bank = song.minor ? sd->min : sd->maj;
    int nP = 0; while (nP < 8 && bank[nP]) nP++;
    int pa = rng.r(nP), pb = nP > 1 ? (pa + 1 + rng.r(nP - 1)) % nP : pa, pc = nP > 2 ? (pb + 1 + rng.r(nP - 1)) % nP : pb;
    if (pc == pa && nP > 2) pc = (pa + 2) % nP;
    if (feel == 23) pb = pc = pa;        // and one set of chords
    // extend to a good length
    auto totalBars = [&]() { int t = 0; for (auto &s : song.secs) t += s.bars; return t; };
    float barSec = song.stepSec * S;
    while (totalBars() * barSec < 150.0f && song.secs.size() < 24) {
      // a longer song goes round again: verse and chorus alternate (a verse after a chorus, a chorus after a verse), so it never drones on one section
      int at = (int)song.secs.size() - 1;
      const char want = (song.secs[at - 1].type == 'B') ? 'A' : 'B';
      Sec rep = song.secs[std::max(0, at - 1)];
      for (int i = at - 1; i >= 0; i--) if (song.secs[i].type == want) { rep = song.secs[i]; break; }
      if (rep.type == 'I' || rep.type == 'O') rep = song.secs[std::max(1, at - 1)];
      rep.acts = -1; rep.energy = rep.type == 'A' ? 1 : (rep.type == 'B' ? 2 : rep.energy);
      song.secs.insert(song.secs.begin() + at, rep);
    }
    // modulation: lift the last chorus
    int lastB = -1; int countB = 0;
    for (int i = 0; i < (int)song.secs.size(); i++) if (song.secs[i].type == 'B') { lastB = i; countB++; }
    if (sd->modUp && countB >= 2 && lastB >= 0) song.secs[lastB].tonicShift = 2;
    int bar = 0;
    for (auto &s : song.secs) { s.bar0 = bar; bar += s.bars; s.prog = (s.type == 'B') ? pb : (s.type == 'C') ? pc : pa; }
    song.nBars = bar;
    // chords per bar
    song.ch[0].reserve(bar); song.ch[1].reserve(bar);
    for (int si = 0; si < (int)song.secs.size(); si++) {
      Sec &s = song.secs[si];
      std::vector<Chord> pr[2];
      int L = parseProg(bank[s.prog], pr);
      if (L <= 0) { fprintf(stderr, "bad progression: %s\n", bank[s.prog]); L = parseProg("I", pr); }
      for (int b = 0; b < s.bars; b++) {
        song.ch[0].push_back(pr[0][b % L]); song.ch[1].push_back(pr[1][b % L]);
        song.tonicOf.push_back((song.tonic + s.tonicShift) % 12); song.secOf.push_back(si);
      }
    }
    // ending: tonic chord, with a cadence into it
    {
      int last = song.nBars - 1;
      std::vector<Chord> pr[2]; parseProg(song.minor ? sd->endMin : sd->endMaj, pr);
      song.ch[0][last] = pr[0][0]; song.ch[1][last] = pr[0][0];
      if (last >= 1) {
        std::vector<Chord> cd[2];
        const char *cad = (feel == 23) ? "IV" : rng.p(65) ? (song.minor ? "V7" : "V7") : (song.minor ? "iv" : "IV");   // a hymn ends on the plagal Amen
        parseProg(cad, cd);
        song.ch[0][last - 1] = cd[0][0]; song.ch[1][last - 1] = cd[0][0];
      }
    }
    // tempo map
    song.barT.assign(song.nBars + 2, 0); song.barLen.assign(song.nBars + 2, barSec);
    if (sd->ritard) {
      float f[3] = {1.07f, 1.16f, 1.38f};
      for (int k = 0; k < 3; k++) { int b = song.nBars - 3 + k; if (b >= 0) song.barLen[b] = barSec * f[k]; }
    }
    song.barLen[song.nBars - 1] *= 1.5f;   // fermata
    song.barT[0] = 0; for (int b = 1; b <= song.nBars; b++) song.barT[b] = song.barT[b - 1] + song.barLen[b - 1];
    song.barT[song.nBars + 1] = song.barT[song.nBars] + barSec;
    song.barLen[song.nBars] = barSec;
    // motifs
    genMotif(motA, sd->melDens); genMotif(motB, std::min(100, sd->melDens + 14)); genMotif(motC, sd->melDens);
    if (feel == 23) motB = motA;       // a hymn has one tune: every verse sings it
    // dynamics map: a gentle swell across each 4-bar phrase, a lift into every chorus, a fade in the outro
    barDyn.assign(song.nBars + 4, 1.0f);
    for (int si = 0; si < (int)song.secs.size(); si++) {
      const Sec &s = song.secs[si];
      bool nextB = si + 1 < (int)song.secs.size() && song.secs[si + 1].type == 'B' && s.type != 'B';
      for (int b = s.bar0; b < s.bar0 + s.bars && b < song.nBars; b++) {
        int k = (b - s.bar0) % 4;
        float f = 0.96f + 0.03f * k;                     // 0.96 .. 1.05 across the phrase
        if (k == 3) f -= 0.02f;                           // breath at the phrase end
        if (s.type == 'B') f += 0.03f;
        if (s.type == 'I') f -= 0.06f;
        if (s.type == 'O') f -= 0.04f * (b - s.bar0 + 1) / (float)(s.bars > 0 ? s.bars : 1) + 0.02f;
        if (nextB) { int toEnd = s.bar0 + s.bars - 1 - b; if (toEnd == 1) f += 0.03f; if (toEnd == 0) f += 0.06f; }
        barDyn[b] = f;
      }
    }
    // roles per section
    int prevEnergy = 0;
    for (int si = 0; si < (int)song.secs.size(); si++) {
      Sec &s = song.secs[si];
      int acts = secActs(s);
      int endBar = s.bar0 + s.bars; bool isLastSec = si == (int)song.secs.size() - 1;
      int lastNormal = isLastSec ? endBar - 1 : endBar;    // final bar is handled separately
      int compIdx = (s.type == 'B') ? cB : (s.type == 'C') ? cC : (s.type == 'A') ? cA : cI;
      if ((acts & A_P)) padSpan(s.bar0, lastNormal, s.energy);
      for (int b = s.bar0; b < lastNormal; b++) {
        bool endPh = ((b - s.bar0) % 4 == 3) && (b + 1 < endBar);
        bool secEnd = b == endBar - 1;
        bool fillNow = (endPh || secEnd) && rng.p(sd->fillPct * (secEnd ? 5 : 2)) && s.energy >= 1;
        bool nxtB = si + 1 < (int)song.secs.size() && song.secs[si + 1].type == 'B' && s.type != 'B';
        int build = nxtB ? (b == endBar - 1 ? 2 : (b == endBar - 2 ? 1 : 0)) : 0;
        if (build == 2) fillNow = true;
        if (acts & A_D) drumBar(b, s.energy, fillNow, true, b == s.bar0 && (s.type == 'B' || (s.type == 'A' && prevEnergy == 0)) && sd->crash != -1, build);
        if (acts & A_B) bassBar(b, s.energy, secEnd);
        if (acts & A_C) compBar(b, s.energy, compIdx);
        if (acts & A_Y) arpGuitarBar(b, s.energy);
        if (acts & A_Z) powerChordBar(b, s.energy);
      }
      if ((acts & A_M) && s.type != 'O') genMelody(s);
      prevEnergy = s.energy;
    }
    // layers derived from the melody
    for (auto &n : mel) {
      if (sd->xMode == X_NONE) break;
      int e = n.energy; if (!(energyActs(e) & A_X)) continue;
      int bar = (int)(n.g0 / S); if (bar >= song.nBars - 1) continue;
      int tonic = song.tonicOf[bar];
      if (sd->xMode == X_OCT) { int p = n.pitch + 12; if (p > 100) p -= 12; put(R_X, p, (int)(n.vel * 0.78f), n.g0, n.g1); }
      else if (sd->xMode == X_THIRD) { int p = moveScale(n.pitch, -2, tonic, scMask); put(R_X, p, (int)(n.vel * 0.72f), n.g0, n.g1); }
    }
    if (sd->xMode == X_ARP) {
      for (auto &s : song.secs) {
        if (!(energyActs(s.energy) & A_X)) continue;
        int endBar = s.bar0 + s.bars; if (endBar >= song.nBars) endBar = song.nBars - 1;
        for (int b = s.bar0; b < endBar; b++) {
          int tonic = song.tonicOf[b];
          int vo[8]; int nv = 0; int half = -1; int idx = 0;
          for (int st = 0; st < S; st += 2) {
            int h = st * 2 >= S ? 1 : 0;
            if (h != half) { nv = voice(song.ch[h][b], tonic, 60, 88, R_X, vo, false); half = h; idx = 0; }
            int period = nv > 1 ? 2 * nv - 2 : 1; int q = idx % period; int k = q < nv ? q : period - q; idx++;
            put(R_X, vo[k] + (k == nv - 1 ? 0 : 0), 54 + 6 * (st % 4 == 0), (float)b * S + st, (float)b * S + st + 3.0f);
          }
        }
      }
    }
    if (sd->xMode == X_STAB && sd->xpat) {        // horn stabs, organ bubble: short punches on the pattern, answering the melody
      const int xl = (int)strlen(sd->xpat);
      for (auto &s : song.secs) {
        if (!(energyActs(s.energy) & A_X)) continue;
        int endBar = s.bar0 + s.bars; if (endBar >= song.nBars) endBar = song.nBars - 1;
        for (int b = s.bar0; b < endBar; b++) {
          int tonic = song.tonicOf[b];
          for (int st = 0; st < S && st < xl; st++) {
            if (sd->xpat[st] == '.') continue;
            if ((b - s.bar0) % 2 && !rng.p(35)) continue;                 // every other bar mostly leaves room
            int vo[8]; int nv = voice(song.ch[st * 2 >= S ? 1 : 0][b], tonic, 60, 82, R_X, vo, false);
            float L = sd->stabLen ? sd->stabLen / 10.0f + 0.4f : 1.2f;
            int top = nv > 4 ? nv - 4 : 0;
            for (int k = top; k < nv; k++) put(R_X, vo[k], 76 + 4 * s.energy, (float)b * S + st, (float)b * S + st + L, 0.004f * (k - top));
          }
        }
      }
    }
    if (sd->xMode == X_ROLL) {                      // banjo: a forward roll of eighths through the chord
      static const int ri[8] = {0, 1, 2, 0, 1, 2, 1, 2};
      for (auto &s : song.secs) {
        if (!(energyActs(s.energy) & A_X)) continue;
        int endBar = s.bar0 + s.bars; if (endBar >= song.nBars) endBar = song.nBars - 1;
        for (int b = s.bar0; b < endBar; b++) {
          int tonic = song.tonicOf[b];
          int vo[8]; int nv = 0; int half = -1;
          for (int st = 0; st < S; st += 2) {
            int h = st * 2 >= S ? 1 : 0;
            if (h != half) { nv = voice(song.ch[h][b], tonic, 57, 80, R_X, vo, false); half = h; }
            if (nv < 3) continue;
            if (rng.p(6)) continue;
            put(R_X, vo[ri[(st / 2) % 8] % nv], 50 + 6 * (st % 4 == 0) + 4 * s.energy, (float)b * S + st, (float)b * S + st + 2.2f);
          }
        }
      }
    }
    // final bar
    {
      int b = song.nBars - 1; int tonic = song.tonicOf[b];
      const Chord &c = song.ch[0][b]; float g0 = (float)b * S, g1 = g0 + S * 1.6f;
      int vo[8]; int nv = voice(c, tonic, sd->chLo, sd->chHi, R_CHORD, vo, false);
      for (int k = 0; k < nv; k++) put(R_CHORD, vo[k], 66, g0, g1, 0.05f * k, true);
      put(R_BASS, rootPitch(c, tonic, sd->bassLo), 78, g0, g1, 0, true);
      if (sd->act[2] & A_Z) { int root = rootPitch(c, tonic, 40); static const int ofs[3] = {0, 7, 12}; for (int k = 0; k < 3; k++) put(R_Z, root + ofs[k], 80, g0, g1, 0.01f * k, true); }
      if (sd->act[1] & A_Y) { int gv[8]; int gn = guitarVoice(c, tonic, gv); for (int k = 0; k < gn; k++) put(R_Y, gv[k], 56, g0, g1, 0.05f * k, true); }
      if (sd->act[0] & A_P) { int pv[8]; int pn = voice(c, tonic, sd->padLo, sd->padLo + 17, R_PAD, pv, false); for (int k = 0; k < pn; k++) put(R_PAD, pv[k], 52, g0, g1 + S * 0.4f, 0, true); }
      if (sd->act[2] & A_M) {
        int tp = rootPitch(c, tonic, sd->melLo + 4); while (tp < sd->melLo + 5) tp += 12;
        put(R_MEL, tp, 70, g0 + 0.5f, g1, 0, true);
        if (sd->xMode == X_OCT || sd->xMode == X_THIRD) put(R_X, tp + (sd->xMode == X_OCT ? 12 : -4), 54, g0 + 0.5f, g1, 0, true);
      }
      if (sd->act[1] & A_D) {
        if (sd->gr[1] && sd->gr[1][0].key) put(R_DRUM, 36, 80, g0, g0 + 2, 0, true);
        if (sd->crash != -1 && (sd->act[2] & A_D)) put(R_DRUM, 49, 80, g0, g0 + 12, 0, true);
      }
    }
    voxLayer(style);
    if (swapAlt >= 0 && !sg->retro) {                       // hand the tune to the second instrument in the chosen sections (Studio only: Retro Synth plays one voice per role)
      int lastBi = -1, nC = 0;
      for (int i = 0; i < (int)song.secs.size(); i++) { if (song.secs[i].type == 'B') lastBi = i; if (song.secs[i].type == 'C') nC++; }
      std::vector<char> sw(song.secs.size(), 0);
      for (int i = 0; i < (int)song.secs.size(); i++) {
        char t = song.secs[i].type;
        bool on = false;
        if (swapMode == 0) on = t == 'B';
        else if (swapMode == 1) on = nC ? t == 'C' : i == lastBi;
        else if (swapMode == 2) on = t == 'B' || t == 'C';
        else on = t == 'C' || i == lastBi;
        sw[i] = on;
      }
      bool any = false; for (char x : sw) any = any || x;
      if (any) {
        song.ySwap = 1; song.prog[R_Y] = swapAlt;
        for (auto &n : song.notes) {
          if (n.role != R_MEL) continue;
          int b = 0; while (b + 1 < song.nBars && song.barT[b + 1] <= n.t0) b++;
          if (sw[song.secOf[b]]) n.role = R_Y;
        }
      }
    }
    // finish: sort out overlaps, compute the end
    std::stable_sort(song.notes.begin(), song.notes.end(), [](const Nt &a, const Nt &b) { return a.t0 < b.t0; });
    if (!gStudioNoShape) shapeNotes();
    int lastOn[NR][128]; for (int r = 0; r < NR; r++) for (int k = 0; k < 128; k++) lastOn[r][k] = -1;
    float endT = 0;
    for (int i = 0; i < (int)song.notes.size(); i++) {
      Nt &n = song.notes[i];
      int pi = lastOn[n.role][n.key];
      if (pi >= 0 && song.notes[pi].t1 > n.t0 - 0.002f) song.notes[pi].t1 = std::max(song.notes[pi].t0 + 0.02f, n.t0 - 0.002f);
      lastOn[n.role][n.key] = i;
    }
    for (auto &n : song.notes) if (n.t1 > endT) endT = n.t1;
    song.endSec = endT + 3.5f;
  }
};

// ===================================================================== DSP
struct Biquad {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] = {0, 0}, z2[2] = {0, 0};
  void set(float nb0, float nb1, float nb2, float na0, float na1, float na2) { b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0; }
  void hp(float fc, float q = 0.707f) { float w = 2 * 3.14159265f * fc / SR, c = cosf(w), s = sinf(w), al = s / (2 * q); set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
  void lp(float fc, float q = 0.707f) { float w = 2 * 3.14159265f * fc / SR, c = cosf(w), s = sinf(w), al = s / (2 * q); set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
  void hshelf(float fc, float db) {
    float A = powf(10.0f, db / 40.0f), w = 2 * 3.14159265f * fc / SR, c = cosf(w), s = sinf(w), beta = sqrtf(A) * s * 1.0f;
    set(A * ((A + 1) + (A - 1) * c + beta), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - beta), (A + 1) - (A - 1) * c + beta, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - beta);
  }
  void lshelf(float fc, float db) {
    float A = powf(10.0f, db / 40.0f), w = 2 * 3.14159265f * fc / SR, c = cosf(w), s = sinf(w), beta = sqrtf(A) * s * 1.0f;
    set(A * ((A + 1) - (A - 1) * c + beta), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - beta), (A + 1) + (A - 1) * c + beta, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - beta);
  }
  inline float run(float x, int ch) { float y = b0 * x + z1[ch]; z1[ch] = b1 * x - a1 * y + z2[ch]; z2[ch] = b2 * x - a2 * y; return y; }
  void clear() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
};

struct Reverb {
  static const int N = 8;
  static const int MAXL = 6200;
  float line[N][MAXL]; int len[N]; int wp[N]; float lp[N]; float g[N]; float damp; float lfoPh[N], lfoRate[N];
  float ap[4][600]; int apLen[4]; int apPos[4];
  void init(float rt60, float size) {
    static const int base[N] = {1051, 1319, 1531, 1783, 2053, 2339, 2617, 2903};
    static const int apl[4] = {142, 107, 379, 277};
    memset(line, 0, sizeof(line)); memset(ap, 0, sizeof(ap));
    for (int i = 0; i < N; i++) {
      len[i] = (int)(base[i] * size); if (len[i] > MAXL - 8) len[i] = MAXL - 8;
      wp[i] = 0; lp[i] = 0; g[i] = powf(10.0f, -3.0f * len[i] / (SR * rt60)); lfoPh[i] = i * 0.8f; lfoRate[i] = 0.25f + 0.07f * i;
    }
    for (int i = 0; i < 4; i++) { apLen[i] = apl[i]; apPos[i] = 0; }
    damp = 0.42f;
  }
  inline void process(float in, float &outL, float &outR) {
    float x = in * 0.4f;
    for (int i = 0; i < 4; i++) { float d = ap[i][apPos[i]]; float y = d - 0.6f * x; ap[i][apPos[i]] = x + 0.6f * d; if (++apPos[i] >= apLen[i]) apPos[i] = 0; x = y; }
    float y[N];
    for (int i = 0; i < N; i++) {
      lfoPh[i] += lfoRate[i] * (6.2831853f / SR); if (lfoPh[i] > 6.2831853f) lfoPh[i] -= 6.2831853f;
      float rd = (float)wp[i] - (float)len[i] + 3.0f * sinf(lfoPh[i]);
      while (rd < 0) rd += len[i] + 8;
      int i0 = (int)rd; float fr = rd - i0; int i1 = i0 + 1;
      i0 %= (len[i] + 8); i1 %= (len[i] + 8);
      y[i] = line[i][i0] * (1 - fr) + line[i][i1] * fr;
      lp[i] += damp * (y[i] - lp[i]);
      y[i] = lp[i] * g[i];
    }
    // Hadamard 8
    for (int h = 1; h < N; h <<= 1) for (int i = 0; i < N; i += h << 1) for (int j = i; j < i + h; j++) { float a = y[j], b = y[j + h]; y[j] = a + b; y[j + h] = a - b; }
    const float sc = 0.35355339f;
    float oL = 0, oR = 0;
    for (int i = 0; i < N; i++) {
      line[i][wp[i]] = x + y[i] * sc;
      if (++wp[i] >= len[i] + 8) wp[i] = 0;
      if (i & 1) oR += (i & 2 ? -1 : 1) * line[i][(wp[i] + 7) % (len[i] + 8)]; else oL += (i & 2 ? -1 : 1) * line[i][(wp[i] + 7) % (len[i] + 8)];
    }
    outL = oL * 0.5f; outR = oR * 0.5f;
  }
};

struct PingPong {
  static const int MAXD = 44100;
  float bl[MAXD], br[MAXD]; int pos = 0, d = 22000; float fb = 0.38f, lpL = 0, lpR = 0;
  void init(int delaySamples) { memset(bl, 0, sizeof(bl)); memset(br, 0, sizeof(br)); pos = 0; d = delaySamples < 1000 ? 1000 : (delaySamples >= MAXD ? MAXD - 1 : delaySamples); lpL = lpR = 0; }
  inline void process(float in, float &oL, float &oR) {
    int rp = pos - d; if (rp < 0) rp += MAXD;
    float l = bl[rp], r = br[rp];
    lpL += 0.45f * (l - lpL); lpR += 0.45f * (r - lpR);
    bl[pos] = in + lpR * fb;      // ping-pong: left feeds from right
    br[pos] = lpL * fb;
    if (++pos >= MAXD) pos = 0;
    oL = l; oR = r;
  }
};

// ===================================================================== player
static tsf *gBase = nullptr;
static tsf *gPrem = nullptr;   // optional premium bank (sampled piano and basses); presets are addressed as program 1000 + n
static int gmFallback(int prog) {   // what plays when the premium bank is absent
  switch (prog) { case 1000: return 0; case 1001: return 32; case 1002: return 33; case 1003: return 1; case 1004: return 2; default: return prog >= 1000 ? 0 : prog; }
}
static std::mutex gFontLock;
static const float ROLE_PAN[NR] = {0.5f, 0.5f, 0.38f, 0.58f, 0.5f, 0.70f, 0.30f, 0.62f, 0.50f};
static const float ROLE_WIDE[NR] = {0.12f, 0.0f, 0.42f, 0.26f, 0.55f, 0.45f, 0.45f, 0.40f, 0.60f};
static const int ROLE_WDLY[NR] = {300, 0, 480, 590, 760, 400, 520, 650, 720};   // samples (7..17 ms)
static const float ROLE_SEND[NR] = {0.10f, 0.0f, 0.28f, 0.32f, 0.45f, 0.38f, 0.32f, 0.22f, 0.55f};
static const float ROLE_HP[NR] = {40.0f, 0.0f, 110.0f, 160.0f, 120.0f, 200.0f, 100.0f, 90.0f, 150.0f};
static const int STYLE_COUNT_MAX = 32;
// Retro level trims [voicing][role]; the sampled mix is the reference. Measured with tools/calib.py
static const float RETRO_TRIM[3][NR] = {
  {0.62f, 1.0f, 1.4f, 1.25f, 1.7f, 1.5f},
  {0.62f, 1.0f, 1.4f, 1.25f, 1.7f, 1.5f},
  {0.62f, 1.0f, 1.4f, 1.25f, 1.7f, 1.5f}};

struct Studio {
  float rPan[NR], rWide[NR], rSend[NR], rHp[NR]; int rWdly[NR];   // the role tables above, copied per song (a swapped melody voice takes the melody's place)
  tsf *t[NR] = {nullptr};        // the synth that is playing for each role this song
  tsf *tb[NR] = {nullptr};       // copy of the base bank
  tsf *tp[NR] = {nullptr};       // copy of the premium bank (if loaded)
  retro::RetroSynth rs[NR];      // Retro Synth voices (used instead of the samplers when song.retro)
  bool retroOn = false;
  Song song; std::vector<Ev> ev; size_t evi = 0; uint64_t pos = 0, endPos = 0;
  int curStyle = 0; int curRetro = 0; uint32_t curSeed = 1; bool autoOn = false; int vol = 128;
  int pool[6] = {0, 0, 0, 0, 0, 0}; int poolN = 0; bool poolRand = false;
  uint32_t melOn = 0; int melHeld = 0;      // lead guitar: when the sounding note began (for its vibrato) and how many are held
  float fade = 0; int fadeDir = 1; bool haveSong = false;
  int reqStyle = -1; uint32_t reqSeed = 0;
  uint32_t ctlState = 2463534242u;
  uint32_t autoLeft = 0;
  Biquad hp[NR]; Biquad tilt, warm, lowcut, pres, air;
  float wbuf[NR][1024]; int wpos = 0;
  Reverb *rv = nullptr; PingPong dly;
  float stW = 1.0f, stSpace = 1.0f, stTone = 0.0f; float panW = -1.0f;   // soundstage: width, reverb/delay amount, treble in dB
  float env = 0; float revLevel = 0.2f, dlyLevel = 0.0f; float masterTrim = 1.0f; bool lofi = false;
  uint32_t noise = 12345;
  float roleGain[NR];
  float *bus[NR] = {nullptr};
  Composer comp;
  std::vector<int16_t> dummy;

  uint32_t ctl() { ctlState ^= ctlState << 13; ctlState ^= ctlState >> 17; ctlState ^= ctlState << 5; return ctlState; }

  void alloc() {
    if (!rv) rv = new Reverb();
    for (int r = 0; r < NR; r++) if (!bus[r]) bus[r] = new float[1024];
  }
  void makeTsf() {
    if (!gBase) return;
    for (int r = 0; r < NR; r++) {
      int mv = r == R_DRUM ? 24 : (r == R_PAD ? 24 : (r == R_BASS ? 10 : 28));
      if (!tb[r]) { tb[r] = tsf_copy(gBase); tsf_set_output(tb[r], TSF_STEREO_INTERLEAVED, SR, 0.0f); tsf_set_max_voices(tb[r], mv); }
      if (gPrem && !tp[r]) { tp[r] = tsf_copy(gPrem); tsf_set_output(tp[r], TSF_STEREO_INTERLEAVED, SR, 0.0f); tsf_set_max_voices(tp[r], mv); }
      if (!t[r]) t[r] = tb[r];
    }
  }

  void startSong(int style, uint32_t seed) {
    int cnt; const StyleDef *defs = studio_styles(&cnt);
    int sid = style & 31, rflag = (style >> 5) & 1;
    if (sid >= cnt) sid = 0;
    if (!gBase) rflag = 1;                       // without the SoundFont only Retro Synth can play
    seed &= 0x7FFFFFFFu; curStyle = sid; curRetro = rflag; curSeed = seed ? seed : 1;   // 31-bit seeds: bit 31 of a song code is the mode
    comp.compose(song, sid | (rflag << 5), curSeed, defs);
    const StyleDef &sd = *song.sdp;
    retroOn = rflag != 0;
    // events
    ev.clear(); ev.reserve(song.notes.size() * 2);
    for (const Nt &n : song.notes) {
      ev.push_back({(uint32_t)(n.t0 * SR), n.role, n.key, n.vel});
      ev.push_back({(uint32_t)(n.t1 * SR), n.role, n.key, 0});
    }
    std::stable_sort(ev.begin(), ev.end(), [](const Ev &a, const Ev &b) { return a.t != b.t ? a.t < b.t : (a.vel == 0 && b.vel != 0); });
    evi = 0; pos = 0; endPos = (uint64_t)(song.endSec * SR);
    melOn = 0; melHeld = 0;
    alloc(); if (!retroOn) makeTsf();
    static const float vols[NR] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
    for (int r = 0; r < NR; r++) {
      int q = (r == R_Y && song.ySwap) ? (int)R_MEL : r;
      rPan[r] = ROLE_PAN[q]; rWide[r] = ROLE_WIDE[q]; rSend[r] = ROLE_SEND[q]; rHp[r] = ROLE_HP[q]; rWdly[r] = ROLE_WDLY[q];
    }
    for (int r = 0; r < NR; r++) {
      roleGain[r] = vols[r] * (r == R_V ? 38 : ((r == R_Y && song.ySwap) ? sd.vol[R_MEL] : sd.vol[r])) / 100.0f * 1.0f;
      if (retroOn) {
        static const float RG[NR] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};   // retro level trims, set by measurement
        roleGain[r] *= RG[r] * RETRO_TRIM[song.sdp->retro < 0 || song.sdp->retro > 2 ? 0 : song.sdp->retro][r];
        rs[r].reset(sd.retro, r < 6 ? r : R_CHORD); rs[r].seed = 12345u + (uint32_t)r * 777u;
        t[r] = nullptr;
        hp[r].clear();
        if (rHp[r] > 0) hp[r].hp(rHp[r]); else hp[r].set(1, 0, 0, 1, 0, 0);
        continue;
      }
      if (!tb[r]) continue;
      tsf_reset(tb[r]); if (tp[r]) tsf_reset(tp[r]);
      int prog = r == R_DRUM ? song.kit : song.prog[r];
      if (prog >= 1000 && tp[r] && tsf_get_presetcount(tp[r]) > prog - 1000) {
        t[r] = tp[r]; prog -= 1000;
        static const float PG[5] = {2.1f, 1.7f, 3.4f, 2.4f, 2.6f};   // level match: the sampled instruments are recorded quieter than the GM bank
        if (prog >= 0 && prog < 5) roleGain[r] *= PG[prog];
      }
      else { t[r] = tb[r]; if (prog >= 1000) prog = gmFallback(prog); }
      if (prog >= 0) tsf_channel_set_presetnumber(t[r], 0, prog, r == R_DRUM ? 1 : 0);
      tsf_channel_set_volume(t[r], 0, 1.0f);
      tsf_channel_set_pan(t[r], 0, rPan[r]); panW = -1.0f;
      for (int k = 0; k < 4; k++) tsf_render_float(t[r], bus[r], 512, 0);   // let the quick-released voices die so a song always starts clean
      hp[r].clear();
      if (rHp[r] > 0) hp[r].hp(rHp[r]); else hp[r].set(1, 0, 0, 1, 0, 0);
    }
    rv->init(sd.revT / 10.0f, 1.0f);
    dly.init((int)(3.0f * song.stepSec * SR));
    revLevel = sd.rev / 100.0f * 0.8f; dlyLevel = sd.dly / 100.0f * 0.8f;
    lofi = sd.lofi != 0;
    tilt.hshelf(9000.0f, 2.0f + (float)sd.tilt - (sd.lofi ? 5.0f : 0.0f) + stTone);
    pres.hshelf(3200.0f, sd.lofi ? 1.0f : 3.5f);
    warm.lshelf(200.0f, -0.8f);
    memset(wbuf, 0, sizeof(wbuf)); wpos = 0; pres.clear(); air.clear();
    lowcut.hp(28.0f);
    tilt.clear(); warm.clear(); lowcut.clear();
    if (lofi) { /* lo-fi: roll off the top */ }
    env = 0; noise = 12345;
    haveSong = true;
  }

  void nextSong() {
    int cnt; studio_styles(&cnt);
    int st = curStyle | (curRetro << 5);
    if (reqStyle >= 0) { st = reqStyle; curSeed = reqSeed ? reqSeed : (ctl() | 1u); reqStyle = -1; }
    else {
      curSeed = ctl() | 1u;
      if (poolN > 0) {                       // a preset: the next genre on its list, in order or at random
        int n = poolN, cur = curStyle | (curRetro << 5), at = -1;
        for (int i = 0; i < n; i++) if (pool[i] == cur) at = i;
        if (poolRand) { int k; int guard = 0; do { k = pool[ctl() % (uint32_t)n]; } while (n > 1 && k == cur && ++guard < 20); st = k; }
        else st = pool[(at + 1) % n];
      } else if (autoOn) {
        static const int RETRO_IDS[8] = {13, 14, 15, 12, 16, 17, 18, 19};
        if (curRetro) { int k; do { k = RETRO_IDS[ctl() % 8]; } while (k == curStyle); st = k | 32; }
        else { int k; do { k = (int)(ctl() % (uint32_t)cnt); } while (k == curStyle); st = k; }
      }
    }
    startSong(st, curSeed);
    fade = 0; fadeDir = 1;
  }

  void applyEvents() {
    while (evi < ev.size() && ev[evi].t <= pos) {
      const Ev &e = ev[evi++];
      if (e.role == R_MEL) { if (e.vel) { melOn = e.t; melHeld++; } else if (melHeld > 0) melHeld--; }
      if (retroOn) { if (e.vel) rs[e.role].noteOn(e.key, e.vel); else rs[e.role].noteOff(e.key); continue; }
      if (!t[e.role]) continue;
      if (e.vel) tsf_channel_note_on(t[e.role], 0, e.key, e.vel / 127.0f);
      else tsf_channel_note_off(t[e.role], 0, e.key);
    }
  }

  void segment(int16_t *out, int n, float fstep) {
    const StyleDef &sd = *song.sdp;
    if (!retroOn && sd.vib > 0 && melHeld > 0) {      // lead guitar: a slight scoop up into each note, then vibrato that grows as the note is held
      float tt = pos > melOn ? (float)(pos - melOn) / SR : 0.0f;
      float ramp = tt < 0.30f ? 0.0f : (tt > 0.80f ? 1.0f : (tt - 0.30f) / 0.50f);
      float cents = sd.vib * ramp * sinf(6.2831853f * 5.3f * tt);
      if (tt < 0.08f) cents -= 38.0f * (1.0f - tt / 0.08f);
      int w = 8192 + (int)(cents / 200.0f * 8191.0f);
      if (t[R_MEL]) tsf_channel_set_pitchwheel(t[R_MEL], 0, w);
      if (t[R_X]) tsf_channel_set_pitchwheel(t[R_X], 0, w);
    }
    for (int r = 0; r < NR; r++) {
      if (retroOn) rs[r].render(bus[r], n);
      else if (t[r]) tsf_render_float(t[r], bus[r], n, 0); else memset(bus[r], 0, sizeof(float) * 2 * n);
    }
    if (panW != stW && !retroOn) {   // width changed: re-spread the instruments across the stereo field
      panW = stW;
      for (int r = 0; r < NR; r++) if (t[r]) {
        float p = 0.5f + (rPan[r] - 0.5f) * stW; p = p < 0 ? 0 : (p > 1 ? 1 : p);
        tsf_channel_set_pan(t[r], 0, p);
      }
    }
    float pl[NR], pr[NR];   // Retro Synth voices are mono: place them with an equal-power pan
    for (int r = 0; r < NR; r++) {
      float p = 0.5f + (rPan[r] - 0.5f) * (stW < 1.0f ? stW : 1.0f); if (p < 0) p = 0; if (p > 1) p = 1;
      pl[r] = cosf(p * 1.5707963f) * 1.4142f; pr[r] = sinf(p * 1.5707963f) * 1.4142f;
    }
    const float sideG = stW <= 1.0f ? stW : 1.0f + (stW - 1.0f) * 0.6f;
    const float revL = revLevel * stSpace, dlyL = dlyLevel * stSpace;
    float volLin = vol / 255.0f; float g = powf(volLin, 1.45f) * 2.4f * masterTrim;
    for (int i = 0; i < n; i++) {
      float L = 0, R = 0, send = 0, dsend = 0;
      for (int r = 0; r < NR; r++) {
        float rg = (gStudioMute >> r & 1) ? 0.0f : roleGain[r];
        float l = bus[r][2 * i] * rg, rr = bus[r][2 * i + 1] * rg;
        if (retroOn) { l *= pl[r]; rr *= pr[r]; }
        if (rWide[r] > 0) {   // pseudo-stereo: delayed mid goes in with opposite signs left and right
          float mid = 0.5f * (l + rr); wbuf[r][wpos] = mid;
          float sd2 = wbuf[r][(wpos - rWdly[r]) & 1023] * rWide[r] * stW;
          l += sd2; rr -= sd2;
        }
        if (rHp[r] > 0) { l = hp[r].run(l, 0); rr = hp[r].run(rr, 1); }
        L += l; R += rr;
        float m = (l + rr) * 0.5f;
        send += m * rSend[r];
        if (r == R_MEL || r == R_X) dsend += m;
      }
      wpos = (wpos + 1) & 1023;
      float wl, wr; rv->process(send, wl, wr);
      float dl, dr; dly.process(dsend, dl, dr);
      L += wl * revL + dl * dlyL; R += wr * revL + dr * dlyL;
      // master tone
      L = tilt.run(pres.run(warm.run(lowcut.run(L, 0), 0), 0), 0); R = tilt.run(pres.run(warm.run(lowcut.run(R, 1), 1), 1), 1);
      if (lofi) {
        noise = noise * 1664525u + 1013904223u;
        float nz = ((noise >> 9) * (1.0f / 8388608.0f) - 1.0f);
        float crack = ((noise & 0x3FFFF) < 14) ? ((noise >> 20) & 1 ? 0.05f : -0.05f) : 0.0f;
        L += nz * 0.0015f + crack; R += nz * 0.0015f - crack * 0.6f;
      }
      { float m = 0.5f * (L + R), sd3 = 0.5f * (L - R) * sideG; L = m + sd3; R = m - sd3; }   // width
      // bus compressor (ratio 2:1 on the louder channel)
      float lvl = fmaxf(fabsf(L), fabsf(R));
      env += (lvl > env ? 0.002f : 0.00012f) * (lvl - env);
      float thr = 0.18f;
      float gr = env > thr ? sqrtf(thr / env) : 1.0f;
      L *= gr * g; R *= gr * g;
      // fades (song switch), per sample so the result does not depend on how the audio is chunked
      fade += fstep; if (fade > 1.0f) fade = 1.0f; if (fade < 0.0f) fade = 0.0f;
      L *= fade; R *= fade;
      // soft clip
      auto sc = [](float x) { if (x > 3) x = 3; if (x < -3) x = -3; return x * (27.0f + x * x) / (27.0f + 9.0f * x * x); };
      L = sc(L); R = sc(R);
      float oL = L * 31000.0f, oR = R * 31000.0f;
      out[2 * i] = (int16_t)(oL > 32767 ? 32767 : (oL < -32768 ? -32768 : oL));
      out[2 * i + 1] = (int16_t)(oR > 32767 ? 32767 : (oR < -32768 ? -32768 : oR));
    }
    (void)sd;
  }

  void render(int16_t *out, int frames) {
    if (!haveSong) nextSong();
    while (frames > 0) {
      // fade handling in blocks of segment: update per segment
      applyEvents();
      uint64_t nextT = evi < ev.size() ? ev[evi].t : endPos;
      if (nextT > endPos) nextT = endPos;
      int n = frames; if (n > 512) n = 512;
      if (nextT > pos && (uint64_t)n > nextT - pos) n = (int)(nextT - pos);
      if (n <= 0) n = 1;
      // fade
      float fstep = 0;
      if (fadeDir > 0 && fade < 1.0f) fstep = 1.0f / (1.2f * SR);
      else if (fadeDir < 0) fstep = -1.0f / (0.9f * SR);
      segment(out, n, fstep);
      out += 2 * n; frames -= n; pos += n;
      if (fadeDir < 0 && fade <= 0.0f) { nextSong(); continue; }
      if (pos >= endPos) {
        nextSong();
      } else if (reqStyle >= 0 && fadeDir > 0) { fadeDir = -1; }
    }
  }
};

static Studio *gSt[2] = {nullptr, nullptr};
static Studio *S_(int i) { i &= 1; if (!gSt[i]) { gSt[i] = new Studio(); } return gSt[i]; }

// Envelope floors per General MIDI family, so notes close with a fade that suits the instrument instead of a cut.
static void tuneBank(tsf *f) {
  if (!f) return;
  for (int i = 0; i < f->presetNum; i++) {
    struct tsf_preset &p = f->presets[i];
    if (p.bank != 0 || p.preset > 127) continue;       // drum kits keep their own envelopes
    int n = p.preset; float rel, att = 0.003f;
    if (n <= 7) rel = 0.45f;                           // pianos
    else if (n <= 15) rel = 0.6f;                      // bells and mallets
    else if (n <= 23) rel = 0.12f;                     // organs
    else if (n <= 31) rel = 0.25f;                     // guitars
    else if (n <= 39) rel = 0.18f;                     // basses
    else if (n <= 44) { rel = 0.45f; att = 0.035f; }   // bowed strings
    else if (n == 45) rel = 0.12f;
    else if (n == 46) rel = 0.7f;                      // harp
    else if (n <= 51) { rel = 0.5f; att = 0.04f; }     // string ensembles
    else if (n <= 54) { rel = 0.55f; att = 0.06f; }    // choirs
    else if (n <= 63) { rel = 0.25f; att = 0.02f; }    // brass
    else if (n <= 79) { rel = 0.25f; att = 0.015f; }   // reeds and pipes
    else if (n <= 87) rel = 0.22f;                     // synth leads
    else if (n <= 95) { rel = 0.9f; att = 0.14f; }     // pads
    else rel = 0.5f;
    for (int j = 0; j < p.regionNum; j++) {
      struct tsf_envelope &e = p.regions[j].ampenv;
      if (e.release < rel) e.release = rel;
      if (e.attack < att) e.attack = att;
    }
  }
}

bool st_load_font(const char *path) {
  std::lock_guard<std::mutex> g(gFontLock);
  if (gBase) return true;
  gBase = tsf_load_filename(path);
  tuneBank(gBase);
  return gBase != nullptr;
}
bool st_font_loaded() { return gBase != nullptr; }
bool st_load_premium(const char *path) {
  std::lock_guard<std::mutex> g(gFontLock);
  if (gPrem) return true;
  gPrem = tsf_load_filename(path);
  return gPrem != nullptr;
}
bool st_premium_loaded() { return gPrem != nullptr; }

void st_init(int inst) { Studio *s = S_(inst); s->ctlState = 2463534242u ^ (uint32_t)(uintptr_t)s ^ (uint32_t)inst * 7919u; if (!s->ctlState) s->ctlState = 1; s->alloc(); }

void st_start(int inst, int style, uint32_t seed, bool autoOn) {
  Studio *s = S_(inst); s->alloc(); s->autoOn = autoOn; s->reqStyle = -1;
  s->startSong(style, seed ? seed : 1);
  s->fade = 0; s->fadeDir = 1;
}
void st_request(int inst, int style, uint32_t seed) {
  Studio *s = S_(inst);
  if (!s->haveSong) { s->startSong(style, seed ? seed : 1); s->fade = 0; s->fadeDir = 1; return; }
  s->reqStyle = style; s->reqSeed = seed ? seed : (s->ctl() | 1u);
  s->fadeDir = -1;
}
void st_set_auto(int inst, bool on) { S_(inst)->autoOn = on; }
void st_set_pool(int inst, const int *styles, int n, bool random) {
  Studio *s = S_(inst); s->poolN = 0;
  if (n > 6) n = 6;
  for (int i = 0; i < n; i++) s->pool[i] = styles[i] & 63;
  s->poolRand = random; s->poolN = n < 0 ? 0 : n;
}
void st_set_stage(int inst, int width, int space, int tone) {
  Studio *s = S_(inst);
  s->stW = (width < 0 ? 0 : (width > 200 ? 200 : width)) / 100.0f;
  s->stSpace = (space < 0 ? 0 : (space > 200 ? 200 : space)) / 100.0f;
  float t = (float)(tone < -6 ? -6 : (tone > 6 ? 6 : tone));
  if (t != s->stTone) {
    s->stTone = t;
    const StyleDef &sd = *(s->song.sdp ? s->song.sdp : studio_styles(nullptr));
    s->tilt.hshelf(9000.0f, 2.0f + (float)sd.tilt - (sd.lofi ? 5.0f : 0.0f) + t);
  }
}
void st_set_volume(int inst, int v) { S_(inst)->vol = v < 0 ? 0 : (v > 255 ? 255 : v); }
void st_render(int inst, int16_t *out, int frames) { S_(inst)->render(out, frames); }
void st_info(int inst, int32_t *o) {
  Studio *s = S_(inst);
  o[0] = s->curStyle | (s->curRetro << 5); o[1] = (int32_t)s->curSeed; o[2] = s->song.tonic; o[3] = s->song.bpm; o[4] = s->autoOn ? 1 : 0;
  int layers = 0;
  if (s->haveSong && !s->song.barT.empty()) {
    float tt = (float)s->pos / SR; int bar = 0;
    while (bar + 1 < s->song.nBars && s->song.barT[bar + 1] <= tt) bar++;
    int si = s->song.secOf.empty() ? 0 : s->song.secOf[bar];
    int mask = s->song.sdp->act[s->song.secs[si].energy];
    for (int k = 0; k < 6; k++) if (mask & (1 << k)) layers++;
  }
  o[5] = layers; o[6] = s->haveSong ? (int32_t)(s->pos / SR) : 0; o[7] = (s->fadeDir < 0 || s->reqStyle >= 0) ? 1 : 0;
  o[8] = s->haveSong ? (int32_t)(s->endPos / SR) : 0; o[9] = s->song.minor;
}
const char *st_style_name(int i) { i &= 31; int c; const StyleDef *d = studio_styles(&c); return (i >= 0 && i < c) ? d[i].name : "?"; }
int st_style_count() { int c; studio_styles(&c); return c; }

int st_song_seconds(int style, uint32_t seed) {
  int c; const StyleDef *d = studio_styles(&c); if ((style & 31) >= c) return 0;
  Composer comp; Song song; comp.compose(song, style, seed ? seed : 1, d);
  return (int)ceilf(song.endSec);
}

static void vlq(std::vector<uint8_t> &v, uint32_t x) { uint8_t b[5]; int n = 0; b[n++] = x & 0x7F; while (x >>= 7) b[n++] = (uint8_t)((x & 0x7F) | 0x80); while (n--) v.push_back(b[n]); }
static void be32(std::vector<uint8_t> &v, uint32_t x) { for (int i = 3; i >= 0; i--) v.push_back((x >> (8 * i)) & 255); }

int st_midi(int style, uint32_t seed, uint8_t *out, int cap) {
  int c; const StyleDef *d = studio_styles(&c); if ((style & 31) >= c) return -1;
  Composer comp; Song song; comp.compose(song, style, seed ? seed : 1, d);
  std::vector<uint8_t> file;
  const char *hdr = "MThd"; file.insert(file.end(), hdr, hdr + 4); be32(file, 6); file.push_back(0); file.push_back(1); file.push_back(0); file.push_back(NR + 1); file.push_back(0x01); file.push_back(0xE0);
  float tickPerSec = song.bpm / 60.0f * 480.0f;
  {   // tempo track
    std::vector<uint8_t> tr; uint32_t us = (uint32_t)(60000000.0 / song.bpm);
    vlq(tr, 0); tr.push_back(0xFF); tr.push_back(0x51); tr.push_back(3); tr.push_back((us >> 16) & 255); tr.push_back((us >> 8) & 255); tr.push_back(us & 255);
    const char *nm = song.sdp->name; vlq(tr, 0); tr.push_back(0xFF); tr.push_back(0x03); tr.push_back((uint8_t)strlen(nm)); tr.insert(tr.end(), nm, nm + strlen(nm));
    vlq(tr, 0); tr.push_back(0xFF); tr.push_back(0x2F); tr.push_back(0);
    file.insert(file.end(), "MTrk", "MTrk" + 4); be32(file, (uint32_t)tr.size()); file.insert(file.end(), tr.begin(), tr.end());
  }
  static const int CH[NR] = {9, 1, 2, 3, 4, 5, 6, 7, 8};
  for (int r = 0; r < NR; r++) {
    struct E { uint32_t tk; uint8_t on, key, vel; };
    std::vector<E> es;
    for (const Nt &n : song.notes) if (n.role == r) { es.push_back({(uint32_t)(n.t0 * tickPerSec), 1, n.key, n.vel}); es.push_back({(uint32_t)(n.t1 * tickPerSec), 0, n.key, 0}); }
    std::stable_sort(es.begin(), es.end(), [](const E &a, const E &b) { return a.tk != b.tk ? a.tk < b.tk : a.on < b.on; });
    std::vector<uint8_t> tr;
    if (r != R_DRUM) { vlq(tr, 0); tr.push_back(0xC0 | CH[r]); tr.push_back((uint8_t)(song.prog[r] < 0 ? 0 : gmFallback(song.prog[r]))); }
    uint32_t last = 0;
    for (const E &e : es) { vlq(tr, e.tk - last); last = e.tk; tr.push_back((e.on ? 0x90 : 0x80) | CH[r]); tr.push_back(e.key); tr.push_back(e.vel); }
    vlq(tr, 0); tr.push_back(0xFF); tr.push_back(0x2F); tr.push_back(0);
    file.insert(file.end(), "MTrk", "MTrk" + 4); be32(file, (uint32_t)tr.size()); file.insert(file.end(), tr.begin(), tr.end());
  }
  if ((int)file.size() > cap) return -1;
  memcpy(out, file.data(), file.size());
  return (int)file.size();
}

// ---- debugging aid used by the host test tools
void st_debug_dump(int style, uint32_t seed) {
  int c; const StyleDef *d = studio_styles(&c); Composer comp; Song song; comp.compose(song, style, seed ? seed : 1, d);
  printf("style %s tonic %d minor %d bpm %d bars %d prog mel %d ch %d bass %d pad %d x %d kit %d\n", song.sdp->name, song.tonic, song.minor, song.bpm, song.nBars, song.prog[R_MEL], song.prog[R_CHORD], song.prog[R_BASS], song.prog[R_PAD], song.prog[R_X], song.kit);
  for (size_t i = 0; i < song.secs.size(); i++) printf("[%c%d@%d e%d]", song.secs[i].type, song.secs[i].bars, song.secs[i].bar0, song.secs[i].energy);
  printf("\nintro %d form %d swap %d y %d\n", song.introMode, song.formMode, song.ySwap, song.prog[R_Y]);
  for (int b = 0; b < song.nBars && b < 40; b++) {
    printf("bar %d (t%d):", b, song.tonicOf[b]);
    for (int h = 0; h < 2; h++) { const Chord &k = song.ch[h][b]; printf("  root %d {", k.root); for (int j = 0; j < k.n; j++) printf("%d ", k.iv[j]); printf("}"); }
    printf("\n");
  }
}
