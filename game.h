#pragma once
#include <Arduino.h>

// ── POSITIONING ────────────────────────────────────────────────
// Snaps a team's paddles back to their official starting rows.
// Which paddle lands top vs bottom is decided by the swap flag.
void resetPosA();
void resetPosB();

// ── BALL ───────────────────────────────────────────────────────
void spawnBall();

// ── COURT GEOMETRY ─────────────────────────────────────────────
bool inKitchenA(int8_t x);
bool inKitchenB(int8_t x);
bool paddleCoversY_A(int8_t y);
bool paddleCoversY_B(int8_t y);

// ── MATCH FLOW ─────────────────────────────────────────────────
void startGame();
void applyMoves();
void tickBall();
void pushSnap();
void resolvePt(uint8_t rallyWinner);
void endMatch(uint8_t wt);
