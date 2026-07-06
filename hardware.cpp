#include "hardware.h"
#include "globals.h"
#include "helpers.h"
#include "game.h"
// DEBUG / DBG() now live in config.h (pulled in via hardware.h)

// ── TFT (2.8" ST7789) ───────────────────────────────────────────
Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);

// This panel bitwise-inverts every color word before displaying it
// (see the note in hardware.h). Named ST77XX_* colors are already
// pre-inverted constants, but ANY custom color built with
// tft.color565(r,g,b) needs the same treatment - use this helper
// instead of calling tft.color565() directly.
static inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  uint16_t c = tft.color565(r, g, b);
  return (uint16_t)(~c);
}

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
  // invertDisplay() didn't correct this panel - color inversion is
  // handled purely in software now (pre-inverted constants + rgb()).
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

// ── SHARED POPUP CORE ─────────────────────────────────────────
// Every blocking screen (info message, yes/no confirm, point callout,
// loading flash) is really the same two-line layout with an optional
// footer, so they all now funnel through this one draw routine
// instead of each carrying its own copy of the fillScreen/setCursor/
// print boilerplate. line2 is a plain RAM string so callers that need
// to splice in runtime data (like tftCallout's winner name) can just
// build it into a stack buffer and pass it straight in.
static char popBuf[24];
static const char* popFS(const __FlashStringHelper* f) {
  strncpy_P(popBuf, (PGM_P)f, sizeof(popBuf) - 1);
  popBuf[sizeof(popBuf) - 1] = '\0';
  return popBuf;
}

static void tftPopupDraw(const __FlashStringHelper* title, const char* line2,
                          uint16_t titleColor,
                          const __FlashStringHelper* footerL, const __FlashStringHelper* footerR) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(titleColor, ST77XX_BLACK);
  tft.setCursor(8, 80);
  tft.print(title);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(8, 110);
  tft.print(line2);
  printFooterLR(170, footerL, footerR);
}

// ── BLOCKING LOADING FLASH ────────────────────────────────────
void tftLoading(const __FlashStringHelper* msg) {
  tftPopupDraw(msg, "", ST77XX_WHITE, nullptr, nullptr);
}

// ── 3-SECOND INFO FLASH ─────────────────────────────────────────
void tftMessage(const __FlashStringHelper* msg) {
  tftPopupDraw(msg, "", ST77XX_YELLOW, nullptr, nullptr);
  delay(3000);
}

// ── YES/NO CONFIRM SCREEN ───────────────────────────────────────
void tftConfirm(const __FlashStringHelper* title, const __FlashStringHelper* line2) {
  // Scroll (left button) = No, Select (right button) = Yes - matches
  // physical layout so no memorizing which press means what.
  tftPopupDraw(title, popFS(line2), ST77XX_CYAN, F("N"), F("Y"));
}

// ── POINT CALLOUT ────────────────────────────────────────────────
// Brief blocking flash fired the instant a point is decided, so it's
// always clear WHY the rally ended and which team it was awarded to.
void tftCallout(const __FlashStringHelper* reason, uint8_t winningTeam) {
  const char* winnerName = (winningTeam == 0) ? T[selA].name : T[selB].name;
  char buf[24];
  char* p = appendStr_P(buf, PSTR("Rally: "));
  appendStr(p, winnerName);
  tftPopupDraw(reason, buf, ST77XX_YELLOW, nullptr, nullptr);
  delay(1200);
}

// ── SMALL FOOTER-ROW COORD FORMATTER (e.g. "A1(12,7)") ──────────
static void fmtCoord(char* dst, PGM_P label, int8_t x, int8_t y) {
  char* p = appendStr_P(dst, label);
  *p++ = '(';
  p = appendInt(p, x);
  *p++ = ',';
  p = appendInt(p, y);
  *p++ = ')';
  *p = '\0';
}

