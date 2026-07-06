#pragma once

// ── DEBUG LOGGING ──────────────────────────────────────────────
// Flip to 1 while developing to get full Serial diagnostics back
// ("[LOG]", "[FAULT]", "[OK]", "[!]", raw controller reads, etc).
// At 0 (release build) every DBG(...) call AND its format string
// is compiled out entirely - this is where most of the flash win
// below comes from, since those messages just duplicated info
// already shown on the TFT.
#ifndef DEBUG
#define DEBUG 0
#endif
#if DEBUG
  #define DBG(x) x
#else
  #define DBG(x)
#endif

// ── BUTTONS ────────────────────────────────────────────────────
// Menu/system controls only. Paddle movement still comes from the
// analog joysticks on A2-A5 (see pollGameControllers in input.cpp).
#define PIN_SCROLL   2   // short=scroll/next   long=back
#define PIN_SELECT   3   // short=select        long=finish text entry
#define PIN_UNDO     6
#define PIN_RESET   12

#define BTN_DEBOUNCE_MS   25
#define BTN_LONGPRESS_MS 600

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
#define UNDO_DEPTH   2

// ── OPCODES ────────────────────────────────────────────────────
#define OP_UP   0x01
#define OP_DN   0x02
#define OP_SEL  0x03
#define OP_BCK  0x04
#define OP_UND  0x05
#define OP_RST  0x06
#define OP_BAD  0xFF
#define OP_FLUSH 0x07   // long-press Reset while on Main Menu
// (P1A/P1B/P2A/P2B directional opcodes removed - paddle movement is now
//  read continuously from analog controllers in pollGameControllers(),
//  not dispatched through the Serial opcode pipeline.)

// ── EEPROM ─────────────────────────────────────────────────────
#define EEPROM_MAGIC 0xAB
#define EEPROM_VER   0x05   // bumped: MatchRec grew (matchNum), added totalMatches

// ── 74HC595 (7-SEGMENT DRIVER) ──────────────────────────────────
// DS   -> Pin 11 (MOSI, shared with TFT SPI)
// SHCP -> Pin 13 (SCK,  shared with TFT SPI)
// STCP -> Pin 7  (latch, dedicated)
#define PIN_595_LATCH   7

// ── MCP23017 (STATUS FLAG LEDS) ─────────────────────────────────
#define MCP23017_ADDR    0x20
#define MCP_IODIRA       0x00
#define MCP_OLATA        0x14
#define LED_BIT_ZERO     4   // GPA4
#define LED_BIT_OVERFLOW 5   // GPA5
#define LED_BIT_NEG      6   // GPA6