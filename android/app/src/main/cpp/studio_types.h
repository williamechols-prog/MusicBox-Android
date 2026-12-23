// Data types shared by the Studio composer and the style table.
#pragma once
#include <stdint.h>

enum { R_DRUM = 0, R_BASS, R_CHORD, R_MEL, R_PAD, R_X, NR };
enum { A_D = 1, A_B = 2, A_C = 4, A_M = 8, A_P = 16, A_X = 32 };
enum { CM_BLOCK = 0, CM_ARP, CM_ARPUD, CM_ALB, CM_STRUM, CM_SUS };
enum { SC_MAJ = 0, SC_MIN, SC_DOR, SC_MIX, SC_LYD, SC_PMAJ, SC_PMIN, SC_BLUES, SC_COUNT };
// xMode: extra layer
enum { X_NONE = 0, X_OCT, X_THIRD, X_ARP, X_PLUCK8 };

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
};

const StyleDef *studio_styles(int *count);
