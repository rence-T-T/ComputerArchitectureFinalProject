#include "hardware.h"
#include "globals.h"
#include "game.h"    // ballColorChar()

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// ── TFT INIT ───────────────────────────────────────────────────
void initTFT() {
  tft.initR(INITR_144GREENTAB);   // 1.44" 128x128 green-tab variant
  tft.setRotation(0);
  tft.fillScreen(ST77XX_BLACK);
}

// Cell dimensions mapped into the court band (below score area)
static int16_t cellW() { return max(1, (int16_t)(TFT_W  / CW)); }
static int16_t cellH() { return max(1, (int16_t)(TFT_COURT_H / CH)); }

void courtToScreen(int8_t cx, int8_t cy, int16_t &sx, int16_t &sy) {
  sx = (int16_t)cx * cellW();
  sy = TFT_SCORE_H + (int16_t)cy * cellH();
}

void drawCourtFrameTFT() {
  // Court outline
  tft.drawRect(0, TFT_SCORE_H, TFT_W, TFT_COURT_H, ST77XX_WHITE);
  // Net (vertical line at NET_X)
  int16_t nx, ny;
  courtToScreen(NET_X, 0, nx, ny);
  tft.drawFastVLine(nx, TFT_SCORE_H, TFT_COURT_H, ST77XX_WHITE);
  // Kitchen lines
  int16_t klx, kly, krx, kry;
  courtToScreen(NVZ_L_START, 0, klx, kly);
  courtToScreen(NVZ_R_END,   0, krx, kry);
  tft.drawFastVLine(klx, TFT_SCORE_H, TFT_COURT_H, ST77XX_CYAN);
  tft.drawFastVLine(krx, TFT_SCORE_H, TFT_COURT_H, ST77XX_CYAN);
}

void clearCourtTFT() {
  tft.fillRect(0, TFT_SCORE_H, TFT_W, TFT_COURT_H, ST77XX_BLACK);
}

void drawBallTFT(int8_t x, int8_t y) {
  int16_t sx, sy;
  courtToScreen(x, y, sx, sy);
  uint16_t col;
  switch (ballColor()) {
    case BC_HIGH:        col = ST77XX_GREEN;   break;
    case BC_NETRISK:     col = 0x07E0;         break; // lighter green
    case BC_BOUNCE1:     col = ST77XX_WHITE;   break;
    case BC_LASTCHANCE:  col = 0xFBE0;         break; // light red/orange
    case BC_BOUNCE2:     col = ST77XX_RED;     break;
    default:             col = ST77XX_YELLOW;  break;
  }
  tft.fillRect(sx, sy, max(2, cellW()), max(2, cellH()), col);
}

void drawPaddlesTFT() {
  int16_t sx, sy;
  // Team A (P1a)
  courtToScreen(pAx, p1aY, sx, sy);
  tft.fillRect(sx, sy - PAD_HALF * cellH(), cellW(), (PAD_HALF * 2 + 1) * cellH(), ST77XX_BLUE);
  // Team A (P1b)
  courtToScreen(pAx, p1bY, sx, sy);
  tft.fillRect(sx, sy - PAD_HALF * cellH(), cellW(), (PAD_HALF * 2 + 1) * cellH(), ST77XX_BLUE);
  // Team B (P2a)
  courtToScreen(pBx, p2aY, sx, sy);
  tft.fillRect(sx, sy - PAD_HALF * cellH(), cellW(), (PAD_HALF * 2 + 1) * cellH(), ST77XX_RED);
  // Team B (P2b)
  courtToScreen(pBx, p2bY, sx, sy);
  tft.fillRect(sx, sy - PAD_HALF * cellH(), cellW(), (PAD_HALF * 2 + 1) * cellH(), ST77XX_RED);
}

// Score band: ~84px at top.  Layout is approximate — needs pixel-testing on device.
void drawScoreTFT() {
  tft.fillRect(0, 0, TFT_W, TFT_SCORE_H, ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_WHITE);

  // Score line: "00 - 00" centered
  char buf[12];
  snprintf(buf, sizeof(buf), "%02u-%02u", rSA, rSB);
  tft.setCursor(20, 2);
  tft.print(buf);

  // Serve indicator
  tft.setTextSize(1);
  tft.setCursor(2, 22);
  tft.print(F("SRV:"));
  tft.print(rSrv);
  tft.print(rSrvT == 0 ? F(" A") : F(" B"));

  // Rally phase
  tft.setCursor(2, 34);
  const __FlashStringHelper* ph;
  if      (rPhase == RP_SERVE)        ph = F("SERVE     ");
  else if (rPhase == RP_FIRST_BOUNCE) ph = F("MUST BNCE ");
  else                                ph = F("FREE PLAY ");
  tft.print(ph);

  // Ball state char + Z height
  tft.setCursor(2, 46);
  tft.print(F("BALL:"));
  tft.print(ballColorChar());
  tft.print(F(" Z:"));
  tft.print(bZ);
  tft.print(F("   "));

  // Rally count
  tft.setCursor(2, 58);
  tft.print(F("RALLY:"));
  tft.print(rallyCount);
  tft.print(F("   "));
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
  drawScoreTFT();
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