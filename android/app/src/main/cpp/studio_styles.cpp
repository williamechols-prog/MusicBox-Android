// The Studio style table: instruments, progressions, rhythms and arrangement for each style.
// Step patterns are 16 characters for 4/4 styles and 12 for 3/4 and 6/8 styles.
//   drum lanes:  X accent  x normal  g soft  o ghost  . rest
//   bass chars:  r root  R root+octave  5 fifth  3 third  7 seventh  6 sixth  b flat seventh  8 octave
//                a approach from below  A approach from above  . rest
#include <string.h>
#include "studio_types.h"
#include <stddef.h>

#define KICK 36
#define RIMS 37
#define SNAR 38
#define CLAP 39
#define CHH 42
#define PHH 44
#define OHH 46
#define CRSH 49
#define RIDE 51
#define TAMB 54
#define COWB 56
#define SHAK 70
#define TOMH 50
#define TOML 45

// ---- drum grooves ----
static const Lane JZ1[] = {{RIDE, "x...x.x.x...x.x.", 64}, {PHH, "....x.......x...", 56}, {KICK, "g...g...g...g...", 44}, {SNAR, "......o.......o.", 50}, {0, 0, 0}};
static const Lane JZ2[] = {{RIDE, "X...x.x.X...x.x.", 72}, {PHH, "....x.......x...", 58}, {KICK, "x...g...x...g...", 54}, {SNAR, "..o....o..o....o", 58}, {0, 0, 0}};
static const Lane BS1[] = {{RIMS, "x..x..x...x..x..", 58}, {CHH, "x.x.x.x.x.x.x.x.", 44}, {KICK, "x..x....x..x....", 56}, {0, 0, 0}};
static const Lane BS2[] = {{RIMS, "x..x..x...x..x..", 62}, {CHH, "x.x.x.x.x.x.x.x.", 50}, {KICK, "x..x....x..x....", 66}, {PHH, "....x.......x...", 40}, {SHAK, "xoxoxoxoxoxoxoxo", 34}, {0, 0, 0}};
static const Lane BL1[] = {{CHH, "x.x.x.x.x.x.x.x.", 52}, {KICK, "x.......x.......", 78}, {SNAR, "....x.......x...", 82}, {0, 0, 0}};
static const Lane BL2[] = {{RIDE, "x.x.x.x.x.x.x.x.", 56}, {KICK, "x.....x.x.....x.", 80}, {SNAR, "....x.......x...", 92}, {CHH, "....x.......x...", 46}, {0, 0, 0}};
static const Lane LF1[] = {{CHH, "x.g.x.g.x.g.x.g.", 50}, {KICK, "x.....x...x.....", 86}, {SNAR, "....x.......x...", 74}, {0, 0, 0}};
static const Lane LF2[] = {{CHH, "x.g.x.g.x.g.x.gx", 54}, {KICK, "x.....x...x...x.", 90}, {SNAR, "....x.......x...", 80}, {OHH, "..............x.", 36}, {0, 0, 0}};
static const Lane PB1[] = {{KICK, "x.......x.......", 56}, {SHAK, "x.x.x.x.x.x.x.x.", 34}, {0, 0, 0}};
static const Lane PB2[] = {{KICK, "x.......x.......", 66}, {RIMS, "....x.......x...", 52}, {CHH, "x.x.x.x.x.x.x.x.", 44}, {0, 0, 0}};
static const Lane CM1[] = {{KICK, "x...............", 40}, {SHAK, "x.x.x.x.x.x.x.x.", 26}, {0, 0, 0}};
static const Lane CM2[] = {{KICK, "x.......x.......", 54}, {TOML, "............x...", 40}, {SHAK, "x.x.x.x.x.x.x.x.", 30}, {0, 0, 0}};
static const Lane FK1[] = {{KICK, "x.......x.......", 66}, {SHAK, "x.x.x.x.x.x.x.x.", 38}, {RIMS, "....x.......x...", 50}, {0, 0, 0}};
static const Lane FK2[] = {{KICK, "x...x...x...x...", 78}, {SNAR, "....x.......x...", 74}, {SNAR, "..............g.", 34}, {SHAK, "x.x.x.x.x.x.x.x.", 44}, {TAMB, "....x.......x...", 54}, {0, 0, 0}};
static const Lane RG1[] = {{KICK, "........x.......", 84}, {RIMS, "........x.......", 74}, {CHH, "x.x.x.x.x.x.x.x.", 40}, {SHAK, "..x...x...x...x.", 26}, {0, 0, 0}};
static const Lane RG2[] = {{KICK, "x...x...x...x...", 80}, {RIMS, "........x.......", 78}, {CHH, "x.x.x.x.x.x.x.x.", 46}, {OHH, "..............x.", 40}, {SHAK, "..x...x...x...x.", 34}, {0, 0, 0}};
static const Lane SW1[] = {{KICK, "x...x...x...x...", 90}, {CLAP, "....x.......x...", 80}, {CHH, "x.x.x.x.x.x.x.x.", 52}, {0, 0, 0}};
static const Lane SW2[] = {{KICK, "x...x...x...x...", 96}, {SNAR, "....x.......x...", 84}, {CLAP, "....x.......x...", 70}, {CHH, "XgxgXgxgXgxgXgxg", 56}, {OHH, "..x...x...x...x.", 44}, {0, 0, 0}};
static const Lane CL1[] = {{36, "x.....x.....", 60}, {TOML, "..x...x.x.x.", 40}, {0, 0, 0}};
static const Lane CL2[] = {{36, "x.....x.....", 70}, {TOML, "..x...x.x.x.", 50}, {RIMS, "x.x.x.x.x.x.", 30}, {0, 0, 0}};
static const Lane FN1[] = {{KICK, "x..x..x...x..x..", 86}, {SNAR, "....x..o.o.ox..o", 80}, {CHH, "xoxoxoxoxoxoxoxo", 44}, {0, 0, 0}};
static const Lane FN2[] = {{KICK, "x..x..x..xx..x..", 92}, {SNAR, "....X..o.o.oX..o", 88}, {CHH, "xoxoxoxoxoxoxoxo", 48}, {OHH, "......x.......x.", 56}, {0, 0, 0}};
static const Lane PP1[] = {{KICK, "x.......x.......", 88}, {SNAR, "....x.......x...", 84}, {CHH, "x.x.x.x.x.x.x.x.", 56}, {0, 0, 0}};
static const Lane PP2[] = {{KICK, "x..x....x.x.....", 94}, {SNAR, "....X.......X...", 92}, {CHH, "XoxoXoxoXoxoXoxo", 60}, {0, 0, 0}};

