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
  ST_HITTYPE,
  ST_LB_T, ST_LB_P,
  ST_HIST, ST_HIST_DET,
  ST_SET_A, ST_SET_B,
  ST_GAME, ST_WIN, ST_RST_CONF,
  ST_LEAVE_CONF, ST_FLUSH_CONF
};

enum RallyPhase { RP_SERVE, RP_FIRST_BOUNCE, RP_FREE };

// ── STRUCTS ────────────────────────────────────────────────────
struct Player {
  char     name[NAME_LEN];
  int8_t   teamIdx;
  uint16_t careerPts;
  uint8_t  highScore;
  uint8_t  played;
  bool     active;
  uint8_t  hitType[3];   // [0]=top [1]=mid [2]=bot -> HT_NORMAL/HT_SMASH/HT_LOB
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
  uint16_t matchNum;
  bool     aWon, valid;
};

// srvS = roster identity (1=P1, 2=P2) of the current server
struct Snap { uint8_t sA, sB, srv, srvT, srvS; bool swpA, swpB, srvU; };