// The Studio style table: instruments, progressions, rhythms and arrangement for each style.
// Step patterns are 16 characters for 4/4 styles and 12 for 3/4 and 6/8 styles.
//   drum lanes:  X accent  x normal  g soft  o ghost  . rest
//   bass chars:  r root  R root+octave  5 fifth  3 third  7 seventh  6 sixth  b flat seventh  8 octave
//                a approach from below  A approach from above  . rest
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
static const Lane FK1[] = {{KICK, "x.......x.......", 70}, {SHAK, "x.x.x.x.x.x.x.x.", 40}, {RIMS, "....x.......x...", 54}, {0, 0, 0}};
static const Lane FK2[] = {{KICK, "x.......x.x.....", 76}, {SNAR, "....x.......x...", 80}, {SHAK, "x.x.x.x.x.x.x.x.", 44}, {CHH, "x.x.x.x.x.x.x.x.", 40}, {0, 0, 0}};
static const Lane RG1[] = {{KICK, "........x.......", 82}, {RIMS, "........x.......", 70}, {CHH, "x.x.x.x.x.x.x.x.", 42}, {0, 0, 0}};
static const Lane RG2[] = {{KICK, "........x.......", 88}, {RIMS, "........x.......", 74}, {CHH, "x.x.x.x.x.x.x.x.", 48}, {SHAK, "..x...x...x...x.", 40}, {0, 0, 0}};
static const Lane SW1[] = {{KICK, "x...x...x...x...", 90}, {CLAP, "....x.......x...", 80}, {CHH, "x.x.x.x.x.x.x.x.", 52}, {0, 0, 0}};
static const Lane SW2[] = {{KICK, "x...x...x...x...", 96}, {SNAR, "....x.......x...", 84}, {CLAP, "....x.......x...", 70}, {CHH, "XgxgXgxgXgxgXgxg", 56}, {OHH, "..x...x...x...x.", 44}, {0, 0, 0}};
static const Lane CL1[] = {{36, "x.....x.....", 60}, {TOML, "..x...x.x.x.", 40}, {0, 0, 0}};
static const Lane CL2[] = {{36, "x.....x.....", 70}, {TOML, "..x...x.x.x.", 50}, {RIMS, "x.x.x.x.x.x.", 30}, {0, 0, 0}};
static const Lane FN1[] = {{KICK, "x..x..x...x..x..", 84}, {SNAR, "....x..o.o..x..o", 78}, {CHH, "xoxoxoxoxoxoxoxo", 46}, {0, 0, 0}};
static const Lane FN2[] = {{KICK, "x..x..x...x..x..", 90}, {SNAR, "....X..o.o..X..o", 86}, {CHH, "xoxoxoxoxoxoxoxo", 50}, {OHH, "..............x.", 54}, {0, 0, 0}};
static const Lane PP1[] = {{KICK, "x.......x.......", 88}, {SNAR, "....x.......x...", 84}, {CHH, "x.x.x.x.x.x.x.x.", 56}, {0, 0, 0}};
static const Lane PP2[] = {{KICK, "x..x....x.x.....", 94}, {SNAR, "....X.......X...", 92}, {CHH, "XoxoXoxoXoxoXoxo", 60}, {0, 0, 0}};

