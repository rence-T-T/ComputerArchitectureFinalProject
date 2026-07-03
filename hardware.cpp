#include "hardware.h"
#include "globals.h"
#include "game.h"
// DEBUG / DBG() now live in config.h (pulled in via hardware.h)

// ── TFT (2.8" ST7789) ───────────────────────────────────────────
Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);

// ── COURT RENDER SCALE ─────────────────────────────────────────
static const int16_t SX   = 5;
static const int16_t SY   = 8;
static const int16_t CX0  = (TFT_W - CW * SX) / 2;
static const int16_t CY0  = 34;
static const int16_t CWpx = CW * SX;
static const int16_t CHpx = CH * SY;

void tftInit() {
  tft.init(240, 320);
  tft.setRotation(1);
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextWrap(false);
}

void tftSplash(const char* line1, const char* line2) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 100);
  tft.print(line1);
  tft.setCursor(8, 130);
  tft.print(line2);
}

// ── LEFT/RIGHT FOOTER HELPER ─────────────────────────────────────
// Left text sits under the physical Scroll button (pin 2), right
// text sits under Select (pin 3) - button position on the board now
// maps directly to text position on screen.
static uint16_t flashStrLen(const __FlashStringHelper* f) {
  if (!f) return 0;
  return (uint16_t)strlen_P((PGM_P)f);
}

static void printFooterLR(int16_t y, const __FlashStringHelper* left, const __FlashStringHelper* right) {
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  if (flashStrLen(left) > 0) {
    tft.setCursor(4, y);
    tft.print(left);
  }
  uint16_t rlen = flashStrLen(right);
  if (rlen > 0) {
    int16_t rx = TFT_W - 4 - (int16_t)(rlen * 6);   // 6px/char at textSize(1)
    if (rx < 4) rx = 4;
    tft.setCursor(rx, y);
    tft.print(right);
  }
}

void tftDrawGame() {
  tft.startWrite();
  tft.fillScreen(ST77XX_BLACK);

  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, 4);
  char buf[22];
  snprintf_P(buf, sizeof(buf), PSTR("A:%02d S%d B:%02d"), rSA, rSrv, rSB);
  tft.print(buf);
  tft.drawFastHLine(0, 26, TFT_W, tft.color565(60, 60, 60));

  int16_t ibx = CX0 + BASELINE_A  * SX;
  int16_t iby = CY0 + Y_IN_MIN    * SY;
  int16_t ibw = (BASELINE_B - BASELINE_A + 1) * SX;
  int16_t ibh = (Y_IN_MAX   - Y_IN_MIN   + 1) * SY;

  tft.drawRect(CX0, CY0, CWpx, CHpx, tft.color565(50, 50, 50));
  tft.drawRect(ibx, iby, ibw, ibh, ST77XX_WHITE);
  tft.drawFastVLine(CX0 + NET_X * SX, iby, ibh, ST77XX_WHITE);
  tft.drawFastVLine(CX0 + NVZ_L_START * SX, iby, ibh, ST77XX_CYAN);
  tft.drawFastVLine(CX0 + NVZ_R_END   * SX, iby, ibh, ST77XX_CYAN);

  int16_t clineY = CY0 + ((Y_IN_MIN + Y_IN_MAX) * SY) / 2 + 3;
  int16_t clineColor = tft.color565(120, 120, 120);
  tft.drawFastHLine(CX0 + BASELINE_A * SX, clineY, (NVZ_L_START - BASELINE_A) * SX, clineColor);
  tft.drawFastHLine(CX0 + NVZ_R_END  * SX, clineY, (BASELINE_B - NVZ_R_END + 1) * SX, clineColor);

  uint16_t colA1 = ST77XX_BLUE;
  uint16_t colA2 = tft.color565(0, 180, 255);
  uint16_t colB1 = ST77XX_RED;
  uint16_t colB2 = ST77XX_YELLOW;
  int16_t padH = (PAD_HALF * 2 + 1) * SY;

  auto drawPaddle = [&](int8_t cx, int8_t centerY, uint16_t color) {
    int16_t px = CX0 + cx      * SX;
    int16_t py = CY0 + (centerY - PAD_HALF) * SY;
    tft.fillRect(px, py, SX, padH, color);
    tft.drawFastHLine(px, py + SY,     SX, ST77XX_WHITE);
    tft.drawFastHLine(px, py + SY * 2, SX, ST77XX_WHITE);
  };

  drawPaddle(p1aX, p1aY, colA1);
  drawPaddle(p1bX, p1bY, colA2);
  drawPaddle(p2aX, p2aY, colB1);
  drawPaddle(p2bX, p2bY, colB2);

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

  int16_t fy = CY0 + CHpx + 6;
  tft.drawFastHLine(0, fy - 2, TFT_W, tft.color565(60, 60, 60));
  const __FlashStringHelper* ph;
  if      (rPhase == RP_SERVE)        ph = F("SERVE");
  else if (rPhase == RP_FIRST_BOUNCE) ph = F("MUST BOUNCE");
  else                                ph = F("FREE PLAY");
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, fy);
  tft.print(ph);
  tft.setCursor(4, fy + 10);
  char buf2[22];
  snprintf_P(buf2, sizeof(buf2), PSTR("Rally:%u Z:%d"), rallyCount, (int)bZ);
  tft.print(buf2);
  printFooterLR(fy + 22, F("Hold=Leave"), F(""));

  tft.endWrite();
}

