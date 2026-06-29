#include "hardware.h"
#include "globals.h"
#include "game.h"

// ── TFT INSTANCE ───────────────────────────────────────────────
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// Court pixel region: bottom TFT_COURT_H rows (below score band)
// TFT_SCORE_H = 84 px  (score/serve/phase) — layout UNTESTED per spec
// TFT_COURT_H = 44 px  (128 - 84)
// courtToScreen maps cell (0..CW-1, 0..CH-1) → pixel (sx, sy)
// Each cell is scaled to fit, with the court region starting at y=TFT_SCORE_H.

// cell px widths: CW=60 → 2px wide per cell (128/60 ≈ 2.1, clamp to 2)
// cell px heights: CH=22 → 2px tall per cell (44/22 = 2)
#define CELL_W 2
#define CELL_H 2

void courtToScreen(int8_t cx, int8_t cy, int16_t &sx, int16_t &sy) {
  sx = (int16_t)cx * CELL_W;
  sy = TFT_SCORE_H + (int16_t)cy * CELL_H;
}

// ── COLOUR PALETTE ─────────────────────────────────────────────
// ST7735 uses RGB565
#define COL_BG        ST77XX_BLACK
#define COL_BORDER    0x7BEF   // mid-grey
#define COL_NET       0xFFFF   // white
#define COL_KITCHEN   0x39C7   // dark grey-blue
#define COL_PADDLE_A  0x07FF   // cyan
#define COL_PADDLE_B  0xF81F   // magenta

// Ball colours matching spec letter codes
// G/g → green family, W → white, r → light red, R → red
static uint16_t ballColour() {
  switch (ballColor()) {
    case BC_HIGH:       return 0x07E0;   // G  green
    case BC_NETRISK:    return 0xAFE5;   // g  light green
    case BC_BOUNCE1:    return 0xFFFF;   // W  white
    case BC_LASTCHANCE: return 0xFB8C;   // r  light red / orange
    case BC_BOUNCE2:    return 0xF800;   // R  red
  }
  return 0xFFFF;
}

// ── TFT INIT ───────────────────────────────────────────────────
void initTFT() {
  tft.initR(INITR_144GREENTAB);   // 1.44" ST7735 128x128
  tft.setRotation(0);
  tft.fillScreen(COL_BG);
}

// ── COURT FRAME ────────────────────────────────────────────────
void drawCourtFrameTFT() {
  // Score band background
  tft.fillRect(0, 0, TFT_W, TFT_SCORE_H, COL_BG);

  // Court background
  tft.fillRect(0, TFT_SCORE_H, TFT_W, TFT_COURT_H, COL_BG);

  // Border (1px inside the court pixel region)
  tft.drawRect(0, TFT_SCORE_H, (int16_t)(CW * CELL_W), TFT_COURT_H, COL_BORDER);

  // Net: vertical line at NET_X
  int16_t netSX = (int16_t)NET_X * CELL_W;
  tft.drawFastVLine(netSX, TFT_SCORE_H, TFT_COURT_H, COL_NET);
  if (CELL_W > 1) tft.drawFastVLine(netSX + 1, TFT_SCORE_H, TFT_COURT_H, COL_NET);

  // Kitchen lines (NVZ_L_START and NVZ_R_END)
  int16_t kLsx = (int16_t)NVZ_L_START * CELL_W;
  int16_t kRsx = (int16_t)NVZ_R_END   * CELL_W;
  tft.drawFastVLine(kLsx, TFT_SCORE_H, TFT_COURT_H, COL_KITCHEN);
  tft.drawFastVLine(kRsx, TFT_SCORE_H, TFT_COURT_H, COL_KITCHEN);
}

void clearCourtTFT() {
  tft.fillRect(0, TFT_SCORE_H, TFT_W, TFT_COURT_H, COL_BG);
  drawCourtFrameTFT();
}

// ── BALL ───────────────────────────────────────────────────────
void drawBallTFT(int8_t x, int8_t y) {
  int16_t sx, sy;
  courtToScreen(x, y, sx, sy);
  tft.fillRect(sx, sy, CELL_W, CELL_H, ballColour());
}

