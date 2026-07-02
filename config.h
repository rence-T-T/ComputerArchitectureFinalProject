#pragma once

// ── COURT ──────────────────────────────────────────────────────
#define CW          60   // X axis: court length (net-to-net direction)
#define CH          22   // Y axis: court width (sideline-to-sideline)
#define OUT_HALF     3   // chase/out-zone depth, same on every side, both axes
#define NET_X       30
#define NVZ_HALF     7   // kitchen half-depth (scaled ~1.8x from the old NVZ_HALF=4)
#define NVZ_L_START (NET_X - NVZ_HALF)
#define NVZ_R_END   (NET_X + NVZ_HALF)
#define BASELINE_A   OUT_HALF           // in-bounds near baseline (X)
#define BASELINE_B  (CW - 1 - OUT_HALF) // in-bounds far baseline (X)
#define NETPOS_A    (NET_X - 2)
#define NETPOS_B    (NET_X + 2)
#define READY_A     (BASELINE_A + 10)   // default paddle X: 10 cells in from baseline
#define READY_B     (BASELINE_B - 10)
#define Y_IN_MIN     OUT_HALF           // in-bounds top edge (Y)
#define Y_IN_MAX    (CH - 1 - OUT_HALF) // in-bounds bottom edge (Y)
#define PAD_HALF     1

// ── Z-AXIS BALL PHYSICS ────────────────────────────────────────
#define GRAVITY        1
#define NET_THRESHOLD 30   // min Z to clear the net
#define BOUNCE_REBOUND_VZ 6 // fixed little rehop given on the 1st bounce, so a
                             // 2nd Z=0 (point over) naturally follows a few
                             // ticks later instead of never happening again

// Hit types (assigned per player, per paddle-section)
#define HT_NORMAL 0
#define HT_SMASH  1
#define HT_LOB    2

#define H_NORMAL  15   // paddle contact height (Z) ball launches from
#define H_LOB     15
#define H_SMASH    0

#define H_SERVE     15   // launch height, same as Normal
#define VXNUM_SERVE  1
#define VXDEN_SERVE  1
#define VZ0_SERVE_MIN  3
#define VZ0_SERVE_MAX 12   // inclusive - full range verified in-bounds

#define VZ0_NORMAL 14  // fixed
#define VXNUM_NORMAL 1
#define VXDEN_NORMAL 1

#define VZ0_LOB    20  // fixed
#define VXNUM_LOB  3
#define VXDEN_LOB  4   // ~0.75 cells/tick

#define VXDEN_SMASH 1
// Smash bVZ0 randomly drawn from {8,10,12}, bVX randomly drawn from {2,3}.
// See rollSmash() in game.cpp.

// ── TIMING ─────────────────────────────────────────────────────
#define BALL_MS     1000UL

// ── TFT (2.8" ST7789, no touch) ─────────────────────────────────
#define TFT_CS   10
#define TFT_RST   8
#define TFT_DC    9
// SDA->11 (MOSI) and SCK->13 are the Uno's fixed hardware SPI pins,
// wired directly, no #define needed - the library uses them automatically.

#define TFT_W   320   // landscape (rotation 1)
#define TFT_H   240

// ── LIMITS ─────────────────────────────────────────────────────
#define MAX_TEAMS    5
#define MAX_PLAYERS 10
#define NAME_LEN     5
#define MAX_HIST     5
#define WIN_SCORE   11
#define WIN_LEAD     2
#define UNDO_DEPTH   3

// ── OPCODES ────────────────────────────────────────────────────
#define OP_UP   0x01
#define OP_DN   0x02
#define OP_SEL  0x03
#define OP_BCK  0x04
#define OP_UND  0x05
#define OP_RST  0x06

#define OP_P1A_U 0x07
#define OP_P1A_D 0x08
#define OP_P1A_L 0x09
#define OP_P1A_R 0x0A

#define OP_P1B_U 0x0B
#define OP_P1B_D 0x0C
#define OP_P1B_L 0x0D
#define OP_P1B_R 0x0E

#define OP_P2A_U 0x0F
#define OP_P2A_D 0x10
#define OP_P2A_L 0x11
#define OP_P2A_R 0x12

#define OP_P2B_U 0x13
#define OP_P2B_D 0x14
#define OP_P2B_L 0x15
#define OP_P2B_R 0x16

#define OP_BAD  0xFF

// ── EEPROM ─────────────────────────────────────────────────────
#define EEPROM_MAGIC 0xAB
#define EEPROM_VER   0x04   // bumped: Player struct grew (hitType[3])