void tftDrawGame() {
  tft.startWrite();
  tft.fillScreen(ST77XX_BLACK);

  // ── PADDLE / PLAYER COLOR PALETTE ───────────────────────────────
  // Declared once here so the header score row and the paddles
  // drawn further down always stay in sync. Built through rgb() so
  // they render as true colors on this bitwise-inverting panel.
  uint16_t colA1 = ST77XX_BLUE;
  uint16_t colA2 = rgb(255, 140, 0);   // orange
  uint16_t colB1 = ST77XX_RED;
  uint16_t colB2 = rgb(160, 0, 200);   // purple

  // ── 4-COLUMN LAYOUT (used by both header rows and the footer
  // coordinate row) - spreads content across the full 320px width
  // instead of clumping everything on the left.
  static const int16_t COL[4] = { 4, 82, 160, 238 };

  // ── HEADER ROW 1: team scores / server / rally count ────────────
  tft.setTextSize(1);
  char h0[10], h1[10], h2[10], h3[10];
  char* p;
  p = appendStr_P(h0, PSTR("A:"));
  if (rSA < 10) *p++ = '0';
  p = appendInt(p, rSA);
  *p = '\0';
  p = appendStr_P(h1, PSTR("Srv:"));
  appendInt(p, rSrv);
  p = appendStr_P(h2, PSTR("B:"));
  if (rSB < 10) *p++ = '0';
  p = appendInt(p, rSB);
  *p = '\0';
  p = appendStr_P(h3, PSTR("R:"));
  appendUInt(p, rallyCount);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(COL[0], 4); tft.print(h0);
  tft.setCursor(COL[1], 4); tft.print(h1);
  tft.setCursor(COL[2], 4); tft.print(h2);
  tft.setCursor(COL[3], 4); tft.print(h3);

  // ── HEADER ROW 2: per-player score, color-matched to each paddle ─
  // mPts[team][slot] tracks points credited while that roster slot
  // (P1/P2) was serving - see resolvePt() in game.cpp - so
  // mPts[0][0]=A1, mPts[0][1]=A2, mPts[1][0]=B1, mPts[1][1]=B2,
  // matching drawPaddle()'s labels one-to-one.
  char s0[8], s1[8], s2[8], s3[8];
  p = appendStr_P(s0, PSTR("A1:")); appendInt(p, mPts[0][0]);
  p = appendStr_P(s1, PSTR("A2:")); appendInt(p, mPts[0][1]);
  p = appendStr_P(s2, PSTR("B1:")); appendInt(p, mPts[1][0]);
  p = appendStr_P(s3, PSTR("B2:")); appendInt(p, mPts[1][1]);
  tft.setTextColor(colA1, ST77XX_BLACK); tft.setCursor(COL[0], 15); tft.print(s0);
  tft.setTextColor(colA2, ST77XX_BLACK); tft.setCursor(COL[1], 15); tft.print(s1);
  tft.setTextColor(colB1, ST77XX_BLACK); tft.setCursor(COL[2], 15); tft.print(s2);
  tft.setTextColor(colB2, ST77XX_BLACK); tft.setCursor(COL[3], 15); tft.print(s3);

  tft.drawFastHLine(0, 26, TFT_W, rgb(60, 60, 60));

  int16_t ibx = CX0 + BASELINE_A  * SX;
  int16_t iby = CY0 + Y_IN_MIN    * SY;
  int16_t ibw = (BASELINE_B - BASELINE_A + 1) * SX;
  int16_t ibh = (Y_IN_MAX   - Y_IN_MIN   + 1) * SY;

  tft.drawRect(CX0, CY0, CWpx, CHpx, rgb(50, 50, 50));

  int16_t clineY = CY0 + 11 * SY - 1;   // 2px centered on the row10/row11 boundary
  uint16_t clineColor = rgb(120, 120, 120);
  tft.fillRect(CX0 + BASELINE_A * SX, clineY, (NVZ_L_START - BASELINE_A) * SX, 2, clineColor);
  tft.fillRect(CX0 + NVZ_R_END  * SX, clineY, (BASELINE_B - NVZ_R_END + 1) * SX, 2, clineColor);

  int16_t netX = CX0 + NET_X * SX - 1;   // 2px centered on the column29/30 boundary
  tft.fillRect(netX, iby, 2, ibh, ST77XX_WHITE);

  tft.drawFastVLine(CX0 + NVZ_L_START * SX, iby, ibh, 0x6DBF);
  tft.drawFastVLine(CX0 + NVZ_R_END   * SX, iby, ibh, 0x6DBF);

  tft.drawRect(ibx, iby, ibw, ibh, ST77XX_WHITE);

  int16_t padH = (PAD_HALF * 2 + 1) * SY;

  // Paddle "a" is always driven by a team's P1, paddle "b" by P2,
  // regardless of the swap flags (those only affect Y/serve side).
  int8_t a1i = (selA >= 0) ? T[selA].p1 : -1;
  int8_t a2i = (selA >= 0) ? T[selA].p2 : -1;
  int8_t b1i = (selB >= 0) ? T[selB].p1 : -1;
  int8_t b2i = (selB >= 0) ? T[selB].p2 : -1;
  const char* nameA1 = (a1i >= 0 && P[a1i].active) ? P[a1i].name : "A1";
  const char* nameA2 = (a2i >= 0 && P[a2i].active) ? P[a2i].name : "A2";
  const char* nameB1 = (b1i >= 0 && P[b1i].active) ? P[b1i].name : "B1";
  const char* nameB2 = (b2i >= 0 && P[b2i].active) ? P[b2i].name : "B2";

  auto drawPaddle = [&](int8_t cx, int8_t centerY, uint16_t color, const char* label) {
    int16_t px = CX0 + cx      * SX;
    int16_t py = CY0 + (centerY - PAD_HALF) * SY;
    tft.fillRect(px, py, SX, padH, color);
    tft.drawFastHLine(px, py + SY,     SX, ST77XX_WHITE);
    tft.drawFastHLine(px, py + SY * 2, SX, ST77XX_WHITE);

    // Name tag color-matched to the paddle, so name/color/position
    // read as one unit at a glance. Flips below the paddle if there's
    // no room above (near the top edge of the court).
    tft.setTextSize(1);
    tft.setTextColor(color, ST77XX_BLACK);
    int16_t ly = py - 9;
    if (ly < 26) ly = py + padH + 1;
    tft.setCursor(px - 2, ly);
    tft.print(label);
  };

  drawPaddle(p1aX, p1aY, colA1, nameA1);
  drawPaddle(p1bX, p1bY, colA2, nameA2);
  drawPaddle(p2aX, p2aY, colB1, nameB1);
  drawPaddle(p2bX, p2bY, colB2, nameB2);

  char cs = ballColorState();
  uint16_t ballColor;
  switch (cs) {
    case 'G': ballColor = ST77XX_GREEN;        break;
    case 'g': ballColor = rgb(150, 255, 150);  break;
    case 'W': ballColor = ST77XX_WHITE;        break;
    case 'r': ballColor = rgb(255, 150, 150);  break;
    default:  ballColor = ST77XX_RED;          break;
  }
  tft.fillRect(CX0 + bX * SX - 2, CY0 + bY * SY - 3, 4, 6, ballColor);

  // ── FOOTER ROW 1: rally phase + ball position, spread across width
  int16_t fy = CY0 + CHpx + 6;
  tft.drawFastHLine(0, fy - 2, TFT_W, rgb(60, 60, 60));
  const __FlashStringHelper* ph;
  if      (rPhase == RP_SERVE)        ph = F("SERVE");
  else if (rPhase == RP_FIRST_BOUNCE) ph = F("BOUNCE");
  else                                ph = F("FREE");
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setCursor(COL[0], fy);
  tft.print(ph);
  char ballBuf[20];
  p = appendStr_P(ballBuf, PSTR("Ball("));
  p = appendInt(p, bX);
  *p++ = ',';
  p = appendInt(p, bY);
  *p++ = ',';
  p = appendInt(p, (int)bZ);
  *p++ = ')';
  *p = '\0';
  tft.setCursor(COL[1], fy);
  tft.print(ballBuf);

  // ── FOOTER ROW 2: raw paddle coordinates, one per column ─────────
  char c0[14], c1[14], c2[14], c3[14];
  fmtCoord(c0, PSTR("A1"), p1aX, p1aY);
  fmtCoord(c1, PSTR("A2"), p1bX, p1bY);
  fmtCoord(c2, PSTR("B1"), p2aX, p2aY);
  fmtCoord(c3, PSTR("B2"), p2bX, p2bY);
  tft.setCursor(COL[0], fy + 10); tft.print(c0);
  tft.setCursor(COL[1], fy + 10); tft.print(c1);
  tft.setCursor(COL[2], fy + 10); tft.print(c2);
  tft.setCursor(COL[3], fy + 10); tft.print(c3);

  tft.endWrite();
}

