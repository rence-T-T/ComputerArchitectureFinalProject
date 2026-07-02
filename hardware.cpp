#include "hardware.h"
#include "globals.h"
#include "game.h"

// ── TFT (2.8" ST7789) ───────────────────────────────────────────
// Wiring: VCC->5V  GND->GND  CS->10  RESET->8  A0(DC)->9
//         SDA(MOSI)->11  SCK->13  LED->5V  (hardware SPI on the Uno)
Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);

// ── COURT RENDER SCALE ─────────────────────────────────────────
static const int16_t SX   = 5;                      // X scale
static const int16_t SY   = 8;                       // Y scale
static const int16_t CX0  = (TFT_W - CW * SX) / 2;    // = 10
static const int16_t CY0  = 30;
static const int16_t CWpx = CW * SX;                  // 300
static const int16_t CHpx = CH * SY;                  // 176

void tftInit() {
  tft.init(240, 320);      // native panel resolution
  tft.setRotation(1);      // landscape -> 320x240
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextWrap(false);
}

void tftSplash(const char* line1, const char* line2) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 110);
  tft.print(line1);
  tft.setCursor(8, 124);
  tft.print(line2);
}

void tftDrawGame() {
  tft.fillScreen(ST77XX_BLACK);

  // Header
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, 4);
  char buf[22];
  snprintf(buf, sizeof(buf), "A:%02d S%d B:%02d", rSA, rSrv, rSB);
  tft.print(buf);

  // Inbounds pixel region - used by every line below
  int16_t ibx = CX0 + BASELINE_A  * SX;
  int16_t iby = CY0 + Y_IN_MIN    * SY;
  int16_t ibw = (BASELINE_B - BASELINE_A + 1) * SX;
  int16_t ibh = (Y_IN_MAX   - Y_IN_MIN   + 1) * SY;

  // Outer out-zone boundary
  tft.drawRect(CX0, CY0, CWpx, CHpx, tft.color565(50, 50, 50));

  // Inner in-bounds boundary
  tft.drawRect(ibx, iby, ibw, ibh, ST77XX_WHITE);

  // Net - inbounds only, not through out zone
  tft.drawFastVLine(CX0 + NET_X * SX, iby, ibh, ST77XX_WHITE);

  // Kitchen lines - inbounds only
  tft.drawFastVLine(CX0 + NVZ_L_START * SX, iby, ibh, ST77XX_CYAN);
  tft.drawFastVLine(CX0 + NVZ_R_END   * SX, iby, ibh, ST77XX_CYAN);

  // Service centerline - left side (baseline to kitchen), right side (kitchen to baseline)
  int16_t clineY = CY0 + ((Y_IN_MIN + Y_IN_MAX) * SY) / 2 + 3;
  int16_t clineColor = tft.color565(120, 120, 120);
  tft.drawFastHLine(
    CX0 + BASELINE_A   * SX, clineY,
    (NVZ_L_START - BASELINE_A) * SX, clineColor);
  tft.drawFastHLine(
    CX0 + NVZ_R_END    * SX, clineY,
    (BASELINE_B - NVZ_R_END + 1) * SX, clineColor);

  // ── PADDLES ─────────────────────────────────────────────────
  uint16_t colA1 = ST77XX_BLUE;
  uint16_t colA2 = tft.color565(0, 180, 255);   // sky blue
  uint16_t colB1 = ST77XX_RED;
  uint16_t colB2 = ST77XX_YELLOW;

  int16_t padH = (PAD_HALF * 2 + 1) * SY;       // 3 * 8 = 24px

  auto drawPaddle = [&](int8_t cx, int8_t centerY, uint16_t color) {
    int16_t px = CX0 + cx      * SX;
    int16_t py = CY0 + (centerY - PAD_HALF) * SY;
    tft.fillRect(px, py, SX, padH, color);
    // divider between top and mid section
    tft.drawFastHLine(px, py + SY,       SX, ST77XX_WHITE);
    // divider between mid and bot section
    tft.drawFastHLine(px, py + SY * 2,   SX, ST77XX_WHITE);
  };

  drawPaddle(p1aX, p1aY, colA1);
  drawPaddle(p1bX, p1bY, colA2);
  drawPaddle(p2aX, p2aY, colB1);
  drawPaddle(p2bX, p2bY, colB2);

  // Ball
  char cs = ballColorState();
  uint16_t ballColor;
  switch (cs) {
    case 'G': ballColor = ST77XX_GREEN;                break;
    case 'g': ballColor = tft.color565(150, 255, 150); break;
    case 'W': ballColor = ST77XX_WHITE;                break;
    case 'r': ballColor = tft.color565(255, 150, 150); break;
    default:  ballColor = ST77XX_RED;                  break;
  }
  tft.fillRect(CX0 + bX * SX - 2, CY0 + bY * SY - 3, 4, 6, ballColor);

  // Footer - anchored just below court
  int16_t fy = CY0 + CHpx + 6;
  tft.drawFastHLine(0, fy - 2, TFT_W, tft.color565(60, 60, 60));
  const char* ph;
  if      (rPhase == RP_SERVE)        ph = "SERVE";
  else if (rPhase == RP_FIRST_BOUNCE) ph = "MUST BOUNCE";
  else                                ph = "FREE PLAY";
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, fy);
  tft.print(ph);
  tft.setCursor(4, fy + 12);
  char buf2[22];
  snprintf(buf2, sizeof(buf2), "Rally:%u Z:%d", rallyCount, (int)bZ);
  tft.print(buf2);
}

