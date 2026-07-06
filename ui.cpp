#include "ui.h"
#include "globals.h"
#include "helpers.h"
#include "hardware.h"
#include "game.h"

#ifndef FPSTR
#define FPSTR(pstr_pointer) (reinterpret_cast<const __FlashStringHelper *>(pstr_pointer))
#endif

// ── SHARED ROW BUFFER ──────────────────────────────────────────
static char        rowbuf[MAX_PLAYERS + 1][22];
static const char* rowitems[MAX_PLAYERS + 1];

static char titlebuf[22];
static const char* FT(const __FlashStringHelper* f) {
  strncpy_P(titlebuf, (PGM_P)f, sizeof(titlebuf) - 1);
  titlebuf[sizeof(titlebuf) - 1] = '\0';
  return titlebuf;
}

static void loadFlashItems(const char* const table[], int8_t n) {
  for (int8_t i = 0; i < n; i++) {
    strcpy_P(rowbuf[i], (PGM_P)pgm_read_ptr(&table[i]));
    rowitems[i] = rowbuf[i];
  }
}

// ── PROGMEM STRING TABLES ────────────────────────────────────────
static const char MI0[] PROGMEM = "Start Match";
static const char MI1[] PROGMEM = "Teams";
static const char MI2[] PROGMEM = "Leaderboard";
static const char MI3[] PROGMEM = "Match History";
static const char* const MENU_ITEMS[] PROGMEM = { MI0, MI1, MI2, MI3 };

static const char DI0[] PROGMEM = "E Team Name";
static const char DI1[] PROGMEM = "E P1 Name";
static const char DI2[] PROGMEM = "E P2 Name";
static const char DI3[] PROGMEM = "D Team";
static const char DI4[] PROGMEM = "E P1 Hit Types";
static const char DI5[] PROGMEM = "E P2 Hit Types";
static const char* const DETAIL_ITEMS[] PROGMEM = { DI0, DI1, DI2, DI3, DI4, DI5 };

static const char HTN0[] PROGMEM = "NORMAL";
static const char HTN1[] PROGMEM = "SMASH";
static const char HTN2[] PROGMEM = "LOB";
static const char* const HITTYPE_NAMES[] PROGMEM = { HTN0, HTN1, HTN2 };

static const char CONFIRM_ITEM[] PROGMEM = "Confirm";
static const char NO_RECORDS[]   PROGMEM = "None";

// ── DEDUPED FOOTER/LABEL STRINGS ─────────────────────────────────
static const char S_SCROLL_NEXT_BACK[] PROGMEM = "Next *Back"; // pTeams, pDetail, pPick
static const char S_SCROLL_SWAP_BACK[] PROGMEM = "Swap *Back"; // pLBT, pLBP
static const char S_SCROLL_NEXT[]      PROGMEM = "Next";          // pMenu, pHitType
static const char S_SELECT_OK[]        PROGMEM = "OK";            // pMenu, pTeams, pDetail, pPick
static const char S_HOLD_BACK[]        PROGMEM = "*Back";            // pHist (empty), pHistDet
static const char S_EMPTY[]            PROGMEM = "";                     // pLBT, pLBP, pHist (empty), pHistDet

void pMenu() {
  loadFlashItems(MENU_ITEMS, 4);
  tftDrawMenu(FT(F("PICKLEBALL")), rowitems, 4, cur, FPSTR(S_SCROLL_NEXT), FPSTR(S_SELECT_OK));
}

void pTeams() {
  int8_t tc = teamCount();
  for (int8_t n = 0; n < tc; n++) {
    int8_t ti = nthTeam(n);
    char* p = appendPadStr(rowbuf[n], T[ti].name, 10);
    p = appendStr_P(p, PSTR(" W:"));
    p = appendInt(p, T[ti].wins);
    p = appendStr_P(p, PSTR(" L:"));
    appendInt(p, T[ti].losses);
    rowitems[n] = rowbuf[n];
  }
  int8_t count = tc;
  if (tc < MAX_TEAMS) {
    strcpy_P(rowbuf[tc], PSTR("[+ Add New Team]"));
    rowitems[tc] = rowbuf[tc];
    count = tc + 1;
  }
  tftDrawMenu(FT(F("TEAMS")), rowitems, count, cur, FPSTR(S_SCROLL_NEXT_BACK), FPSTR(S_SELECT_OK));
}

