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
bool paddleCoversY(int8_t centerY, int8_t y);

// ── HIT TYPES / PHYSICS HELPERS ─────────────────────────────────
int8_t sectionOf(int8_t centerY, int8_t y);
void   rollSmash(int16_t &vz0, uint8_t &vxnum);
void   rollServe(int16_t &vz0);   // <-- new
void   applyHitType(uint8_t ht);
void   rollDeflection(int8_t section);
void   processHit(uint8_t team, int8_t centerY, int8_t ny, int8_t hitterIdx);

// ── BALL COLOR STATE (for UI) ───────────────────────────────────
// Returns 'G','g','W','r','R' per the Z/bounce-derived color state rules.
char ballColorState();

// ── MATCH FLOW ─────────────────────────────────────────────────
void startGame();
void applyMoves();
void tickBall();
void pushSnap();
void resolvePt(uint8_t rallyWinner, const __FlashStringHelper* reason = nullptr);
void endMatch(uint8_t wt);