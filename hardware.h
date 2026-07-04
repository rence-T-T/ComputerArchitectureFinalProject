#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#define _SS_MAX_RX_BUFF 16
#include <SoftwareSerial.h>
#include <DFPlayerMini_Fast.h>
#include "config.h"


// ── TFT (2.8" ST7789) ────────────────────────────────────────────
extern Adafruit_ST7789 tft;

// Re-declared so hardware.cpp/ui.cpp keep working unchanged - these
// are plain RGB565 values, identical to what Adafruit_ST77xx.h defined.
#define ST77XX_BLACK   0x0000
#define ST77XX_WHITE   0xFFFF
#define ST77XX_RED     0xF800
#define ST77XX_GREEN   0x07E0
#define ST77XX_BLUE    0x001F
#define ST77XX_CYAN    0x07FF
#define ST77XX_YELLOW  0xFFE0

void tftInit();
void tftSplash(const char* line1, const char* line2);
void tftDrawGame();
// footerL is drawn under the Scroll button (left), footerR under the
// Select button (right) - keeps on-screen text spatially matched to
// which physical button does what.
void tftDrawMenu(const char* title, const char** items, int8_t count, int8_t selected, const __FlashStringHelper* footerL, const __FlashStringHelper* footerR);
void tftDrawDetail(const char* title, const char** lines, int8_t count, const __FlashStringHelper* footerL, const __FlashStringHelper* footerR);
void tftLoading(const __FlashStringHelper* msg);
void tftPrompt(const __FlashStringHelper* label, const char* current);
void tftMessage(const __FlashStringHelper* msg);
void tftConfirm(const __FlashStringHelper* title, const __FlashStringHelper* line2);
// Brief blocking flash showing why a point ended and who it went to.
void tftCallout(const __FlashStringHelper* reason, uint8_t winningTeam);

// ── AUDIO ──────────────────────────────────────────────────────
// Track numbers passed straight to DFPlayer - no more string
// compares, no more duplicate string tables between caller and
// audio() itself. Matches the old strcmp_P track assignments 1:1.
enum : uint8_t {
  SND_BOOT = 1, SND_MATCH_START, SND_HIT, SND_FAULT_NET, SND_POINT,
  SND_WIN, SND_SECOND_SERVER, SND_SIDE_OUT, SND_UNDO_FAIL, SND_UNDO,
  SND_RESET, SND_CONFIRM
};
// Swap body with DFPlayer serial command when moving to hardware.
void audio(uint8_t track);
// ── DFPlayer Mini (audio) ────────────────────────────────────────
extern SoftwareSerial dfSerial;
extern DFPlayerMini_Fast dfPlayer;
void dfInit();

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