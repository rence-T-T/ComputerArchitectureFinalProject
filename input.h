#pragma once
#include <Arduino.h>

// ── CORE INPUT PIPELINE ────────────────────────────────────────
uint8_t fetch(char c);
void    decode(uint8_t op);

// ── ANALOG PADDLE CONTROLLERS ───────────────────────────────────
// Reads A2-A5 fresh every call and writes directly into qP1aY/qP1aX etc.
// Called once per game tick from tickBall() - no debounce, no opcodes.
void pollGameControllers();

// ── TEXT INPUT HANDLER ─────────────────────────────────────────
void onText();

// ── STATE HANDLERS ─────────────────────────────────────────────
void execMenu(uint8_t op);
void execTeams(uint8_t op);
void execDetail(uint8_t op);
void execReassign(uint8_t op);
void execDelConf(uint8_t op);
void execHitType(uint8_t op);
void execLBT(uint8_t op);
void execLBP(uint8_t op);
void execHist(uint8_t op);
void execHistDet(uint8_t op);
void execSetA(uint8_t op);
void execSetB(uint8_t op);
void execWin(uint8_t op);
void execRstConf(uint8_t op);