#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "config.h"

// ── AUDIO ──────────────────────────────────────────────────────
void audio(const __FlashStringHelper* e);

// ── 7-SEG SIMULATION ───────────────────────────────────────────
void pScore();

// ── FLAGS ──────────────────────────────────────────────────────
void pFlags();
void setFlags(int val, bool win);

// ── ALU ────────────────────────────────────────────────────────
int  ALU_add(int a, int b);
int  ALU_sub(int a, int b);
bool ALU_win(uint8_t sA, uint8_t sB);

// ── TFT (1.44" ST7735, 128x128, hardware SPI) ──────────────────
extern Adafruit_ST7735 tft;

void initTFT();
void clearCourtTFT();
void drawCourtFrameTFT();        // border, net, kitchen lines
void drawBallTFT(int8_t x, int8_t y);
void drawPaddlesTFT();
void drawScoreTFT();             // ~84px band - layout UNTESTED, see spec
void courtToScreen(int8_t cx, int8_t cy, int16_t &sx, int16_t &sy);