void pDetail(int8_t ti) {
  char* p = appendStr(titlebuf, T[ti].name);
  p = appendStr_P(p, PSTR("  W:"));
  p = appendInt(p, T[ti].wins);
  p = appendStr_P(p, PSTR(" L:"));
  appendInt(p, T[ti].losses);
  loadFlashItems(DETAIL_ITEMS, 6);
  tftDrawMenu(titlebuf, rowitems, 6, cur, FPSTR(S_SCROLL_NEXT_BACK), FPSTR(S_SELECT_OK));
}

void pPick() {
  const char* title = (st == ST_SET_A) ? FT(F("SEL A")) : FT(F("SEL B"));
  int8_t tc = teamCount();
  for (int8_t n = 0; n < tc; n++) rowitems[n] = T[nthTeam(n)].name;
  tftDrawMenu(title, rowitems, tc, cur, FPSTR(S_SCROLL_NEXT_BACK), FPSTR(S_SELECT_OK));
}

void pHitType() {
  char n0[7], n1[7], n2[7];
  strcpy_P(n0, (PGM_P)pgm_read_ptr(&HITTYPE_NAMES[0]));
  strcpy_P(n1, (PGM_P)pgm_read_ptr(&HITTYPE_NAMES[1]));
  strcpy_P(n2, (PGM_P)pgm_read_ptr(&HITTYPE_NAMES[2]));
  const char* names3[3] = { n0, n1, n2 };

  char* p;
  p = appendStr_P(rowbuf[0], PSTR("Top: ")); appendStr(p, names3[P[htPlayer].hitType[0]]);
  p = appendStr_P(rowbuf[1], PSTR("Mid: ")); appendStr(p, names3[P[htPlayer].hitType[1]]);
  p = appendStr_P(rowbuf[2], PSTR("Bot: ")); appendStr(p, names3[P[htPlayer].hitType[2]]);
  rowitems[0] = rowbuf[0]; rowitems[1] = rowbuf[1]; rowitems[2] = rowbuf[2];
  strcpy_P(rowbuf[3], CONFIRM_ITEM);
  rowitems[3] = rowbuf[3];

  tftDrawMenu(P[htPlayer].name, rowitems, 4, htCur, FPSTR(S_SCROLL_NEXT), F("Cycle/OK"));
}

void pGame() {
  tftDrawGame();
}

void pLBT() {
  tftLoading(F("Sorting"));
  int8_t ord[MAX_TEAMS]; int8_t n = 0;
  for (int i = 0; i < MAX_TEAMS; i++) if (T[i].active) ord[n++] = i;
  for (int a = 0; a < n-1; a++)
    for (int b = 0; b < n-a-1; b++)
      if (T[ord[b]].wins < T[ord[b+1]].wins) { int8_t t=ord[b]; ord[b]=ord[b+1]; ord[b+1]=t; }
  delay(150);
  strcpy_P(rowbuf[0], PSTR("Name       W   L"));
  rowitems[0] = rowbuf[0];
  for (int i = 0; i < n; i++) {
    int8_t ti = ord[i];
    char* p = appendPadStr(rowbuf[i+1], T[ti].name, 10);
    p = appendStr_P(p, PSTR(" W:"));
    p = appendInt(p, T[ti].wins);
    p = appendStr_P(p, PSTR(" L:"));
    appendInt(p, T[ti].losses);
    rowitems[i+1] = rowbuf[i+1];
  }
  tftDrawMenu(FT(F("TEAM")), rowitems, n + 1, -1, FPSTR(S_SCROLL_SWAP_BACK), FPSTR(S_EMPTY));
}

