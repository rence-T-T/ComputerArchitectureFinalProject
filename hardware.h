#pragma once
#include <Arduino.h>
#include "config.h"

// ── AUDIO ──────────────────────────────────────────────────────
// Swap body with DFPlayer serial command when moving to hardware.
void audio(const __FlashStringHelper* e);

// ── 7-SEG SIMULATION ───────────────────────────────────────────
// Swap body with 74HC595 shiftOut when moving to hardware.
void pScore();

// ── FLAGS ──────────────────────────────────────────────────────
// Swap body with MCP23017 digitalWrite when moving to hardware.
void pFlags();
void setFlags(int val, bool win);

// ── ALU ────────────────────────────────────────────────────────
int  ALU_add(int a, int b);
int  ALU_sub(int a, int b);
bool ALU_win(uint8_t sA, uint8_t sB);