static const Lane PW1[] = {{KICK, "x.......x.......", 72}, {SNAR, "....x.......x...", 80}, {CHH, "x.x.x.x.x.x.x.x.", 38}, {0, 0, 0}};
static const Lane PW2[] = {{KICK, "x.....x.x.......", 90}, {SNAR, "....X.......X...", 96}, {CHH, "x.x.x.x.x.x.x.x.", 50}, {OHH, "..............x.", 44}, {0, 0, 0}};

static const Lane AR1[] = {{KICK, "x...x...x...x...", 84}, {SNAR, "....x.......x...", 76}, {CHH, "x.x.x.x.x.x.x.x.", 46}, {0, 0, 0}};
static const Lane AR2[] = {{KICK, "x..xx...x..xx...", 90}, {SNAR, "....x.......x..x", 82}, {CHH, "xxxxxxxxxxxxxxxx", 44}, {OHH, "..x...x...x...x.", 40}, {0, 0, 0}};
static const Lane ND1[] = {{KICK, "x...x...x...x...", 86}, {SNAR, "....x.......x...", 78}, {CHH, "x.x.x.x.x.x.x.x.", 50}, {0, 0, 0}};
static const Lane ND2[] = {{KICK, "x...x...x...x...", 92}, {SNAR, "....x.......x...", 82}, {CLAP, "....x.......x...", 66}, {CHH, "XgxgXgxgXgxgXgxg", 52}, {OHH, "..x...x...x...x.", 40}, {0, 0, 0}};
static const Lane BP1[] = {{KICK, "x...x...x...x...", 96}, {OHH, "..x...x...x...x.", 58}, {CHH, "x.x.x.x.x.x.x.x.", 36}, {0, 0, 0}};
static const Lane BP2[] = {{KICK, "x...x...x...x...", 100}, {CLAP, "....x.......x...", 82}, {OHH, "..x...x...x...x.", 62}, {CHH, "xgxgxgxgxgxgxgxg", 42}, {SHAK, "..x...x.x...x...", 34}, {0, 0, 0}};

// ---- 4.6 lanes: jazz quartet, gospel
static const Lane JQ1[] = {{RIDE, "x..xx..xx..xx..x", 62}, {PHH, "....x.......x...", 54}, {KICK, "g.......g.......", 40}, {SNAR, "......o.......o.", 48}, {0, 0, 0}};
static const Lane JQ2[] = {{RIDE, "X..xx..xX..xx..x", 70}, {PHH, "....x.......x...", 58}, {KICK, "x...g...x..og...", 52}, {SNAR, "..o..o.o..o....o", 58}, {CRSH, "x...............", 40}, {0, 0, 0}};
static const Lane GS1[] = {{KICK, "x.......x.......", 76}, {SNAR, "....x.......x...", 70}, {TAMB, "x.x.x.x.x.x.x.x.", 44}, {CHH, "x.x.x.x.x.x.x.x.", 36}, {0, 0, 0}};
static const Lane GS2[] = {{KICK, "x...x...x...x...", 84}, {SNAR, "....X.......X...", 86}, {CLAP, "....x.......x...", 60}, {TAMB, "xxxxxxxxxxxxxxxx", 46}, {CHH, "x.x.x.x.x.x.x.x.", 42}, {OHH, "..............x.", 40}, {0, 0, 0}};

