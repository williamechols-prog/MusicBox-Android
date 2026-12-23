// Per-instance API, included inside a namespace right after engine_core.inc.
static const char *eStyleName(int i) { return (i >= 0 && i < NUM_STYLES) ? STYLE_NAMES[i] : "?"; }

static void eReset() {
  initTables();
  fxOn = 1; masterVol = MASTER_DEFAULT;
  ctlState = 88172645u ^ (uint32_t)(uintptr_t)&ctlState;
  if (!ctlState) ctlState = 88172645u;
}

// Start a song from its recipe (style + seed). The same recipe always gives the same song.
static void eStart(int style, uint32_t seed, bool autoOn) {
  if (style < 0 || style >= NUM_STYLES) style = 0;
  rngState = seed ? seed : 1;
  reqStyle = -1; pendingSwitch = false; pendingSeed = 0;
  autoMode = autoOn;
  autoCnt = autoOn ? (uint32_t)(150 + crr(271)) * SAMPLE_RATE : 0;
  startSong((uint8_t)style);
  fade = 0; fadeDir = 1; fadeOutRate = 3;
}

// Fade out, then start the next song with this recipe.
static void eRequest(int style, uint32_t seed) {
  if (style < 0 || style >= NUM_STYLES) return;
  pendingSeed = seed ? seed : (ctl() | 1u);
  requestStyle((uint8_t)style);
}

static void eSetAuto(bool on) {
  if (on) setAuto(true);
  else { autoMode = false; autoCnt = 0; }
}

static void eSetVolume(int v) { masterVol = (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

static void eRender(int16_t *out, int frames) {
  for (int i = 0; i < frames; i++) {
    int16_t l, r;
    renderFrame(&l, &r);
    out[2 * i] = l; out[2 * i + 1] = r;
  }
}

// style, seed (as the recipe of the song now playing), key (0..11), bpm, auto (0/1), layers, volume
static void eInfo(int32_t *o) {
  o[0] = styleIdx; o[1] = (int32_t)songSeed; o[2] = song.tonic % 12; o[3] = song.bpm;
  o[4] = autoMode ? 1 : 0; o[5] = song.layers; o[6] = masterVol;
  o[7] = (fadeDir < 0 || pendingSwitch || reqStyle >= 0) ? 1 : 0;      // changing songs right now
}
