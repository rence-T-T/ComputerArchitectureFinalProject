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

// ── CPU REGISTERS ──────────────────────────────────────────────
extern uint8_t rSA, rSB;
extern uint8_t rSrv, rSrvT;
extern uint8_t srvSlot;   // roster identity (1=P1, 2=P2) of current server

// ── STATUS FLAGS ───────────────────────────────────────────────
extern bool fZ, fOV, fN;

// ── MATCH POINT ATTRIBUTION [team: 0=A 1=B][srvSlot-1] ────────
extern uint8_t mPts[2][2];

// ── TEXT INPUT ─────────────────────────────────────────────────
extern char    ibuf[NAME_LEN];
extern uint8_t ilen;
extern bool    iMode;
extern char    tmpTN[NAME_LEN], tmpP1[NAME_LEN];

// ── PADDLES ────────────────────────────────────────────────────
extern int8_t p1aY, p1bY;
extern int8_t p2aY, p2bY;
extern int8_t pAx;
extern int8_t pBx;
extern bool   aAtNet, bAtNet;

// ── QUEUED MOVES (buffered per tick) ───────────────────────────
extern int8_t qP1a, qP1b;
extern int8_t qP2a, qP2b;
extern bool   qANetPend, qBNetPend;

// ── BALL ───────────────────────────────────────────────────────
extern int8_t  bX, bY, bVX, bVY;
extern bool    gRun;
extern unsigned long lastTick;

// ── RULE STATE ─────────────────────────────────────────────────
extern RallyPhase rPhase;
extern bool       ballBouncedSinceHit;
extern bool       srvUsed;   // true = 2nd server is up (or game-start single)
extern uint16_t   rallyCount;
