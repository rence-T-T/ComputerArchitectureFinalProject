#pragma once
#include "types.h"   // pulls in config.h and Arduino.h

// ── DATA ───────────────────────────────────────────────────────
extern Team     T[MAX_TEAMS];
extern Player   P[MAX_PLAYERS];
extern MatchRec H[MAX_HIST];
extern Snap     undoStk[UNDO_DEPTH];

extern int8_t  undoTop;
extern int8_t  histHead;
extern uint8_t histCnt;
extern int8_t  histDet;

// ── UI STATE ───────────────────────────────────────────────────
extern State  st;
extern int8_t cur;
extern int8_t selA, selB;
extern int8_t detT;
extern int8_t editT, editP;
extern bool   reassignP1;
extern bool   swappedA;   // false: P1=left(top), P2=right(btm,serves)
extern bool   swappedB;   // false: P1=left(btm), P2=right(top,serves)

// ── HIT-TYPE ASSIGNMENT SCREEN ─────────────────────────────────
extern int8_t htPlayer;        // player index currently being edited
extern int8_t htCur;           // 0=top 1=mid 2=bot 3=confirm row
extern int8_t htChainPlayer2;  // -1, or a 2nd player to chain to (registration)
extern State  htFinalState;    // where to land after the screen is done
extern int8_t htFinalCur;      // cursor to restore on htFinalState

// ── CPU REGISTERS ──────────────────────────────────────────────
extern uint8_t rSA, rSB;
extern uint8_t rSrv, rSrvT;
extern uint8_t srvSlot;   // roster identity (1=P1, 2=P2) of current server

// ── STATUS FLAGS ───────────────────────────────────────────────
extern bool fZ, fOV, fN;

// ── MATCH POINT ATTRIBUTION [team: 0=A 1=B][srvSlot-1] ────────
extern uint8_t mPts[2][2];
extern uint16_t totalMatches;   // lifetime match counter, persisted to EEPROM

// ── TEXT INPUT ─────────────────────────────────────────────────
extern char    ibuf[NAME_LEN];
extern uint8_t ilen;
extern bool    iMode;
extern char    tmpTN[NAME_LEN], tmpP1[NAME_LEN];

// ── PADDLES ────────────────────────────────────────────────────
extern int8_t p1aY, p1bY;
extern int8_t p2aY, p2bY;
extern int8_t p1aX, p1bX;
extern int8_t p2aX, p2bX;

// ── QUEUED MOVES (buffered per tick) ───────────────────────────
extern int8_t qP1aY, qP1bY;
extern int8_t qP2aY, qP2bY;
extern int8_t qP1aX, qP1bX;
extern int8_t qP2aX, qP2bX;

// ── BALL: X/Y (cells) ──────────────────────────────────────────
extern int8_t  bX, bY;
extern int8_t  bVXdir;          // +1 = heading A->B, -1 = heading B->A
extern uint8_t bVXnum, bVXden;  // speed = bVXnum/bVXden cells per tick
extern int8_t  bXAccum;         // fractional-step accumulator
extern int8_t  bVY;             // -1/0/+1, set on deflection
extern uint8_t bYTickCtr;       // counts ticks since last Y step; Y applies every 3rd tick

// ── BALL: Z (height) ───────────────────────────────────────────
extern int16_t bZ;
extern int16_t bVZ;

// ── BALL: RULE-STATE ───────────────────────────────────────────
extern uint8_t bounces;            // # of Z=0 events since the last successful hit
extern bool    lastBounceInKitchen;
extern uint8_t ballLastHitTeam;    // 0=A, 1=B - whoever struck the ball last (serve counts)

extern bool    gRun;
extern unsigned long lastTick;

// ── RULE STATE ─────────────────────────────────────────────────
extern RallyPhase rPhase;
extern bool       srvUsed;   // true = 2nd server is up (or game-start single)
extern uint16_t   rallyCount;