static const StyleDef STYLES[] = {
  // 0 JAZZ TRIO
  {"Jazz", 100, 150, 16, 45, 0, 25,
   {"ii7 V7 Imaj7 vi7", "Imaj7 vi7 ii7 V7", "iii7 VI7 ii7 V7 Imaj7 IVmaj7 ii7 V7", "Imaj7,vi7 ii7,V7 iii7,VI7 ii7,V7", "ii7,V7 Imaj7,IVmaj7 iii7,vi7 ii7,V7", "Imaj7 IVmaj7 iii7 VI7 ii7 V7 Imaj7 Imaj7", "Imaj7,VI7b9 ii7,V13 iii7,VI7b9 ii7,V7", "Imaj7 iii7,VI7b9 ii7 bII7"},
   {"iim7b5 V7b9 i6 i6", "i7 iv7 iim7b5 V7b9", "iim7b5,V7b9 i7 iv7 bVII13", "i7 bVImaj7 iim7b5 V7#9", "imMaj7 iv7 iim7b5 V7b9", 0, 0, 0},
   SC_MAJ, SC_DOR,
   {P_PIANO, P_PIANO, P_PIANO, 11, 26}, {P_PIANO, P_PIANO, 26, 4, -1}, {P_UPRIGHT, P_UPRIGHT, P_JBASS, -1, -1}, {49, -1, -1, -1, -1}, {11, -1, -1, -1, -1}, {32, 40, -1, -1, -1},
   X_NONE, 1, {0, 0, 0, 0, 0},
   {{"x.....x.........", CM_BLOCK}, {"x..x......x.....", CM_BLOCK}, {"..x...x.....x...", CM_BLOCK}, {"x.....x...x....x", CM_BLOCK}, {0, 0}},
   {JZ1, JZ2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M},
   {"I4 A8 B8 A8 C8 A8 B8 A8 O4", "I4 A8 A8 B8 C8 C8 A8 B8 O4", "I2 A8 B8 C8 A8 B8 C8 A8 O4", 0},
   58, 64, 88, 78, 50, 72, 28, 55, 14, 0, 55, 1, 22, 20, 0, 0, -1,
   {116, 33, 50, 232, 40, 50}, 10, 1, 0, "Imaj7", "i7", 0},
  // 2 BLUES SHUFFLE
  {"Blues", 84, 112, 16, 67, 0, 30,
   {"I7 I7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", "I7 IV7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", 0, 0, 0, 0, 0, 0},
   {"i7 i7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7 V7", "i7 iv7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7 V7", 0, 0, 0, 0, 0, 0},
   SC_BLUES, SC_BLUES,
   {26, 66, 22, -1, -1}, {P_PIANO, P_PIANO, 4, 16, -1}, {P_UPRIGHT, P_JBASS, -1, -1, -1}, {16, -1, -1, -1, -1}, {26, -1, -1, -1, -1}, {0, 8, -1, -1, -1},
   X_NONE, 2, {"r.5.6.b.6.5.r.5.", "r.r.5.5.6.6.5.5.", 0, 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_BLOCK}, {"x.....x.x.....x.", CM_BLOCK}, {"x...x...x...x...", CM_BLOCK}, {0, 0}, {0, 0}},
   {BL1, BL2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M},
   {"I4 A12 A12 B12 A12 O4", "I4 A12 B12 A12 B12 O4", 0, 0},
   52, 60, 82, 82, 48, 68, 28, 55, 16, 0, 55, 1, 24, 20, 2, 0, -1,
   {62, 33, 37, 124, 40, 50}, 8, 1, 0, "I7", "i7", 0},
  // 3 LO-FI BEATS
  {"Lo-Fi Beats", 70, 86, 16, 12, 28, 40,
   {"ii7 V7 Imaj7 vi7", "Imaj7 iii7 vi7 IVmaj7", "IVmaj7 V7 iii7 vi7", "Imaj9 vi9 ii9 V9", "IVmaj7 iii7 vi9 ii9", "Imaj7 vi9 IVmaj9 V13", "ii9 V13 Imaj9 Imaj9", 0},
   {"i7 iv7 bVII7 bIIImaj7", "iim7b5 V7 i7 iv7", "i9 iv9 bVIImaj7 bIIImaj7", "i7 bVImaj7 bIIImaj7 bVII7", "im9 iv9 bVIImaj7 bIIImaj7", "i9 bVImaj7 iv9 V7b9", "im11 bVImaj9 bIIImaj7 bVII13", 0},
   SC_PMAJ, SC_PMIN,
   {4, P_PIANO, 11, -1, -1}, {4, P_PIANO, -1, -1, -1}, {P_JBASS, 35, 33, -1, -1}, {89, -1, -1, -1, -1}, {108, -1, -1, -1, -1}, {8, 0, -1, -1, -1},
   X_NONE, 0, {"r.....r...r.....", "r..r....5.....r.", 0, 0, 0},
   {{"x.....x...x.....", CM_BLOCK}, {"x..x.....x.x....", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {0, 0}, {0, 0}},
   {LF1, LF2}, {A_C | A_P, A_D | A_B | A_C | A_M | A_P, A_D | A_B | A_C | A_M | A_P},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 C8 B8 O4", 0, 0},
   34, 62, 84, 88, 50, 70, 30, 55, 18, 12, 55, 1, 35, 22, 20, 1, -3,
   {77, 34, 40, 158, 34, 50}, 8, 1, 0, "Imaj7", "i7", 0, 2},
  // 4 PIANO BALLAD
  {"Piano Ballad", 66, 84, 16, 0, 0, 35,
   {"I V vi IV", "vi IV I V", "I iii IV V", "IV V iii vi", "Iadd9 V vi IVadd9", "I vi IV V", "I Isus4 vi IVadd9", "I iii vi IV"},
   {"i bVI bIII bVII", "i iv bVI V", "i bIII bVII iv", "iv i bVI bIII", 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {P_PIANO, P_PIANO, 40, 73, -1}, {P_PIANO, -1, -1, -1, -1}, {P_UPRIGHT, P_JBASS, -1, -1, -1}, {49, 52, -1, -1, -1}, {73, 40, -1, -1, -1}, {8, 0, -1, -1, -1},
   X_OCT, 0, {"r.......r.......", "r.......5.......", 0, 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_ARP}, {"x.x.x.x.x.x.x.x.", CM_ALB}, {"x...............", CM_BLOCK}, {0, 0}, {0, 0}},
   {PB1, PB2}, {A_C | A_P, A_B | A_C | A_M | A_P, A_D | A_B | A_C | A_M | A_P | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 O4", 0, 0},
   42, 64, 88, 92, 48, 70, 30, 55, 12, 0, 30, 0, 40, 28, 12, 0, 0,
   {120, 48, 48, 125, 29, 40}, 5, 1, 1, "I", "i", 0, 2},
  // 5 CHAMBER STRINGS
  {"Chamber Strings", 80, 112, 16, 0, 0, 35,
   {"I V vi iii IV I IV V", "I vi IV V", "I IV V I", "I V vi IV", 0, 0, 0, 0},
   {"i iv V i", "i bVII bVI V", "i iv bVII bIII bVI iim7b5 V i", "i bVI iv V", 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {40, 73, 68, -1, -1}, {P_PIANO, 46, 6, -1, -1}, {42, 43, -1, -1, -1}, {48, 49, -1, -1, -1}, {41, -1, -1, -1, -1}, {-1, -1, -1, -1, -1},
   X_THIRD, 0, {"r.......r.......", "r...r...r...r...", 0, 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_ALB}, {"x.x.x.x.x.x.x.x.", CM_ARPUD}, {"x.......x.......", CM_BLOCK}, {0, 0}, {0, 0}},
   {0, 0}, {A_C | A_P, A_B | A_C | A_M | A_P, A_B | A_C | A_M | A_P | A_X},
   {"I4 A8 B8 A8 B8 C8 A8 O4", "I4 A8 A8 B8 C8 B8 A8 O4", 0, 0},
   46, 62, 90, 92, 50, 72, 30, 55, 12, 0, 30, 0, 38, 30, 6, 0, 0,
   {60, 32, 50, 69, 29, 79}, 0, 1, 0, "I", "i", 0, 2},
  // 6 CINEMATIC
  {"Cinematic", 58, 72, 16, 0, 0, 55,
   {"Iadd9 V vi7 IVmaj7", "Imaj7 iii7 IVmaj7 V", "I IVadd9 vi7 V", "vi7 IVmaj7 Iadd9 V", 0, 0, 0, 0},
   {"i bVI bIII bVII", "i iv bVI bVII", "i7 bVImaj7 bIIImaj7 bVII", "i bVII bVI bVII", 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {P_PIANO, 8, 46, -1, -1}, {46, P_PIANO, -1, -1, -1}, {42, 43, -1, -1, -1}, {89, 94, 49, -1, -1}, {49, 52, -1, -1, -1}, {16, -1, -1, -1, -1},
   X_OCT, 0, {"r...............", "r.......5.......", 0, 0, 0},
   {{"x...x...x...x...", CM_ARPUD}, {"x...............", CM_SUS}, {"x.......x.......", CM_ARP}, {0, 0}, {0, 0}},
   {CM1, CM2}, {A_P | A_C, A_P | A_C | A_B | A_M, A_P | A_C | A_B | A_M | A_X | A_D},
   {"I4 A8 B8 C8 B8 A8 O4", "I4 A8 A8 B8 C8 B8 O4", 0, 0},
   26, 64, 90, 96, 48, 70, 28, 55, 8, 0, 60, 0, 60, 50, 0, 0, -1,
   {117, 35, 86, 167, 32, 66}, 3, 1, 1, "Iadd9", "i", 0, 2},
  // 7 FOLK: fiddle and harmonica over a strummed and picked steel guitar, upright bass on one and three, banjo rolls in the choruses
  {"Country", 100, 128, 16, 6, 0, 22,
   {"I IV V I", "I V vi IV", "I IV I V", "I vi IV V", "I IV V IV", "I V IV I", "I IV vi V", 0},
   {"i bVII bVI bVII", "i iv v i", "i bIII bVII iv", "iv bVII bIII i", 0, 0, 0, 0},
   SC_PMAJ, SC_PMIN,
   {110, 110, 40, 22, 73}, {25, 25, 24, -1, -1}, {P_UPRIGHT, 32, -1, -1, -1}, {21, -1, -1, -1, -1}, {105, -1, -1, -1, -1}, {8, -1, -1, -1, -1},
   X_ROLL, 0, {"r.......5.......", "r...5...r...5...", "r.......5...r.5.", 0, 0},
   {{"B...x.u.B...x.u.", CM_BOOM}, {"x..x.xx.x..x.xx.", CM_STRUM}, {"B.p.p.p.B.p.p.p.", CM_BOOM}, {0, 0}, {0, 0}},
   {FK1, FK2}, {A_C, A_D | A_B | A_C | A_M | A_P, A_D | A_B | A_C | A_M | A_X | A_P},
   {"I4 A8 B8 A8 B8 C8 A8 B8 O4", "I4 A8 A8 B8 A8 C8 B8 O4", 0, 0},
   60, 62, 86, 94, 50, 70, 28, 55, 11, 0, 40, 1, 24, 18, 0, 0, 0,
   {100, 44, 40, 62, 30, 150}, 8, 1, 0, "I", "i", 0, 0,
   88, 8, 0, 1, 0},
  // 8 REGGAE: one drop, a short offbeat skank, an organ bubble, a deep round bass with space around it, melodica-like lead
  {"Reggae", 68, 82, 16, 12, 10, 30,
   {"I IV I V", "I vi IV V", "vi IV I V", "I IV V IV", "I V vi IV", 0, 0, 0},
   {"i bVII bVI bVII", "i iv bVII bVI", "i bIII iv i", "i iv i bVII", 0, 0, 0, 0},
   SC_PMAJ, SC_PMIN,
   {22, 65, 56, -1, -1}, {27, 27, 4, -1, -1}, {P_JBASS, 33, 34, -1, -1}, {16, -1, -1, -1, -1}, {16, -1, -1, -1, -1}, {0, 8, -1, -1, -1},
   X_STAB, 0, {"r.....r.r.....5.", "r..r..5.r.....r.", "r.....5.8...r.5.", "r...r.....5.r.b.", 0},
   {{"..x...x...x...x.", CM_STAB}, {"..x...x...x...x.", CM_STAB}, {0, 0}, {0, 0}, {0, 0}},
   {RG1, RG2}, {A_C | A_D, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 O4", 0, 0},
   36, 62, 84, 74, 57, 74, 28, 55, 9, 0, 25, 0, 30, 22, 58, 0, 0,
   {140, 58, 44, 114, 23, 36}, 0, 1, 0, "I", "i", 0, 0,
   98, 7, 9, 2, "..x...xx..x...xx"},
  // 9 SYNTHWAVE
  {"Synthwave", 96, 118, 16, 0, 0, 65,
   {"vi IV I V", "I iii IV V", "I V vi IV", 0, 0, 0, 0, 0},
   {"i bVI bIII bVII", "i bVII bVI bVII", "i iv bVI V", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {81, 80, -1, -1, -1}, {90, 50, -1, -1, -1}, {38, 39, -1, -1, -1}, {89, 94, -1, -1, -1}, {98, 80, -1, -1, -1}, {24, 25, -1, -1, -1},
   X_ARP, 0, {"r.r.r.r.r.r.r.r.", "r.R.r.R.r.R.r.R.", "r..r..r.r..r..r.", 0, 0},
   {{"x...............", CM_SUS}, {"x.....x...x.....", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {0, 0}, {0, 0}},
   {SW1, SW2}, {A_C | A_P, A_D | A_B | A_C | A_P | A_M, A_D | A_B | A_C | A_P | A_M | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 C8 B8 O4", 0, 0},
   45, 64, 88, 90, 52, 74, 36, 58, 8, 0, 45, 0, 40, 25, 35, 0, 2,
   {57, 43, 44, 67, 31, 43}, 10, 1, 1, "I", "i", 1},
  // 10 CELTIC JIG (6/8)
  {"Celtic", 140, 172, 12, 0, 0, 35,
   {"I IV V I", "I V IV I", "I bVII IV I", "I V vi IV", 0, 0, 0, 0},
   {"i bVII bVI bVII", "i bIII bVII i", "i iv bVII i", 0, 0, 0, 0, 0},
   SC_MIX, SC_DOR,
   {110, 73, 74, -1, -1}, {25, 24, 46, -1, -1}, {P_UPRIGHT, 32, -1, -1, -1}, {49, -1, -1, -1, -1}, {46, -1, -1, -1, -1}, {8, -1, -1, -1, -1},
   X_THIRD, 0, {"r.....5.....", "r.....r.....", 0, 0, 0},
   {{"x.x.x.x.x.x.", CM_ARP}, {"x.....x.....", CM_BLOCK}, {"x.....x.x.x.", CM_STRUM}, {0, 0}, {0, 0}},
   {CL1, CL2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M | A_X},
   {"I4 A16 B16 A16 B16 C16 A16 O4", "I4 A16 A16 B16 A16 B16 C16 B16 O4", 0, 0},
   60, 64, 88, 84, 50, 70, 28, 55, 12, 0, 30, 0, 22, 18, 0, 0, 0,
   {48, 33, 33, 81, 45, 68}, 6, 1, 0, "I", "i", 0},
  // 11 MUSIC BOX WALTZ (3/4)
  {"Waltz", 96, 126, 12, 0, 0, 35,
   {"I V I V", "I vi IV V", "I IV V I", "I iii vi IV", 0, 0, 0, 0},
   {"i iv V i", "i bVI iv V", "i bVII bVI V", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {10, 8, P_PIANO, -1, -1}, {46, P_PIANO, 24, -1, -1}, {42, P_UPRIGHT, -1, -1, -1}, {49, 89, -1, -1, -1}, {8, -1, -1, -1, -1}, {-1, -1, -1, -1, -1},
   X_OCT, 0, {"r...........", 0, 0, 0, 0},
   {{"x.x.x.x.x.x.", CM_ARP}, {"....x...x...", CM_BLOCK}, {0, 0}, {0, 0}, {0, 0}},
   {0, 0}, {A_C | A_P, A_B | A_C | A_M | A_P, A_B | A_C | A_M | A_P | A_X},
   {"I4 A16 B16 A16 B16 C16 B16 O4", "I4 A16 A16 B16 C16 B16 O4", 0, 0},
   45, 66, 94, 92, 50, 70, 30, 55, 8, 0, 40, 0, 45, 35, 0, 0, 0,
   {60, 31, 45, 106, 34, 100}, 0, 1, 0, "I", "i", 0, 2},
  // 12 FUNK: muted-guitar chops with scratches between, a choppy slap bass with ghost notes, horn stabs, staccato riffs
  {"Funk", 96, 112, 16, 0, 20, 70,
   {"I9 I9 IV9 IV9", "I7 I7 IV7 IV7 I7 I7 V7 IV7", "I9 IV9 I9 V7", "I9 I9 I9 IV9", 0, 0, 0, 0},
   {"i7 i7 iv7 iv7", "i9 iv9 i9 V7", "i7 bVII7 i7 iv7", "i7 iv7 i7 V7", "i7 i7 i7 iv7", 0, 0, 0},
   SC_MIX, SC_DOR,
   {65, 56, 66, -1, -1}, {28, 7, 27, -1, -1}, {P_JBASS, 36, 37, -1, -1}, {16, -1, -1, -1, -1}, {61, -1, -1, -1, -1}, {0, 16, -1, -1, -1},
   X_STAB, 0, {"r..r..r.r..r.5..", "r.gr..8.r.gr..5b", "r..rg.r.r.g.5.r.", "r.r.g.r.r..8..rb", 0},
   {{"x..o.x.ox..o.x.o", CM_STAB}, {"XoxoXo.oXoxo.oXo", CM_STAB}, {"x.ox..oxx.ox..o.", CM_STAB}, {0, 0}, {0, 0}},
   {FN1, FN2}, {A_C | A_B, A_D | A_B | A_C | A_M | A_X, A_D | A_B | A_C | A_M | A_X | A_P},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 O4", 0, 0},
   50, 60, 86, 56, 52, 72, 30, 55, 7, 4, 60, 1, 16, 14, 8, 0, 0,
   {62, 68, 54, 112, 30, 60}, 8, 0, 0, "I9", "i7", 1, 0,
   66, 2, 5, 0, "x......x.x....x."},
  // 13 POP BRIGHT
  {"Vibes", 100, 124, 16, 0, 0, 35,
   {"I V vi IV", "vi IV I V", "I vi IV V", "IV I V vi", 0, 0, 0, 0},
   {"i bVI bIII bVII", "i bVII bVI V", "i iv bVI bVII", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {73, P_PIANO, 27, -1, -1}, {P_PIANO, P_PIANO, 27, 25, -1}, {P_JBASS, 33, 34, -1, -1}, {49, 50, -1, -1, -1}, {50, 40, -1, -1, -1}, {0, 16, -1, -1, -1},
   X_OCT, 0, {"r.r.r.r.r.r.r.r.", "r.....r.r.....r.", "r..r..r.r..r..r.", 0, 0},
   {{"x...x...x...x...", CM_BLOCK}, {"x..x..x...x..x..", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {0, 0}, {0, 0}},
   {PP1, PP2}, {A_C | A_P, A_D | A_B | A_C | A_M | A_P, A_D | A_B | A_C | A_M | A_P | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 B8 O4", 0, 0},
   58, 64, 88, 90, 50, 70, 30, 55, 8, 0, 30, 0, 32, 20, 10, 0, 1,
   {44, 27, 72, 62, 34, 67}, 10, 1, 1, "I", "i", 1},
  // 13 ARCADE
  {"Arcade", 128, 156, 16, 0, 0, 45,
   {"I V vi IV", "I IV V I", "vi IV I V", "I bVII IV I", 0, 0, 0, 0},
   {"i bVI bIII bVII", "i iv V i", "i bVII bVI V", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {80, 81, -1, -1, -1}, {80, 81, -1, -1, -1}, {38, 39, -1, -1, -1}, {-1, -1, -1, -1, -1}, {82, -1, -1, -1, -1}, {25, 24, -1, -1, -1},
   X_OCT, 0, {"r.r.r.r.r.r.r.r.", "r.R.r.R.r.R.r.R.", "r.r.5.r.r.r.5.8.", 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_ARP}, {"x...x...x...x...", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARPUD}, {0, 0}, {0, 0}},
   {AR1, AR2}, {A_C | A_B, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 C8 B8 O4", 0, 0},
   70, 64, 90, 70, 52, 72, 30, 55, 0, 0, 0, 0, 14, 12, 22, 0, 2,
   {60, 45, 50, 62, 30, 40}, 16, 0, 1, "I", "i", 1, 1},
  // 14 AMBIENT
  {"Ambient", 58, 76, 16, 0, 0, 50,
   {"Imaj7 IVmaj7 vi7 IVmaj7", "Imaj9 iii7 IVmaj9 Imaj9", "IVmaj7 Imaj7 IVmaj7 V", "I IVadd9 vi IV", 0, 0, 0, 0},
   {"i7 bVImaj7 bIIImaj7 bVII", "i9 iv7 bVImaj7 bVII", "i7 iv7 bVI bVII", 0, 0, 0, 0, 0},
   SC_PMAJ, SC_PMIN,
   {88, 91, 11, -1, -1}, {89, 92, -1, -1, -1}, {35, 38, -1, -1, -1}, {89, 94, 95, -1, -1}, {98, 99, 96, -1, -1}, {-1, -1, -1, -1, -1},
   X_OCT, 0, {"R...............", "r.......5.......", 0, 0, 0},
   {{"x...............", CM_SUS}, {"x.......x.......", CM_SUS}, {0, 0}, {0, 0}, {0, 0}},
   {0, 0}, {A_P | A_C, A_P | A_C | A_M | A_B, A_P | A_C | A_M | A_B | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 C8 B8 O4", 0, 0},
   22, 66, 90, 100, 48, 70, 28, 50, 12, 0, 60, 0, 60, 38, 40, 0, 0,
   {0, 40, 52, 50, 60, 38}, 0, 1, 0, "I", "i", 0, 2},
  // 15 NIGHT DRIVE
  {"Night Drive", 92, 108, 16, 0, 0, 80,
   {"vi IV I V", "IV V iii vi", "I V vi IV", 0, 0, 0, 0, 0},
   {"i bVI bIII bVII", "i bVII bVI V", "i iv bVII bIII", "i bIII bVII iv", 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {81, 84, 87, -1, -1}, {90, 50, 88, -1, -1}, {38, 39, -1, -1, -1}, {89, 95, -1, -1, -1}, {98, 80, -1, -1, -1}, {25, 24, -1, -1, -1},
   X_OCT, 0, {"r.rr.r.rr.rr.r.r", "r.r.r.r.r.r.r.r.", "r..r..r.r..r..r.", 0, 0},
   {{"x...............", CM_SUS}, {"x.....x...x.....", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {0, 0}, {0, 0}},
   {ND1, ND2}, {A_C | A_P, A_D | A_B | A_C | A_P | A_M, A_D | A_B | A_C | A_P | A_M | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 C8 B8 O4", 0, 0},
   48, 64, 88, 92, 50, 72, 32, 56, 6, 0, 30, 0, 42, 28, 36, 0, 1,
   {52, 42, 46, 64, 32, 40}, 10, 1, 1, "I", "i", 1, 0},
  // 16 CLASSICAL
  {"Classical", 84, 112, 16, 0, 0, 40,
   {"I IV V I", "I vi ii V", "I V vi iii IV I IV V", "I IV I V", 0, 0, 0, 0},
   {"i iv V i", "i bVI iv V", "i iv bVII bIII bVI iv V i", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {6, 73, 68, 40, -1}, {6, P_PIANO, 46, -1, -1}, {42, 32, -1, -1, -1}, {48, 49, -1, -1, -1}, {40, -1, -1, -1, -1}, {-1, -1, -1, -1, -1},
   X_THIRD, 0, {"r.......5.......", "r...5...r...5...", "r.5.r.5.r.5.r.5.", 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_ALB}, {"x...x...x...x...", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {0, 0}, {0, 0}},
   {0, 0}, {A_C | A_B, A_B | A_C | A_M | A_P, A_B | A_C | A_M | A_P | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 B8 C8 A8 B8 O4", 0, 0},
   66, 62, 90, 82, 48, 70, 30, 55, 9, 0, 0, 0, 38, 26, 8, 0, 0,
   {0, 44, 58, 64, 32, 40}, 0, 1, 0, "I", "i", 0, 2},
  // 17 DEEP DRONE
  {"Deep Drone", 48, 62, 16, 0, 0, 70,
   {"I I I I", "I I IV I", "I I V I", "I I vi I", 0, 0, 0, 0},
   {"i i i i", "i i bVI i", "i i bVII i", "i i iv i", 0, 0, 0, 0},
   SC_PMAJ, SC_PMIN,
   {91, 92, -1, -1, -1}, {89, 92, -1, -1, -1}, {38, 35, -1, -1, -1}, {89, 94, 95, -1, -1}, {98, 99, -1, -1, -1}, {-1, -1, -1, -1, -1},
   X_OCT, 0, {"R...............", "r.......r.......", 0, 0, 0},
   {{"x...............", CM_SUS}, {0, 0}, {0, 0}, {0, 0}, {0, 0}},
   {0, 0}, {A_P | A_B, A_P | A_B | A_C, A_P | A_B | A_C | A_M | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 O4", 0, 0},
   16, 60, 84, 100, 40, 62, 24, 44, 14, 0, 0, 0, 70, 45, 45, 0, -1,
   {0, 60, 40, 42, 60, 36}, 0, 1, 0, "I", "i", 0, 2},
  // 18 BPM
  {"BPM", 124, 132, 16, 0, 0, 85,
   {"vi IV I V", "I V vi IV", "IV I V vi", 0, 0, 0, 0, 0},
   {"i i bVI bVII", "i bVII bVI bVII", "i i iv bVII", "i bIII bVI bVII", "i bVI bIII bVII", 0, 0, 0},
   SC_MAJ, SC_PMIN,
   {81, 80, 87, -1, -1}, {90, 62, 50, -1, -1}, {38, 39, -1, -1, -1}, {89, -1, -1, -1, -1}, {98, 81, -1, -1, -1}, {25, 24, -1, -1, -1},
   X_ARP, 0, {"..r...r...r...r.", "r.rr.rr.r.rr.rr.", "r..r..r.r..r..r.", 0, 0},
   {{"..x...x...x...x.", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {"x...............", CM_SUS}, {0, 0}, {0, 0}},
   {BP1, BP2}, {A_D | A_B, A_D | A_B | A_C | A_P, A_D | A_B | A_C | A_P | A_M | A_X},
   {"I8 A16 B16 A16 B16 C8 B16 O8", "I8 A8 B16 A8 B16 C16 B16 O8", 0, 0},
   40, 64, 90, 70, 50, 72, 30, 56, 0, 0, 20, 0, 34, 22, 34, 0, 2,
   {64, 48, 40, 50, 34, 38}, 14, 0, 0, "I", "i", 1, 0},
  // 19 RANDOM (placeholder entry; studio_resolve builds the real style for each song)
  {"Random", 100, 124, 16, 0, 0, 35,
   {"I V vi IV", "vi IV I V", 0, 0, 0, 0, 0, 0},
   {"i bVI bIII bVII", "i bVII bVI V", 0, 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {73, P_PIANO, 27, -1, -1}, {P_PIANO, 27, -1, -1, -1}, {P_JBASS, 33, -1, -1, -1}, {49, 50, -1, -1, -1}, {50, 40, -1, -1, -1}, {0, 16, -1, -1, -1},
   X_OCT, 0, {"r.r.r.r.r.r.r.r.", 0, 0, 0, 0},
   {{"x...x...x...x...", CM_BLOCK}, {0, 0}, {0, 0}, {0, 0}, {0, 0}},
   {PP1, PP2}, {A_C | A_P, A_D | A_B | A_C | A_M | A_P, A_D | A_B | A_C | A_M | A_P | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", 0, 0, 0},
   58, 64, 88, 90, 50, 70, 30, 55, 8, 0, 30, 0, 32, 20, 10, 0, 1,
   {44, 27, 72, 62, 34, 67}, 10, 1, 1, "I", "i", 1, 0},
  // 20 POWER BALLAD (Studio only): piano and picked clean guitar, a singing overdriven lead with a harmony, power chords in the choruses, a big kit
  {"Power Ballad", 62, 74, 16, 0, 0, 35,
   {"I V vi IV", "vi IV I V", "I iii IV V", "I bVII IV I", "I V vi iii", 0, 0, 0},
   {"i bVI bIII bVII", "i bVII bVI bVII", "i iv bVI V", "i bIII iv bVI", 0, 0, 0, 0},
   SC_PMAJ, SC_PMIN,
   {40, 40, 40, -1, -1}, {P_PIANO, P_PIANO, 4, -1, -1}, {33, P_JBASS, -1, -1, -1}, {50, 49, 48, -1, -1}, {41, 40, -1, -1, -1}, {16, -1, -1, -1, -1},
   X_THIRD, 0, {"r.......r.......", "r.......r.....5.", 0, 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_ARPUD}, {"x.......x.......", CM_BLOCK}, {0, 0}, {0, 0}, {0, 0}},
   {PW1, PW2}, {A_C | A_P, A_D | A_B | A_Y | A_M | A_P, A_D | A_B | A_C | A_M | A_P | A_X | A_Z},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 B8 A8 B8 C8 B8 B8 O4", 0, 0},
   26, 64, 88, 97, 46, 70, 28, 48, 12, 6, 30, 0, 38, 24, 35, 0, 1,
   {82, 52, 56, 92, 34, 52, 40, 34}, 22, 1, 1, "I", "i", 1, 0,
   95, 14, 0, 0, 0,
   {27, -1, -1, -1, -1}, {29, 27, -1, -1, -1}, 16},
  // 21 JAZZ QUARTET: piano, upright bass and brushed drums with a horn out front (sax, muted trumpet, vibes or guitar)
  {"Jazz Quartet", 104, 168, 16, 52, 0, 30,
   {"ii7 V7 Imaj7 vi7", "Imaj7 IVmaj7 iii7 VI7 ii7 V7 Imaj7 Imaj7", "Imaj7,VI7b9 ii7,V13 iii7,VI7b9 ii7,V7", "iii7 VI7 ii7 V7 Imaj7 IVmaj7 ii7 V7", "Imaj7 iii7,VI7b9 ii7 bII7", "ii7,V7 Imaj7,IVmaj7 iii7,vi7 ii7,V7", 0, 0},
   {"iim7b5 V7b9 i6 i6", "i7 iv7 iim7b5 V7b9", "i7 bVImaj7 iim7b5 V7#9", "imMaj7 iv7 iim7b5 V7b9", 0, 0, 0, 0},
   SC_MAJ, SC_DOR,
   {66, 59, 11, 26, 65}, {P_PIANO, P_PIANO, 26, -1, -1}, {P_UPRIGHT, P_UPRIGHT, P_JBASS, -1, -1}, {49, -1, -1, -1, -1}, {11, -1, -1, -1, -1}, {40, 32, -1, -1, -1},
   X_NONE, 1, {0, 0, 0, 0, 0},
   {{"x.....x.........", CM_BLOCK}, {"x..x......x.....", CM_BLOCK}, {"..x...x.....x...", CM_BLOCK}, {"x.....x...x....x", CM_BLOCK}, {0, 0}},
   {JQ1, JQ2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M},
   {"I4 A8 B8 A8 C8 A8 B8 A8 O4", "I4 A8 A8 B8 C8 C8 A8 B8 O4", "I2 A8 B8 C8 A8 B8 C8 A8 O4", 0},
   62, 62, 86, 80, 50, 72, 28, 55, 13, 0, 55, 1, 24, 20, 0, 0, -1,
   {112, 44, 50, 80, 40, 50}, 10, 1, 0, "Imaj7", "i7", 0},
  // 22 BRASS: a brass quartet: trumpet on top, a second trumpet a third below, horn and trombone chords, tuba
  {"Brass", 80, 104, 16, 0, 0, 20,
   {"I IV V I", "I V vi IV", "I vi IV V", "I IV I V I IV V I", "I iii IV V", 0, 0, 0},
   {"i iv V i", "i bVII bVI V", "i bVI iv V", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {56, 56, 59, -1, -1}, {60, 57, -1, -1, -1}, {58, 58, -1, -1, -1}, {60, 61, -1, -1, -1}, {56, 60, -1, -1, -1}, {-1, -1, -1, -1, -1},
   X_THIRD, 0, {"r.......5.......", "r...r...r...r...", "r.......r...5...", 0, 0},
   {{"x...............", CM_SUS}, {"x.......x.......", CM_BLOCK}, {"x...x...x...x...", CM_BLOCK}, {0, 0}, {0, 0}},
   {0, 0}, {A_C | A_B, A_B | A_C | A_M | A_X | A_P, A_B | A_C | A_M | A_X | A_P},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I2 A8 A8 B8 C8 B8 O4", 0, 0},
   30, 60, 82, 94, 46, 68, 28, 50, 11, 4, 20, 0, 42, 30, 8, 0, 0,
   {0, 72, 46, 100, 38, 70}, 0, 1, 1, "I", "i", 0, 0,
   90, 12, 0, 0, 0,
   {-1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1}, 10},
  // 23 HYMN: one congregational tune sung through in verses, organ and piano under a choir, a lifted last verse and the Amen
  {"Hymn", 72, 92, 16, 0, 0, 12,
   {"I IV I V I IV V I", "I vi IV V I IV V I", "I I IV V I IV V I", "I V vi iii IV I V I", 0, 0, 0, 0},
   {"i iv i V i iv V i", "i bVI iv V i iv V i", 0, 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {19, P_PIANO, 52, -1, -1}, {P_PIANO, 19, -1, -1, -1}, {19, P_UPRIGHT, -1, -1, -1}, {19, 20, -1, -1, -1}, {53, 52, -1, -1, -1}, {-1, -1, -1, -1, -1},
   X_THIRD, 0, {"R.......r.......", "r.......r...5...", 0, 0, 0},
   {{"x...x...x...x...", CM_BLOCK}, {"x.......x.......", CM_BLOCK}, {0, 0}, {0, 0}, {0, 0}},
   {0, 0}, {A_C | A_P | A_B, A_B | A_C | A_M | A_X | A_P, A_B | A_C | A_M | A_X | A_P},
   {"I2 A8 A8 B8 B8 O4", "I4 A8 A8 A8 B8 B8 O4", 0, 0},
   30, 60, 79, 98, 48, 68, 28, 50, 10, 0, 10, 0, 56, 40, 0, 0, 0,
   {0, 46, 52, 80, 50, 56}, 0, 1, 1, "I", "i", 0, 0,
   90, 16, 0, 0, 0,
   {-1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1}, 0},
  // 24 GOSPEL: a southern gospel quartet: a driving, rolling piano, upright bass, organ swell, voices in harmony, handclap backbeat
  {"Gospel", 86, 110, 16, 46, 0, 8,
   {"I IV I V", "I I7 IV IV I V I V", "I vi ii V", "I,I7 IV I,V I", "I IV vi V", "I IV I,V I", 0, 0},
   {"i iv i V", "i bVII bVI V", 0, 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {52, 53, 52, -1, -1}, {P_PIANO, P_PIANO, -1, -1, -1}, {P_UPRIGHT, P_UPRIGHT, -1, -1, -1}, {16, 18, 17, -1, -1}, {53, 52, -1, -1, -1}, {0, 8, -1, -1, -1},
   X_THIRD, 1, {"r.5.r.5.r.5.r.5.", "r..5r..5r..5r..5", "r.r.5.r.r.r.5.r.", 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_BLOCK}, {"x..xx..xx..xx..x", CM_BLOCK}, {"x..xx.x.x..xx.x.", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARPUD}, {"x.x.x.x.x.x.x.x.", CM_ALB}},
   {GS1, GS2}, {A_C | A_P, A_D | A_B | A_C | A_M | A_X | A_P, A_D | A_B | A_C | A_M | A_X | A_P},
   {"I4 A8 B8 A8 B8 C8 B8 B8 O4", "I4 A8 A8 B8 A8 B8 C8 B8 O4", 0, 0},
   44, 60, 82, 90, 50, 74, 28, 52, 12, 0, 40, 0, 34, 24, 10, 0, 0,
   {88, 48, 66, 100, 40, 54}, 12, 1, 1, "I", "i", 1, 0,
   80, 12, 0, 0, 0,
   {-1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1}, 0},
};

const StyleDef *studio_styles(int *count) {
  if (count) *count = (int)(sizeof(STYLES) / sizeof(STYLES[0]));
  return STYLES;
}

// ---- Random: a style assembled from the others, one part at a time, for each seed.
static uint32_t rxs(uint32_t &x) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
const StyleDef *studio_resolve(int style, uint32_t seed, StyleDef *scratch, int *feel) {
  const int nBase = STYLE_RANDOM;
  if (style != STYLE_RANDOM || !scratch) { if (feel) *feel = style; return &STYLES[style < 0 ? 0 : style]; }
  uint32_t x = seed * 2246822519u ^ 0x9E3779B9u; if (!x) x = 1;
  for (int i = 0; i < 6; i++) rxs(x);
  auto pickFrom = [&](const int *ids, int n) { return ids[rxs(x) % (uint32_t)n]; };
  int ids16[24], n16 = 0, ids12[4], n12 = 0;
  for (int i = 0; i < nBase; i++) { if (STYLES[i].S == 16) ids16[n16++] = i; else ids12[n12++] = i; }
  const bool three = (rxs(x) % 100) < 12 && n12 > 0;
  const int *pool = three ? ids12 : ids16; const int nPool = three ? n12 : n16;
  int drumIds[24], nd = 0; for (int k = 0; k < nPool; k++) if (STYLES[pool[k]].gr[0]) drumIds[nd++] = pool[k];
  int R = nd ? pickFrom(drumIds, nd) : pickFrom(pool, nPool);                  // rhythm and arrangement
  int H = pickFrom(ids16, n16);                                                 // harmony
  int roleSrc[NR]; for (int r = 0; r < NR; r++) roleSrc[r] = pickFrom(ids16, n16);
  int kitIds[24], nk = 0; for (int i = 0; i < nBase; i++) if (STYLES[i].kit[0] >= 0 && STYLES[i].gr[0]) kitIds[nk++] = i;
  roleSrc[R_DRUM] = pickFrom(kitIds, nk);
  StyleDef o = STYLES[R];
  o.name = "Random";
  const StyleDef &h = STYLES[H];
  memcpy(o.maj, h.maj, sizeof(o.maj)); memcpy(o.min, h.min, sizeof(o.min));
  o.scMaj = h.scMaj; o.scMin = h.scMin; o.minorPct = h.minorPct; o.endMaj = h.endMaj; o.endMin = h.endMin;
  o.ext9 = h.ext9; o.drop5 = h.drop5;
  memcpy(o.melProg, STYLES[roleSrc[R_MEL]].melProg, sizeof(o.melProg));
  memcpy(o.chProg, STYLES[roleSrc[R_CHORD]].chProg, sizeof(o.chProg));
  memcpy(o.bassProg, STYLES[roleSrc[R_BASS]].bassProg, sizeof(o.bassProg));
  memcpy(o.padProg, STYLES[roleSrc[R_PAD]].padProg, sizeof(o.padProg));
  memcpy(o.xProg, STYLES[roleSrc[R_X]].xProg, sizeof(o.xProg));
  memcpy(o.kit, STYLES[roleSrc[R_DRUM]].kit, sizeof(o.kit));
  o.xMode = STYLES[roleSrc[R_X]].xMode;
  for (int r = 0; r < NR; r++) o.vol[r] = STYLES[roleSrc[r]].vol[r];
  const StyleDef &m = STYLES[roleSrc[R_MEL]];
  o.melDens = m.melDens; o.melLo = m.melLo; o.melHi = m.melHi; o.gate = m.gate;
  o.chLo = STYLES[roleSrc[R_CHORD]].chLo; o.chHi = STYLES[roleSrc[R_CHORD]].chHi;
  o.bassLo = STYLES[roleSrc[R_BASS]].bassLo; o.padLo = STYLES[roleSrc[R_PAD]].padLo;
  o.rev = m.rev; o.revT = m.revT; o.dly = m.dly; o.lofi = m.lofi; o.tilt = m.tilt;
  o.retro = (int)(rxs(x) % 3);
  *scratch = o;
  if (feel) *feel = R;
  return scratch;
}