// ── GENERIC MENU LIST ────────────────────────────────────────────
void tftDrawMenu(const char* title, const char** items, int8_t count, int8_t selected, const char* footer) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(4, 4);
  tft.print(title);
  tft.drawFastHLine(0, 16, TFT_W, tft.color565(60, 60, 60));

  const int16_t rowY0    = 22;
  const int16_t rowH     = 14;
  const int16_t footerY  = TFT_H - 16;
  const int8_t  maxRows  = (footerY - rowY0) / rowH;

  int8_t start = 0;
  if (selected >= maxRows) start = selected - maxRows + 1;

  for (int8_t i = 0; i < maxRows && (start + i) < count; i++) {
    int8_t idx = start + i;
    int16_t y = rowY0 + i * rowH;
    bool hi = (idx == selected);
    tft.setTextColor(hi ? ST77XX_BLACK : ST77XX_WHITE, hi ? ST77XX_WHITE : ST77XX_BLACK);
    if (hi) tft.fillRect(0, y - 2, TFT_W, rowH - 1, ST77XX_WHITE);
    tft.setCursor(6, y);
    tft.print(items[idx]);
  }

  tft.drawFastHLine(0, footerY - 2, TFT_W, tft.color565(60, 60, 60));
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, footerY + 4);
  tft.print(footer);
}

// ── GENERIC DETAIL / INFO SCREEN ──────────────────────────────────
void tftDrawDetail(const char* title, const char** lines, int8_t count, const char* footer) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(4, 4);
  tft.print(title);
  tft.drawFastHLine(0, 16, TFT_W, tft.color565(60, 60, 60));

  const int16_t rowY0   = 22;
  const int16_t rowH    = 14;
  const int16_t footerY = TFT_H - 16;
  const int8_t  maxRows = (footerY - rowY0) / rowH;

  for (int8_t i = 0; i < count && i < maxRows; i++) {
    tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
    tft.setCursor(6, rowY0 + i * rowH);
    tft.print(lines[i]);
  }

  tft.drawFastHLine(0, footerY - 2, TFT_W, tft.color565(60, 60, 60));
  tft.setCursor(4, footerY + 4);
  tft.print(footer);
}

// ── BLOCKING LOADING FLASH ────────────────────────────────────
void tftLoading(const __FlashStringHelper* msg) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 116);
  tft.print(msg);
}

// ── TEXT-ENTRY PROMPT ──────────────────────────────────────────
void tftPrompt(const __FlashStringHelper* label, const char* current) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(8, 96);
  tft.print(label);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 112);
  tft.print(current);
  tft.print('_');
  tft.setCursor(8, 160);
  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  tft.print(F("Type, E=Confirm"));
}

// ── 3-SECOND INFO FLASH ─────────────────────────────────────────
void tftMessage(const __FlashStringHelper* msg) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  tft.setCursor(8, 116);
  tft.print(msg);
  delay(3000);
}

// ── YES/NO CONFIRM SCREEN ───────────────────────────────────────
void tftConfirm(const __FlashStringHelper* title, const __FlashStringHelper* line2) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(8, 96);
  tft.print(title);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 112);
  tft.print(line2);
  tft.setCursor(8, 160);
  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  tft.print(F("E=Yes  B=No"));
}

// ── AUDIO ──────────────────────────────────────────────────────
void audio(const __FlashStringHelper* e) {
  Serial.print(F("[AUDIO] ")); Serial.println(e);
}

// ── 7-SEG SIMULATION ───────────────────────────────────────────
void pScore() {
  Serial.print(F("[7SEG] "));
  if (rSA < 10) Serial.print('0'); Serial.print(rSA);
  Serial.print(F(" | S:")); Serial.print(rSrv);
  Serial.print(F(" | "));
  if (rSB < 10) Serial.print('0'); Serial.println(rSB);
}

// ── FLAGS ──────────────────────────────────────────────────────
void pFlags() {
  Serial.print(F("[FLAGS] Z=")); Serial.print(fZ  ? '1' : '0');
  Serial.print(F(" OV="));      Serial.print(fOV ? '1' : '0');
  Serial.print(F(" N="));       Serial.println(fN  ? '1' : '0');
}

void setFlags(int val, bool win) {
  fZ = (val == 0); fOV = win; fN = (val < 0); pFlags();
}

// ── ALU ────────────────────────────────────────────────────────
int  ALU_add(int a, int b) { return a + b; }
int  ALU_sub(int a, int b) { return a - b; }

bool ALU_win(uint8_t sA, uint8_t sB) {
  int hi   = sA > sB ? sA : sB;
  int diff = sA > sB ? ALU_sub(sA, sB) : ALU_sub(sB, sA);
  return hi >= WIN_SCORE && diff >= WIN_LEAD;
}