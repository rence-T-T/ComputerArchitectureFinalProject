#pragma once
#include "types.h"

// ── POSITIONING ────────────────────────────────────────────────
void resetPosA();
void resetPosB();

// ── BALL ───────────────────────────────────────────────────────
void spawnBall();

// ── Z-AXIS PHYSICS ─────────────────────────────────────────────
void      launchBall(HitType type);   // sets bZ=H, bVZ=bVZ0, bType, bMoveAccum=0
void      rollSmash(int8_t &bvz0, int8_t &bvx);
bool      netCleared();               // bZ >= NET_CLEAR_Z at the NET_X-crossing tick
BallColor ballColor();
char      ballColorChar();

// ── COURT GEOMETRY ─────────────────────────────────────────────
bool inKitchenA(int8_t x);
bool inKitchenB(int8_t x);
bool paddleCoversY_A(int8_t y);
bool paddleCoversY_B(int8_t y);
bool inBoundsX(int8_t x);
bool inBoundsY(int8_t y);
bool atOutermostEdge(int8_t x, int8_t y);

// ── SECTION DEFLECTION ─────────────────────────────────────────
int8_t sectionIndex(int8_t paddleCenterY, int8_t contactY); // 0=top 1=mid 2=bot
void   deflect(int8_t section);

// ── MATCH FLOW ─────────────────────────────────────────────────
void startGame();
void applyMoves();
void tickBall();
void pushSnap();
void resolvePt(uint8_t rallyWinner);
void endMatch(uint8_t wt);