// ── GENERIC MENU LIST ────────────────────────────────────────────
void tftDrawMenu(const char* title, const char** items, int8_t count, int8_t selected, const __FlashStringHelper* footerL, const __FlashStringHelper* footerR) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(4, 4);
  tft.print(title);
  tft.drawFastHLine(0, 24, TFT_W, tft.color565(60, 60, 60));

  const int16_t rowY0    = 30;
  const int16_t rowH     = 20;
  const int16_t footerY  = TFT_H - 20;
  const int8_t  maxRows  = (footerY - rowY0) / rowH;

  int8_t start = 0;
  if (selected >= maxRows) start = selected - maxRows + 1;

  tft.setTextSize(2);
  for (int8_t i = 0; i < maxRows && (start + i) < count; i++) {
    int8_t idx = start + i;
    int16_t y = rowY0 + i * rowH;
    bool hi = (idx == selected);
    tft.setTextColor(hi ? ST77XX_BLACK : ST77XX_WHITE, hi ? ST77XX_WHITE : ST77XX_BLACK);
    if (hi) tft.fillRect(0, y - 2, TFT_W, rowH - 2, ST77XX_WHITE);
    tft.setCursor(6, y);
    tft.print(items[idx]);
  }

  tft.drawFastHLine(0, footerY - 2, TFT_W, tft.color565(60, 60, 60));
  printFooterLR(footerY + 4, footerL, footerR);
}

// ── GENERIC DETAIL / INFO SCREEN ──────────────────────────────────
void tftDrawDetail(const char* title, const char** lines, int8_t count, const __FlashStringHelper* footerL, const __FlashStringHelper* footerR) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(4, 4);
  tft.print(title);
  tft.drawFastHLine(0, 24, TFT_W, tft.color565(60, 60, 60));

  const int16_t rowY0   = 30;
  const int16_t rowH    = 20;
  const int16_t footerY = TFT_H - 20;
  const int8_t  maxRows = (footerY - rowY0) / rowH;

  tft.setTextSize(2);
  for (int8_t i = 0; i < count && i < maxRows; i++) {
    tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
    tft.setCursor(6, rowY0 + i * rowH);
    tft.print(lines[i]);
  }

  tft.drawFastHLine(0, footerY - 2, TFT_W, tft.color565(60, 60, 60));
  printFooterLR(footerY + 4, footerL, footerR);
}

// ── BLOCKING LOADING FLASH ────────────────────────────────────
void tftLoading(const __FlashStringHelper* msg) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 112);
  tft.print(msg);
}

// ── TEXT-ENTRY PROMPT ──────────────────────────────────────────
void tftPrompt(const __FlashStringHelper* label, const char* current) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(8, 80);
  tft.print(label);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 110);
  tft.print(current);
  tft.print('_');
  // Scroll (left button) picks the character / backs out; Select
  // (right button) commits a character / finishes the whole name.
  printFooterLR(170, F("Scroll=Char"), F("Select=Pick"));
  printFooterLR(182, F("Hold=Back"),   F("Hold=Done"));
}

// ── 3-SECOND INFO FLASH ─────────────────────────────────────────
void tftMessage(const __FlashStringHelper* msg) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  tft.setCursor(8, 112);
  tft.print(msg);
  delay(3000);
}

// ── YES/NO CONFIRM SCREEN ───────────────────────────────────────
void tftConfirm(const __FlashStringHelper* title, const __FlashStringHelper* line2) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(8, 80);
  tft.print(title);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 110);
  tft.print(line2);
  // Scroll (left button) = No, Select (right button) = Yes - matches
  // physical layout so no memorizing which press means what.
  printFooterLR(170, F("Scroll=No"), F("Select=Yes"));
}

// ── AUDIO ──────────────────────────────────────────────────────
void audio(uint8_t track) {
  if (track) dfPlayer.play(track);
}

// ── DFPlayer Mini ─────────────────────────────────────────────
SoftwareSerial dfSerial(4, 5);
DFPlayerMini_Fast dfPlayer;

void dfInit() {
  dfSerial.begin(9600);
  dfPlayer.begin(dfSerial, /*ackFeedback=*/false);
  dfPlayer.volume(20);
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
// No Serial output - only pScore() feeds the shift registers for now.
// This stays a stub until the MCP23017 wiring for fZ/fOV/fN goes in.
void pFlags() {
  // Placeholder for future MCP23017 digitalWrite calls.
}
// ── FLAGS (ALU-style status register) ───────────────────────────
// val = the score just written (post ALU_add), win = ALU_win() result.
// Mirrors a classic Z/N/V flags register: Z=zero, N=negative (unused
// here since scores are unsigned, kept for symmetry), V=overflow/win.
void setFlags(int val, bool win) {
  fZ  = (val == 0);
  fN  = false;
  fOV = win;
  pFlags();
}

// ── ALU ────────────────────────────────────────────────────────
int  ALU_add(int a, int b) { return a + b; }
int  ALU_sub(int a, int b) { return a - b; }

bool ALU_win(uint8_t sA, uint8_t sB) {
  int hi   = sA > sB ? sA : sB;
  int diff = sA > sB ? ALU_sub(sA, sB) : ALU_sub(sB, sA);
  return hi >= WIN_SCORE && diff >= WIN_LEAD;
}