// ── GENERIC MENU LIST ────────────────────────────────────────────
void tftDrawMenu(const char* title, const char** items, int8_t count, int8_t selected, const __FlashStringHelper* footerL, const __FlashStringHelper* footerR) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(4, 4);
  tft.print(title);
  tft.drawFastHLine(0, 24, TFT_W, rgb(60, 60, 60));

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

  tft.drawFastHLine(0, footerY - 2, TFT_W, rgb(60, 60, 60));
  printFooterLR(footerY + 4, footerL, footerR);
}

// ── GENERIC DETAIL / INFO SCREEN ──────────────────────────────────
void tftDrawDetail(const char* title, const char** lines, int8_t count, const __FlashStringHelper* footerL, const __FlashStringHelper* footerR) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setCursor(4, 4);
  tft.print(title);
  tft.drawFastHLine(0, 24, TFT_W, rgb(60, 60, 60));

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

  tft.drawFastHLine(0, footerY - 2, TFT_W, rgb(60, 60, 60));
  printFooterLR(footerY + 4, footerL, footerR);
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
  printFooterLR(170, F("Char"), F("Pick"));
  printFooterLR(182, F("*Back"),   F("*Done"));
}

// ── AUDIO ──────────────────────────────────────────────────────
void audio(uint8_t track) {
  if (track) {
    dfPlayer.play(track);
    delay(100);   // give the DFPlayer time to register the command
  }
}

