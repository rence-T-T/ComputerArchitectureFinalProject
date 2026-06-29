#pragma once

// ── COURT (cell units) ────────────────────────────────────────
#define CW          60   // X axis, court length
#define CH          22   // Y axis, court width

#define IN_X_MIN     3
#define IN_X_MAX    56
#define IN_Y_MIN     3
#define IN_Y_MAX    18
#define OUT_DEPTH    3   // chase/out-zone depth, both axes

#define NET_X       30
#define BASELINE_A   3
#define BASELINE_B  56
#define NETPOS_A    (NET_X - 2)
#define NETPOS_B    (NET_X + 2)

#define NVZ_HALF     7
#define NVZ_L_START (NET_X - NVZ_HALF)   // 23
#define NVZ_R_END   (NET_X + NVZ_HALF)   // 37

#define PAD_HALF     1

// ── Z AXIS / BALL HEIGHT ───────────────────────────────────────
#define GRAVITY        1     // bVZ decrement per tick
#define NET_CLEAR_Z   30
#define GROUND_Z       0

#define H_NORMAL      15
#define H_LOB         15
#define H_SMASH        0

#define NORMAL_BVZ0   18
#define NORMAL_BVX     1

#define LOB_BVZ0      28
#define LOB_BVX_NUM    3   // moves 3 cells...
#define LOB_BVX_DEN    4   // ...every 4 ticks

static const int8_t SMASH_BVZ0_OPTS[3] = {8, 10, 12};
static const int8_t SMASH_BVX_OPTS[2]  = {2, 3};

// ── TIMING ─────────────────────────────────────────────────────
#define BALL_MS     1000UL

// ── LIMITS ─────────────────────────────────────────────────────
#define MAX_TEAMS   10
#define MAX_PLAYERS 20
#define NAME_LEN    11
#define MAX_HIST     5
#define WIN_SCORE   11
#define WIN_LEAD     2
#define UNDO_DEPTH  10

// ── OPCODES ────────────────────────────────────────────────────
#define OP_UP   0x01
#define OP_DN   0x02
#define OP_SEL  0x03
#define OP_BCK  0x04
#define OP_UND  0x05
#define OP_RST  0x06
#define OP_P1AU 0x07
#define OP_P1AD 0x08
#define OP_P2AU 0x09
#define OP_P2AD 0x0A
#define OP_ANET 0x0B
#define OP_P3AU 0x0C
#define OP_P3AD 0x0D
#define OP_P4AU 0x0E
#define OP_P4AD 0x0F
#define OP_BNET 0x10
#define OP_BAD  0xFF

// ── EEPROM ─────────────────────────────────────────────────────
#define EEPROM_MAGIC 0xAB
#define EEPROM_VER   0x04   // bumped: Player gained section[3]

// ── TFT (1.44" ST7735, 128x128, hardware SPI) ──────────────────
#define TFT_CS       10
#define TFT_RST       8
#define TFT_DC        9   // "A0" on most 1.44" boards
// SDA->11, SCK->13 are the Uno's hardware SPI pins, library drives them
// automatically — no #define needed for those two.

#define TFT_W       128
#define TFT_H       128
#define TFT_SCORE_H  84   // reserved band for score/serve/phase - UNTESTED
#define TFT_COURT_H (TFT_H - TFT_SCORE_H)