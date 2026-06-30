#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "config.h"

// ── TFT (1.44" ST7735) ─────────────────────────────────────────
extern Adafruit_ST7735 tft;
void tftInit();
void tftSplash(const char* line1, const char* line2);
void tftDrawGame();
void tftDrawMenu(const char* title, const char** items, int8_t count, int8_t selected, const char* footer);
void tftDrawDetail(const char* title, const char** lines, int8_t count, const char* footer);
void tftLoading(const __FlashStringHelper* msg);
void tftPrompt(const __FlashStringHelper* label, const char* current);
void tftMessage(const __FlashStringHelper* msg);
void tftConfirm(const __FlashStringHelper* title, const __FlashStringHelper* line2);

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