void pLBP() {
  tftLoading(F("Sorting..."));
  int8_t ord[MAX_PLAYERS]; int8_t n = 0;
  for (int i = 0; i < MAX_PLAYERS; i++) if (P[i].active) ord[n++] = i;
  for (int a = 0; a < n-1; a++)
    for (int b = 0; b < n-a-1; b++)
      if (P[ord[b]].careerPts < P[ord[b+1]].careerPts) { int8_t t=ord[b]; ord[b]=ord[b+1]; ord[b+1]=t; }
  delay(150);
  strcpy_P(rowbuf[0], PSTR("Name      PTS/AVG/HI"));
  rowitems[0] = rowbuf[0];
  for (int i = 0; i < n; i++) {
    int8_t pi = ord[i];
    uint8_t avg = P[pi].played > 0 ? (uint8_t)(P[pi].careerPts / P[pi].played) : 0;
    char* p = appendPadStr(rowbuf[i+1], P[pi].name, 9);
    p = appendStr_P(p, PSTR(" "));
    p = appendIntPadR(p, P[pi].careerPts, 3);
    p = appendStr_P(p, PSTR("/"));
    p = appendIntPadR(p, avg, 2);
    p = appendStr_P(p, PSTR("/"));
    appendIntPadR(p, P[pi].highScore, 2);
    rowitems[i+1] = rowbuf[i+1];
  }
  tftDrawMenu(FT(F("PLAYER")), rowitems, n + 1, -1, FPSTR(S_SCROLL_SWAP_BACK), FPSTR(S_EMPTY));
}

void pHist() {
  if (histCnt == 0) {
    strcpy_P(rowbuf[0], NO_RECORDS);
    rowitems[0] = rowbuf[0];
    tftDrawMenu(FT(F("MATCH HIS")), rowitems, 1, -1, FPSTR(S_HOLD_BACK), FPSTR(S_EMPTY));
    return;
  }
  for (int8_t i = 0; i < (int8_t)histCnt; i++) {
    int8_t idx = (int8_t)((histHead - 1 - i + MAX_HIST * 2) % MAX_HIST);
    char* p = appendStr_P(rowbuf[i], PSTR("#"));
    p = appendUIntPadL(p, H[idx].matchNum, 3);
    p = appendStr_P(p, PSTR(" "));
    p = appendStr(p, H[idx].tA);
    p = appendStr_P(p, PSTR(" "));
    p = appendInt(p, H[idx].sA);
    p = appendStr_P(p, PSTR("-"));
    p = appendInt(p, H[idx].sB);
    p = appendStr_P(p, PSTR(" "));
    appendStr(p, H[idx].tB);
    rowitems[i] = rowbuf[i];
  }
  tftDrawMenu(FT(F("MATCH HIS")), rowitems, histCnt, cur, FPSTR(S_SCROLL_NEXT_BACK), F("Detail"));
}

void pHistDet(int8_t idx) {
  char* p;
  p = appendStr_P(rowbuf[0], PSTR("Match #"));
  appendUInt(p, H[idx].matchNum);

  p = appendStr(rowbuf[1], H[idx].tA);
  p = appendStr_P(p, PSTR(" vs "));
  appendStr(p, H[idx].tB);

  p = appendStr_P(rowbuf[2], PSTR("Score: "));
  p = appendInt(p, H[idx].sA);
  p = appendStr_P(p, PSTR(" - "));
  appendInt(p, H[idx].sB);

  p = appendStr_P(rowbuf[3], PSTR("Rallies: "));
  appendUInt(p, H[idx].rallyCnt);

  p = appendStr_P(rowbuf[4], PSTR("Winner: "));
  appendStr(p, H[idx].aWon ? H[idx].tA : H[idx].tB);

  rowitems[0]=rowbuf[0]; rowitems[1]=rowbuf[1]; rowitems[2]=rowbuf[2]; rowitems[3]=rowbuf[3]; rowitems[4]=rowbuf[4];
  tftDrawDetail(FT(F("MATCH DETAIL")), rowitems, 5, FPSTR(S_HOLD_BACK), FPSTR(S_EMPTY));
}

void pWin(uint8_t wt) {
  int8_t wti = (wt == 0) ? selA : selB;
  pScore();
  char* p = appendStr_P(rowbuf[0], PSTR("Winner: "));
  appendStr(p, T[wti].name);

  p = appendStr(rowbuf[1], T[selA].name);
  p = appendStr_P(p, PSTR(" "));
  p = appendInt(p, rSA);
  p = appendStr_P(p, PSTR(" - "));
  p = appendInt(p, rSB);
  p = appendStr_P(p, PSTR(" "));
  appendStr(p, T[selB].name);

  rowitems[0]=rowbuf[0]; rowitems[1]=rowbuf[1];
  tftDrawDetail(FT(F("MATCH OVER")), rowitems, 2, F("*Menu"), F("Menu"));
}