// ── PADDLES ────────────────────────────────────────────────────
void drawPaddlesTFT() {
  // Team A (left side)
  for (int8_t dy = -PAD_HALF; dy <= PAD_HALF; dy++) {
    int16_t sx, sy;
    courtToScreen(pAx, p1aY + dy, sx, sy);
    tft.fillRect(sx, sy, CELL_W, CELL_H, COL_PADDLE_A);
    courtToScreen(pAx, p1bY + dy, sx, sy);
    tft.fillRect(sx, sy, CELL_W, CELL_H, COL_PADDLE_A);
  }
  // Team B (right side)
  for (int8_t dy = -PAD_HALF; dy <= PAD_HALF; dy++) {
    int16_t sx, sy;
    courtToScreen(pBx, p2aY + dy, sx, sy);
    tft.fillRect(sx, sy, CELL_W, CELL_H, COL_PADDLE_B);
    courtToScreen(pBx, p2bY + dy, sx, sy);
    tft.fillRect(sx, sy, CELL_W, CELL_H, COL_PADDLE_B);
  }
}

// ── SCORE BAND ─────────────────────────────────────────────────
// Layout is UNTESTED on real hardware — see spec open items.
// Band: 128 x 84 px. Roughly:
//   Row 0-15  : team names (small font)
//   Row 16-39 : big score digits
//   Row 40-55 : serve indicator + ball colour char
//   Row 56-71 : rally phase
//   Row 72-83 : Z height bar (debug aid)
void drawScoreTFT() {
  tft.fillRect(0, 0, TFT_W, TFT_SCORE_H, COL_BG);
  tft.setTextWrap(false);

  // ── Team names ─────────────────────────────────────────────
  tft.setTextSize(1);
  tft.setTextColor(COL_PADDLE_A);
  tft.setCursor(0, 0);
  if (selA >= 0) tft.print(T[selA].name);

  tft.setTextColor(COL_PADDLE_B);
  tft.setCursor(70, 0);
  if (selB >= 0) tft.print(T[selB].name);

  // ── Scores (large) ─────────────────────────────────────────
  tft.setTextSize(3);   // ~18px tall glyphs

  tft.setTextColor(COL_PADDLE_A);
  tft.setCursor(2, 16);
  if (rSA < 10) tft.print('0');
  tft.print(rSA);

  // separator
  tft.setTextColor(COL_BORDER);
  tft.setCursor(56, 16);
  tft.print('-');

  tft.setTextColor(COL_PADDLE_B);
  tft.setCursor(80, 16);
  if (rSB < 10) tft.print('0');
  tft.print(rSB);

  // ── Serve indicator ────────────────────────────────────────
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(0, 42);
  tft.print(F("Srv:"));
  tft.print(rSrvT == 0 ? T[selA].name : T[selB].name);
  tft.print('/');
  tft.print(srvSlot);

  // ── Ball colour state char ─────────────────────────────────
  tft.setTextColor(ballColour());
  tft.setCursor(100, 42);
  tft.print(ballColorChar());

  // ── Rally phase ────────────────────────────────────────────
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(0, 54);
  switch (rPhase) {
    case RP_SERVE:        tft.print(F("SERVE"));        break;
    case RP_FIRST_BOUNCE: tft.print(F("MUST BOUNCE"));  break;
    case RP_FREE:         tft.print(F("FREE PLAY"));    break;
  }

  // ── Z height debug bar ────────────────────────────────────
  // Maps bZ 0..60 → 0..56 px width
  tft.setCursor(0, 68);
  tft.setTextColor(ST77XX_CYAN);
  tft.print(F("Z:"));
  tft.print(bZ);
  int16_t barW = (int16_t)bZ * 56 / 60;
  if (barW > 56) barW = 56;
  tft.fillRect(20, 75, barW,  5, ST77XX_CYAN);
  tft.fillRect(20 + barW, 75, 56 - barW, 5, COL_BG);
}

// ── AUDIO ──────────────────────────────────────────────────────
void audio(const __FlashStringHelper* e) {
  Serial.print(F("[AUDIO] ")); Serial.println(e);
}

// ── 7-SEG / SCORE SERIAL ───────────────────────────────────────
void pScore() {
  Serial.print(F("[SCORE] "));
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