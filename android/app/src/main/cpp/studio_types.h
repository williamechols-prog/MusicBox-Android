// Data types shared by the Studio composer and the style table.
#pragma once
#include <stdint.h>

// V is a wordless choir/voice layer some styles add at random (its notes are copied from the melody or the pad). Y and Z are extra voices that only some styles use (Power Ballad: a clean picking guitar, and distorted power chords).
enum { R_DRUM = 0, R_BASS, R_CHORD, R_MEL, R_PAD, R_X, R_Y, R_Z, R_V, NR };
enum { A_D = 1, A_B = 2, A_C = 4, A_M = 8, A_P = 16, A_X = 32, A_Y = 64, A_Z = 128 };
enum { CM_BLOCK = 0, CM_ARP, CM_ARPUD, CM_ALB, CM_STRUM, CM_SUS, CM_STAB, CM_BOOM };
enum { SC_MAJ = 0, SC_MIN, SC_DOR, SC_MIX, SC_LYD, SC_PMAJ, SC_PMIN, SC_BLUES, SC_COUNT };
// Programs 1000 and up address the premium bank (sampled piano and basses); without it they fall back to General MIDI.
enum { P_PIANO = 1000, P_UPRIGHT = 1001, P_JBASS = 1002, P_BRIGHT = 1003, P_FELT = 1004 };   // P_BRIGHT: a bright Steinway grand; P_FELT: a dark, close, felt-damped piano
// xMode: extra layer
enum { X_NONE = 0, X_OCT, X_THIRD, X_ARP, X_PLUCK8, X_STAB, X_ROLL };

struct Lane { int key; const char *pat; int vel; };      // drum lane; key 0 ends a groove
struct Comp { const char *pat; int mode; };               // chord rhythm; pat NULL ends the list

struct StyleDef {
  const char *name;
  int bpmLo, bpmHi;
  int S;                       // steps (16ths) per bar: 16 (4/4) or 12 (3/4, 6/8)
  int sw8, sw16;               // swing, hundredths of a step
  int minorPct;
  const char *maj[8];          // progressions, NULL ended
  const char *min[8];
  int scMaj, scMin;            // melody scale for each mode
  int melProg[5], chProg[5], bassProg[5], padProg[5], xProg[5], kit[5];   // -1 ended
  int xMode;
  int walk;                    // walking bass
  const char *bassPat[5];      // NULL ended
  Comp comp[5];
  const Lane *gr[2];           // drum grooves for energy 1 and 2
  int act[3];                  // active roles per energy
  const char *form[4];         // NULL ended
  int melDens, melLo, melHi, gate;
  int chLo, chHi, bassLo, padLo;
  int humMs, lagMs;
  int ext9, drop5;
  int rev, revT, dly, lofi, tilt;
  int vol[NR];
  int fillPct, ritard, modUp;
  const char *endMaj, *endMin;
  int crash;
  int retro;                   // Retro Synth voicing: 0 analog, 1 chip, 2 soft (pads, bells, sine and triangle)
  // v4.2: how the players of rhythm-driven styles shape their notes (0 = the older default for each)
  int bassGate, bassCap;       // bass note length as a percent of the gap to the next hit, and its cap in steps
  int stabLen;                 // length of a CM_STAB chord, in tenths of a step
  int cv;                      // chord voicing: 0 close voicing, 1 guitar (five strings, open position), 2 top three notes (skank)
  const char *xpat;            // X_STAB pattern (16 characters, x = hit)
  int yProg[5], zProg[5];      // programs for the extra voices (-1 ended)
  int vib;                     // lead guitar vibrato depth in cents (0 = none); the lead also scoops up into each note
};

const StyleDef *studio_styles(int *count);
// Resolves a style for one song. For every style except Random this is the table entry itself.
// Random builds a one-off style from the seed by mixing parts of the others. feel is the style whose
// playing habits (timing, fills) the song borrows.
enum { STYLE_RANDOM = 19, STYLE_LAST = 24 };
const StyleDef *studio_resolve(int style, uint32_t seed, StyleDef *scratch, int *feel);
