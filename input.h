#pragma once
#include <Arduino.h>

// ── CORE INPUT PIPELINE ────────────────────────────────────────
void decode(uint8_t op);

// ── PHYSICAL BUTTONS (menu/system controls) ─────────────────────
// Pins 2/3 = scroll/select (short vs long press), 6/12 = undo/reset.
// pollButtons() handles its own debounce/long-press timing and also
// drives the on-screen letter-picker used for name entry (iMode).
void buttonsInit();
void pollButtons();

// ── ANALOG PADDLE CONTROLLERS ───────────────────────────────────
// Reads A2-A5 fresh every call and writes directly into qP1aY/qP1aX etc.
// Called once per game tick from tickBall().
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
void execLeaveConf(uint8_t op);
void execFlushConf(uint8_t op);