// ── DFPlayer Mini ─────────────────────────────────────────────
SoftwareSerial dfSerial(4, 5);
DFPlayerMini_Fast dfPlayer;

void dfInit() {
  pinMode(PIN_595_LATCH, OUTPUT);
  digitalWrite(PIN_595_LATCH, LOW);
  mcpInit();

  dfSerial.begin(9600);
  delay(1000);   // let the DFPlayer Mini finish its own boot/SD-mount before we talk to it
  dfPlayer.begin(dfSerial, /*ackFeedback=*/true);
  dfPlayer.volume(20);
  delay(100);    // small settle time after volume command before the next play()
}

// ── 7-SEG SEGMENT TABLE ──────────────────────────────────────────
// Bit0=a Bit1=b Bit2=c Bit3=d Bit4=e Bit5=f Bit6=g Bit7=dp(unused)
// Common cathode, segment ON when its 595 output is HIGH.
static const uint8_t SEG_MAP[10] PROGMEM = {
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111  // 9
};

// ── 74HC595 x5 (real shiftOut) ───────────────────────────────────
// Chain order: chip1 closest to Arduino DS, chip5 furthest.
// chip1->digit1 (Team A tens), chip2->digit2 (Team A ones),
// chip3->digit3 (server), chip4->digit4 (Team B tens),
// chip5->digit5 (Team B ones).
// Because of how cascading shift registers work, the LAST byte
// shiftOut() sends ends up in the FIRST chip in the chain - so we
// send chip5's byte first and chip1's byte last.
void pScore() {
  uint8_t aTens = rSA / 10, aOnes = rSA % 10;
  uint8_t bTens = rSB / 10, bOnes = rSB % 10;
  uint8_t srvDigit = rSrv;   // only ever 1 or 2, fits a single digit fine

  uint8_t d1 = pgm_read_byte(&SEG_MAP[aTens]);
  uint8_t d2 = pgm_read_byte(&SEG_MAP[aOnes]);
  uint8_t d3 = pgm_read_byte(&SEG_MAP[srvDigit]);
  uint8_t d4 = pgm_read_byte(&SEG_MAP[bTens]);
  uint8_t d5 = pgm_read_byte(&SEG_MAP[bOnes]);

  digitalWrite(PIN_595_LATCH, LOW);
  shiftOut(MOSI, SCK, MSBFIRST, d5);
  shiftOut(MOSI, SCK, MSBFIRST, d4);
  shiftOut(MOSI, SCK, MSBFIRST, d3);
  shiftOut(MOSI, SCK, MSBFIRST, d2);
  shiftOut(MOSI, SCK, MSBFIRST, d1);
  digitalWrite(PIN_595_LATCH, HIGH);

  DBG(
    char* dp;
    char buf[16];
    dp = appendStr_P(buf, PSTR("[7SEG] "));
    dp = appendInt(dp, rSA);
    dp = appendStr_P(dp, PSTR("|S:"));
    dp = appendInt(dp, rSrv);
    dp = appendStr_P(dp, PSTR("|"));
    appendInt(dp, rSB);
    Serial.println(buf);
  )
}

// ── MCP23017 (real I2C register writes) ──────────────────────────
static void mcpWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MCP23017_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

void mcpInit() {
  Wire.begin();
  // GPA4/5/6 = outputs (0 in IODIR), all other GPA/GPB bits left as
  // inputs (1) since Point/Side-out buttons aren't implemented yet
  // and GPB0-7/GPA7 are reserved for future use.
  mcpWrite(MCP_IODIRA, 0b10001111);
  mcpWrite(MCP_OLATA, 0x00);   // all 3 LEDs off at boot
}

void pFlags() {
  uint8_t val = 0;
  if (fZ)  val |= (1 << LED_BIT_ZERO);
  if (fOV) val |= (1 << LED_BIT_OVERFLOW);
  if (fN)  val |= (1 << LED_BIT_NEG);
  mcpWrite(MCP_OLATA, val);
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