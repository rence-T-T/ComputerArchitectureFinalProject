#include "hardware.h"
#include "globals.h"
#include "game.h"

// ── TFT (1.44" ST7735) ─────────────────────────────────────────
// Wiring: VCC->5V  GND->GND  CS->10  RESET->8  A0(DC)->9
//         SDA(MOSI)->11  SCK->13  LED->5V  (hardware SPI on the Uno)
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

// ── COURT RENDER SCALE ─────────────────────────────────────────
static const int16_t SX   = 2;              // X scale - fills 120/128px, keep
static const int16_t SY   = 4;              // Y scale - expanded to fill ~88px
static const int16_t CX0  = (128 - CW * SX) / 2;  // = 4
static const int16_t CY0  = 14;
static const int16_t CWpx = CW * SX;        // 120
static const int16_t CHpx = CH * SY;        // 88

void tftInit() {
  tft.initR(INITR_144GREENTAB);
  tft.setRotation(0);
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextWrap(false);
}

void tftSplash(const char* line1, const char* line2) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, 50);
  tft.print(line1);
  tft.setCursor(4, 62);
  tft.print(line2);
}

void tftDrawGame() {
  tft.fillScreen(ST77XX_BLACK);

  // Header
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(2, 2);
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
  // skips the kitchen/NVZ area as per real pickleball court markings
  int16_t clineY = CY0 + ((Y_IN_MIN + Y_IN_MAX) * SY) / 2 + 2;
  int16_t clineColor = tft.color565(120, 120, 120);
  tft.drawFastHLine(
    CX0 + BASELINE_A   * SX, clineY,
    (NVZ_L_START - BASELINE_A) * SX, clineColor);
  tft.drawFastHLine(
    CX0 + NVZ_R_END    * SX, clineY,
    (BASELINE_B - NVZ_R_END + 1) * SX, clineColor);

  // ── PADDLES ─────────────────────────────────────────────────
  // 4 distinct player colors
  uint16_t colA1 = ST77XX_BLUE;
  uint16_t colA2 = tft.color565(0, 180, 255);   // sky blue
  uint16_t colB1 = ST77XX_RED;
  uint16_t colB2 = ST77XX_YELLOW;

  // Each paddle is 3 cells tall (PAD_HALF=1 so top/mid/bot = 3 rows).
  // Section divider lines are drawn in white between each cell.
  int16_t padH = (PAD_HALF * 2 + 1) * SY;       // 3 * 4 = 12px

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
  tft.fillRect(CX0 + bX * SX - 1, CY0 + bY * SY - 1, 3, 3, ballColor);

  // Footer - anchored just below court
  int16_t fy = CY0 + CHpx + 2;
  tft.drawFastHLine(0, fy - 1, 128, tft.color565(60, 60, 60));
  const char* ph;
  if      (rPhase == RP_SERVE)        ph = "SERVE";
  else if (rPhase == RP_FIRST_BOUNCE) ph = "MUST BOUNCE";
  else                                ph = "FREE PLAY";
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(2, fy);
  tft.print(ph);
  tft.setCursor(2, fy + 10);
  char buf2[22];
  snprintf(buf2, sizeof(buf2), "Rally:%u Z:%d", rallyCount, (int)bZ);
  tft.print(buf2);
}
// ── GENERIC MENU LIST ────────────────────────────────────────────
// 8px font rows: title at y=2, list starts y=16, ~10px per row,
// footer pinned at y=118 (just above bottom edge).
void tftDrawMenu(const char* title, const char** items, int8_t count, int8_t selected, const char* footer) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(2, 2);
  tft.print(title);
  tft.drawFastHLine(0, 11, 128, tft.color565(60, 60, 60));

  const int8_t maxRows = 9;            // (118-16)/10 ≈ 10, keep one row margin
  int8_t start = 0;
  if (selected >= maxRows) start = selected - maxRows + 1;

  for (int8_t i = 0; i < maxRows && (start + i) < count; i++) {
    int8_t idx = start + i;
    int16_t y = 16 + i * 10;
    bool hi = (idx == selected);
    tft.setTextColor(hi ? ST77XX_BLACK : ST77XX_WHITE, hi ? ST77XX_WHITE : ST77XX_BLACK);
    if (hi) tft.fillRect(0, y - 1, 128, 9, ST77XX_WHITE);
    tft.setCursor(3, y);
    tft.print(items[idx]);
  }

  tft.drawFastHLine(0, 116, 128, tft.color565(60, 60, 60));
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(2, 118);
  tft.print(footer);
}

// ── GENERIC DETAIL / INFO SCREEN ──────────────────────────────────
void tftDrawDetail(const char* title, const char** lines, int8_t count, const char* footer) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(2, 2);
  tft.print(title);
  tft.drawFastHLine(0, 11, 128, tft.color565(60, 60, 60));

  for (int8_t i = 0; i < count && i < 9; i++) {
    tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
    tft.setCursor(3, 16 + i * 10);
    tft.print(lines[i]);
  }

  tft.drawFastHLine(0, 116, 128, tft.color565(60, 60, 60));
  tft.setCursor(2, 118);
  tft.print(footer);
}

// ── BLOCKING LOADING FLASH ────────────────────────────────────
// Used only around genuinely heavy ops (EEPROM save/load, sorts).
void tftLoading(const __FlashStringHelper* msg) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, 56);
  tft.print(msg);
}

// ── TEXT-ENTRY PROMPT ──────────────────────────────────────────
void tftPrompt(const __FlashStringHelper* label, const char* current) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(4, 40);
  tft.print(label);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, 54);
  tft.print(current);
  tft.print('_');
  tft.setCursor(4, 100);
  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  tft.print(F("Type, E=Confirm"));
}

// ── 3-SECOND INFO FLASH ─────────────────────────────────────────
// Blocks for a fixed window, then returns. Caller is responsible
// for re-rendering the real screen afterward.
void tftMessage(const __FlashStringHelper* msg) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_YELLOW, ST77XX_BLACK);
  tft.setCursor(4, 56);
  tft.print(msg);
  delay(3000);
}

// ── YES/NO CONFIRM SCREEN ───────────────────────────────────────
// Draws and returns immediately - it does NOT wait internally.
// The state machine (ST_DEL_CONF / ST_RST_CONF) handles the actual
// E/B input on the next decode() call, same as today.
void tftConfirm(const __FlashStringHelper* title, const __FlashStringHelper* line2) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(4, 40);
  tft.print(title);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(4, 54);
  tft.print(line2);
  tft.setCursor(4, 100);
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