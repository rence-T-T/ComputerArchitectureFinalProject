#pragma once

// ── COURT ──────────────────────────────────────────────────────
#define CW          33
#define CH           9
#define NET_X       16
#define NVZ_HALF     4
#define NVZ_L_START (NET_X - NVZ_HALF)
#define NVZ_R_END   (NET_X + NVZ_HALF)
#define BASELINE_A   2
#define NETPOS_A    (NET_X - 2)
#define BASELINE_B  (CW - 3)
#define NETPOS_B    (NET_X + 2)
#define PAD_HALF     1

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
#define EEPROM_VER   0x03
