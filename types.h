#pragma once
#include <Arduino.h>
#include "config.h"

// ── STATES ─────────────────────────────────────────────────────
enum State {
  ST_MENU,
  ST_TEAMS, ST_DETAIL,
  ST_ADD_TN, ST_ADD_P1, ST_ADD_P2,
  ST_EDT_TN, ST_EDT_P1, ST_EDT_P2,
  ST_REASSIGN, ST_DEL_CONF,
  ST_LB_T, ST_LB_P,
  ST_HIST, ST_HIST_DET,
  ST_SET_A, ST_SET_B,
  ST_GAME, ST_WIN, ST_RST_CONF,
  ST_SECTIONS
};

enum RallyPhase { RP_SERVE, RP_FIRST_BOUNCE, RP_FREE };

// Pre-assigned per player, per paddle section. Set at registration/edit,
// fixed for the whole match.
enum HitType : uint8_t { HIT_NORMAL, HIT_LOB, HIT_SMASH };

// Derived each tick from bZ/bVZ/bBounceCnt, for Serial + TFT color coding.
enum BallColor : uint8_t {
  BC_HIGH,       // 'G' ascending, or descending but Z >= NET_CLEAR_Z
  BC_NETRISK,    // 'g' descending, Z < NET_CLEAR_Z, before 1st bounce
  BC_BOUNCE1,    // 'W' 1st bounce
  BC_LASTCHANCE, // 'r' after 1st bounce, before 2nd
  BC_BOUNCE2     // 'R' 2nd bounce, point over
};

// ── STRUCTS ────────────────────────────────────────────────────
struct Player {
  char     name[NAME_LEN];
  int8_t   teamIdx;
  uint16_t careerPts;
  uint8_t  highScore;
  uint8_t  played;
  bool     active;
  HitType  section[3];   // [0]=top [1]=mid [2]=bot, defaults HIT_NORMAL
};

struct Team {
  char    name[NAME_LEN];
  uint8_t wins, losses;
  int8_t  p1, p2;
  bool    active;
};

struct MatchRec {
  char     tA[NAME_LEN], tB[NAME_LEN];
  uint8_t  sA, sB;
  uint16_t rallyCnt;
  bool     aWon, valid;
};

struct Snap { uint8_t sA, sB, srv, srvT, srvS; bool swpA, swpB, srvU; };