static const StyleDef STYLES[] = {
  // 0 JAZZ TRIO
  {"Jazz Trio", 100, 150, 16, 45, 0, 25,
   {"ii7 V7 Imaj7 vi7", "Imaj7 vi7 ii7 V7", "iii7 VI7 ii7 V7 Imaj7 IVmaj7 ii7 V7", "Imaj7,vi7 ii7,V7 iii7,VI7 ii7,V7", "ii7,V7 Imaj7,IVmaj7 iii7,vi7 ii7,V7", "Imaj7 IVmaj7 iii7 VI7 ii7 V7 Imaj7 Imaj7", 0, 0},
   {"iim7b5 V7 i7 i7", "i7 iv7 iim7b5 V7", "iim7b5,V7 i7 iv7 bVII7", "i7 bVImaj7 iim7b5 V7", 0, 0, 0, 0},
   SC_MAJ, SC_DOR,
   {11, 66, 26, -1, -1}, {0, 26, 4, -1, -1}, {32, 33, -1, -1, -1}, {49, -1, -1, -1, -1}, {11, -1, -1, -1, -1}, {32, 40, -1, -1, -1},
   X_NONE, 1, {0, 0, 0, 0, 0},
   {{"x.....x.........", CM_BLOCK}, {"x..x......x.....", CM_BLOCK}, {"..x...x.....x...", CM_BLOCK}, {"x.....x...x....x", CM_BLOCK}, {0, 0}},
   {JZ1, JZ2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M},
   {"I4 A8 B8 A8 C8 A8 B8 A8 O4", "I4 A8 A8 B8 C8 C8 A8 B8 O4", "I2 A8 B8 C8 A8 B8 C8 A8 O4", 0},
   58, 64, 88, 78, 50, 72, 28, 55, 14, 0, 55, 1, 22, 20, 0, 0, -1,
   {116, 33, 50, 232, 40, 50}, 10, 1, 0, "Imaj7", "i7", 0},
  // 1 BOSSA NOVA
  {"Bossa Nova", 112, 138, 16, 0, 0, 30,
   {"Imaj7 vi7 ii7 V7", "ii7 V7 Imaj7 Imaj7", "ii7 V7 Imaj7 vi7 ii7 V7 Imaj7 Imaj7", "Imaj7 II7 ii7 V7", "Imaj7 IVmaj7 iii7 VI7 ii7 V7 Imaj7 Imaj7", 0, 0, 0},
   {"i7 iim7b5 V7 i7", "iim7b5 V7 i7 iv7", "i7 iv7 bVII7 bIIImaj7", "iim7b5 V7 i7 i7", 0, 0, 0, 0},
   SC_MAJ, SC_DOR,
   {73, 11, 24, -1, -1}, {24, 0, 26, -1, -1}, {32, 33, -1, -1, -1}, {49, -1, -1, -1, -1}, {73, -1, -1, -1, -1}, {40, 8, -1, -1, -1},
   X_NONE, 0, {"r.....5.r.....5.", "r..r..5.r..r..5.", 0, 0, 0},
   {{"x..x..x...x..x..", CM_BLOCK}, {"x..x..x..x..x...", CM_BLOCK}, {0, 0}, {0, 0}, {0, 0}},
   {BS1, BS2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M},
   {"I4 A8 B8 A8 C8 B8 A8 O4", "I4 A8 A8 B8 C8 A8 B8 O4", 0, 0},
   55, 62, 86, 82, 52, 70, 28, 55, 10, 0, 40, 1, 24, 20, 8, 0, -1,
   {71, 32, 47, 145, 40, 50}, 8, 1, 0, "Imaj7", "i7", 0},
  // 2 BLUES SHUFFLE
  {"Blues Shuffle", 84, 112, 16, 67, 0, 30,
   {"I7 I7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", "I7 IV7 I7 I7 IV7 IV7 I7 I7 V7 IV7 I7 V7", 0, 0, 0, 0, 0, 0},
   {"i7 i7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7 V7", "i7 iv7 i7 i7 iv7 iv7 i7 i7 bVI7 V7 i7 V7", 0, 0, 0, 0, 0, 0},
   SC_BLUES, SC_BLUES,
   {26, 66, 22, -1, -1}, {4, 16, 0, -1, -1}, {33, 32, -1, -1, -1}, {16, -1, -1, -1, -1}, {26, -1, -1, -1, -1}, {0, 8, -1, -1, -1},
   X_NONE, 2, {"r.5.6.b.6.5.r.5.", "r.r.5.5.6.6.5.5.", 0, 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_BLOCK}, {"x.....x.x.....x.", CM_BLOCK}, {"x...x...x...x...", CM_BLOCK}, {0, 0}, {0, 0}},
   {BL1, BL2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M},
   {"I4 A12 A12 B12 A12 O4", "I4 A12 B12 A12 B12 O4", 0, 0},
   52, 60, 82, 82, 48, 68, 28, 55, 16, 0, 55, 1, 24, 20, 2, 0, -1,
   {62, 33, 37, 124, 40, 50}, 8, 1, 0, "I7", "i7", 0},
  // 3 LO-FI BEATS
  {"Lo-Fi Beats", 70, 86, 16, 12, 28, 40,
   {"ii7 V7 Imaj7 vi7", "Imaj7 iii7 vi7 IVmaj7", "IVmaj7 V7 iii7 vi7", "Imaj9 vi9 ii9 V9", 0, 0, 0, 0},
   {"i7 iv7 bVII7 bIIImaj7", "iim7b5 V7 i7 iv7", "i9 iv9 bVIImaj7 bIIImaj7", "i7 bVImaj7 bIIImaj7 bVII7", 0, 0, 0, 0},
   SC_PMAJ, SC_PMIN,
   {4, 0, 11, -1, -1}, {4, 0, -1, -1, -1}, {35, 33, 38, -1, -1}, {89, -1, -1, -1, -1}, {108, -1, -1, -1, -1}, {8, 0, -1, -1, -1},
   X_NONE, 0, {"r.....r...r.....", "r..r....5.....r.", 0, 0, 0},
   {{"x.....x...x.....", CM_BLOCK}, {"x..x.....x.x....", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {0, 0}, {0, 0}},
   {LF1, LF2}, {A_C | A_P, A_D | A_B | A_C | A_M | A_P, A_D | A_B | A_C | A_M | A_P},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 C8 B8 O4", 0, 0},
   34, 62, 84, 88, 50, 70, 30, 55, 18, 12, 55, 1, 35, 22, 20, 1, -3,
   {77, 34, 40, 158, 34, 50}, 8, 1, 0, "Imaj7", "i7", 0},
  // 4 PIANO BALLAD
  {"Piano Ballad", 66, 84, 16, 0, 0, 35,
   {"I V vi IV", "vi IV I V", "I iii IV V", "IV V iii vi", "Iadd9 V vi IVadd9", "I vi IV V", 0, 0},
   {"i bVI bIII bVII", "i iv bVI V", "i bIII bVII iv", "iv i bVI bIII", 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {0, 40, 73, -1, -1}, {0, -1, -1, -1, -1}, {33, 32, -1, -1, -1}, {49, 52, -1, -1, -1}, {73, 40, -1, -1, -1}, {8, 0, -1, -1, -1},
   X_OCT, 0, {"r.......r.......", "r.......5.......", 0, 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_ARP}, {"x.x.x.x.x.x.x.x.", CM_ALB}, {"x...............", CM_BLOCK}, {0, 0}, {0, 0}},
   {PB1, PB2}, {A_C | A_P, A_B | A_C | A_M | A_P, A_D | A_B | A_C | A_M | A_P | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 O4", 0, 0},
   42, 64, 88, 92, 48, 70, 30, 55, 12, 0, 30, 0, 40, 28, 12, 0, 0,
   {120, 48, 48, 125, 29, 40}, 5, 1, 1, "I", "i", 0},
  // 5 CHAMBER STRINGS
  {"Chamber Strings", 80, 112, 16, 0, 0, 35,
   {"I V vi iii IV I IV V", "I vi IV V", "I IV V I", "I V vi IV", 0, 0, 0, 0},
   {"i iv V i", "i bVII bVI V", "i iv bVII bIII bVI iim7b5 V i", "i bVI iv V", 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {40, 73, 68, -1, -1}, {0, 46, 6, -1, -1}, {42, 43, -1, -1, -1}, {48, 49, -1, -1, -1}, {41, -1, -1, -1, -1}, {-1, -1, -1, -1, -1},
   X_THIRD, 0, {"r.......r.......", "r...r...r...r...", 0, 0, 0},
   {{"x.x.x.x.x.x.x.x.", CM_ALB}, {"x.x.x.x.x.x.x.x.", CM_ARPUD}, {"x.......x.......", CM_BLOCK}, {0, 0}, {0, 0}},
   {0, 0}, {A_C | A_P, A_B | A_C | A_M | A_P, A_B | A_C | A_M | A_P | A_X},
   {"I4 A8 B8 A8 B8 C8 A8 O4", "I4 A8 A8 B8 C8 B8 A8 O4", 0, 0},
   46, 62, 90, 92, 50, 72, 30, 55, 12, 0, 30, 0, 38, 30, 6, 0, 0,
   {60, 32, 50, 69, 29, 79}, 0, 1, 0, "I", "i", 0},
  // 6 CINEMATIC
  {"Cinematic", 58, 72, 16, 0, 0, 55,
   {"Iadd9 V vi7 IVmaj7", "Imaj7 iii7 IVmaj7 V", "I IVadd9 vi7 V", "vi7 IVmaj7 Iadd9 V", 0, 0, 0, 0},
   {"i bVI bIII bVII", "i iv bVI bVII", "i7 bVImaj7 bIIImaj7 bVII", "i bVII bVI bVII", 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {0, 8, 46, -1, -1}, {46, 0, -1, -1, -1}, {42, 43, -1, -1, -1}, {89, 94, 49, -1, -1}, {49, 52, -1, -1, -1}, {16, -1, -1, -1, -1},
   X_OCT, 0, {"r...............", "r.......5.......", 0, 0, 0},
   {{"x...x...x...x...", CM_ARPUD}, {"x...............", CM_SUS}, {"x.......x.......", CM_ARP}, {0, 0}, {0, 0}},
   {CM1, CM2}, {A_P | A_C, A_P | A_C | A_B | A_M, A_P | A_C | A_B | A_M | A_X | A_D},
   {"I4 A8 B8 C8 B8 A8 O4", "I4 A8 A8 B8 C8 B8 O4", 0, 0},
   26, 64, 90, 96, 48, 70, 28, 55, 8, 0, 60, 0, 60, 50, 0, 0, -1,
   {117, 35, 86, 167, 32, 66}, 3, 1, 1, "Iadd9", "i", 0},
  // 7 FOLK ACOUSTIC
  {"Folk Acoustic", 96, 124, 16, 10, 0, 25,
   {"I IV V I", "I V vi IV", "I IV I V", "I vi IV V", "I V IV I", 0, 0, 0},
   {"i bVII bVI bVII", "i iv v i", "i bIII bVII iv", "iv bVII bIII i", 0, 0, 0, 0},
   SC_PMAJ, SC_PMIN,
   {110, 73, 21, -1, -1}, {25, 24, -1, -1, -1}, {32, 33, -1, -1, -1}, {49, -1, -1, -1, -1}, {105, -1, -1, -1, -1}, {8, -1, -1, -1, -1},
   X_THIRD, 0, {"r.......5.......", "r...5...r...5...", 0, 0, 0},
   {{"x..x.xx.x..x.xx.", CM_STRUM}, {"x...x...x...x...", CM_STRUM}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {0, 0}, {0, 0}},
   {PB1, PB2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M | A_X | A_P},
   {"I4 A8 B8 A8 B8 C8 A8 B8 O4", "I4 A8 A8 B8 A8 C8 B8 O4", 0, 0},
   56, 62, 86, 86, 50, 70, 28, 55, 14, 0, 40, 1, 24, 18, 0, 0, 0,
   {104, 38, 54, 85, 26, 160}, 10, 1, 0, "I", "i", 0},
  // 8 REGGAE
  {"Reggae", 68, 84, 16, 12, 10, 25,
   {"I IV I V", "I vi IV V", "vi IV I V", 0, 0, 0, 0, 0},
   {"i bVII bVI bVII", "i iv bVII bVI", "i bIII iv i", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {22, 73, 11, -1, -1}, {27, 16, -1, -1, -1}, {33, 34, -1, -1, -1}, {16, -1, -1, -1, -1}, {73, -1, -1, -1, -1}, {0, 8, -1, -1, -1},
   X_NONE, 0, {"r.....r.r.....5.", "r..r..5.r.....r.", 0, 0, 0},
   {{"..x...x...x...x.", CM_BLOCK}, {"..x...x...x...x.", CM_STRUM}, {0, 0}, {0, 0}, {0, 0}},
   {RG1, RG2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M | A_P},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 O4", 0, 0},
   40, 62, 86, 78, 52, 68, 30, 55, 14, 0, 25, 0, 28, 20, 55, 0, 0,
   {140, 29, 44, 186, 23, 50}, 0, 1, 0, "I", "i", 0},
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
  {"Celtic Jig", 140, 172, 12, 0, 0, 35,
   {"I IV V I", "I V IV I", "I bVII IV I", "I V vi IV", 0, 0, 0, 0},
   {"i bVII bVI bVII", "i bIII bVII i", "i iv bVII i", 0, 0, 0, 0, 0},
   SC_MIX, SC_DOR,
   {110, 73, 74, -1, -1}, {25, 24, 46, -1, -1}, {32, 33, -1, -1, -1}, {49, -1, -1, -1, -1}, {46, -1, -1, -1, -1}, {8, -1, -1, -1, -1},
   X_THIRD, 0, {"r.....5.....", "r.....r.....", 0, 0, 0},
   {{"x.x.x.x.x.x.", CM_ARP}, {"x.....x.....", CM_BLOCK}, {"x.....x.x.x.", CM_STRUM}, {0, 0}, {0, 0}},
   {CL1, CL2}, {A_C, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M | A_X},
   {"I4 A16 B16 A16 B16 C16 A16 O4", "I4 A16 A16 B16 A16 B16 C16 B16 O4", 0, 0},
   60, 64, 88, 84, 50, 70, 28, 55, 12, 0, 30, 0, 22, 18, 0, 0, 0,
   {48, 33, 33, 81, 45, 68}, 6, 1, 0, "I", "i", 0},
  // 11 MUSIC BOX WALTZ (3/4)
  {"Music Box Waltz", 96, 126, 12, 0, 0, 35,
   {"I V I V", "I vi IV V", "I IV V I", "I iii vi IV", 0, 0, 0, 0},
   {"i iv V i", "i bVI iv V", "i bVII bVI V", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {10, 8, 0, -1, -1}, {46, 0, 24, -1, -1}, {42, 32, -1, -1, -1}, {49, 89, -1, -1, -1}, {8, -1, -1, -1, -1}, {-1, -1, -1, -1, -1},
   X_OCT, 0, {"r...........", 0, 0, 0, 0},
   {{"x.x.x.x.x.x.", CM_ARP}, {"....x...x...", CM_BLOCK}, {0, 0}, {0, 0}, {0, 0}},
   {0, 0}, {A_C | A_P, A_B | A_C | A_M | A_P, A_B | A_C | A_M | A_P | A_X},
   {"I4 A16 B16 A16 B16 C16 B16 O4", "I4 A16 A16 B16 C16 B16 O4", 0, 0},
   45, 66, 94, 92, 50, 70, 30, 55, 8, 0, 40, 0, 45, 35, 0, 0, 0,
   {60, 31, 45, 106, 34, 100}, 0, 1, 0, "I", "i", 0},
  // 12 FUNK
  {"Funk", 96, 112, 16, 0, 20, 70,
   {"I9 I9 IV9 IV9", "I7 I7 IV7 IV7 I7 I7 V7 IV7", "I9 IV9 I9 V7", 0, 0, 0, 0, 0},
   {"i7 i7 iv7 iv7", "i9 iv9 i9 V7", "i7 bVII7 i7 iv7", "i7 iv7 i7 V7", 0, 0, 0, 0},
   SC_MIX, SC_DOR,
   {65, 56, 66, -1, -1}, {27, 4, 16, -1, -1}, {36, 34, -1, -1, -1}, {16, -1, -1, -1, -1}, {61, -1, -1, -1, -1}, {0, 16, -1, -1, -1},
   X_NONE, 0, {"r..r..r.r..r.5..", "r.r.r..8r..r.5..", 0, 0, 0},
   {{"x.x..x.x..x.x...", CM_BLOCK}, {"x..x.x..x..x.x..", CM_BLOCK}, {0, 0}, {0, 0}, {0, 0}},
   {FN1, FN2}, {A_C | A_B, A_D | A_B | A_C | A_M, A_D | A_B | A_C | A_M},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 O4", 0, 0},
   50, 60, 86, 70, 50, 70, 30, 55, 8, 0, 60, 1, 18, 15, 10, 0, 0,
   {55, 42, 35, 112, 40, 50}, 8, 1, 0, "I9", "i7", 1},
  // 13 POP BRIGHT
  {"Pop Bright", 100, 124, 16, 0, 0, 35,
   {"I V vi IV", "vi IV I V", "I vi IV V", "IV I V vi", 0, 0, 0, 0},
   {"i bVI bIII bVII", "i bVII bVI V", "i iv bVI bVII", 0, 0, 0, 0, 0},
   SC_MAJ, SC_MIN,
   {73, 0, 27, -1, -1}, {0, 27, 25, -1, -1}, {33, 34, 38, -1, -1}, {49, 50, -1, -1, -1}, {50, 40, -1, -1, -1}, {0, 16, -1, -1, -1},
   X_OCT, 0, {"r.r.r.r.r.r.r.r.", "r.....r.r.....r.", "r..r..r.r..r..r.", 0, 0},
   {{"x...x...x...x...", CM_BLOCK}, {"x..x..x...x..x..", CM_BLOCK}, {"x.x.x.x.x.x.x.x.", CM_ARP}, {0, 0}, {0, 0}},
   {PP1, PP2}, {A_C | A_P, A_D | A_B | A_C | A_M | A_P, A_D | A_B | A_C | A_M | A_P | A_X},
   {"I4 A8 B8 A8 B8 C8 B8 O4", "I4 A8 A8 B8 A8 B8 B8 O4", 0, 0},
   58, 64, 88, 90, 50, 70, 30, 55, 8, 0, 30, 0, 32, 20, 10, 0, 1,
   {44, 27, 72, 62, 34, 67}, 10, 1, 1, "I", "i", 1},
};

const StyleDef *studio_styles(int *count) {
  if (count) *count = (int)(sizeof(STYLES) / sizeof(STYLES[0]));
  return STYLES;
}
