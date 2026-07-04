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

static const char DI0[] PROGMEM = "Edit Team Name";
static const char DI1[] PROGMEM = "Edit P1 Name";
static const char DI2[] PROGMEM = "Edit P2 Name";
static const char DI3[] PROGMEM = "Reassign P1";
static const char DI4[] PROGMEM = "Reassign P2";
static const char DI5[] PROGMEM = "Delete Team";
static const char DI6[] PROGMEM = "Edit P1 Hit Types";
static const char DI7[] PROGMEM = "Edit P2 Hit Types";
static const char* const DETAIL_ITEMS[] PROGMEM = { DI0, DI1, DI2, DI3, DI4, DI5, DI6, DI7 };

static const char HTN0[] PROGMEM = "NORMAL";
static const char HTN1[] PROGMEM = "SMASH";
static const char HTN2[] PROGMEM = "LOB";
static const char* const HITTYPE_NAMES[] PROGMEM = { HTN0, HTN1, HTN2 };

static const char CONFIRM_ITEM[] PROGMEM = "[Confirm]";
static const char NO_RECORDS[]   PROGMEM = "No records yet";

// ── DEDUPED FOOTER/LABEL STRINGS ─────────────────────────────────
static const char S_SCROLL_NEXT_BACK[] PROGMEM = "Scroll=Next Hold=Back"; // pTeams, pDetail, pPick
static const char S_SCROLL_SWAP_BACK[] PROGMEM = "Scroll=Swap Hold=Back"; // pLBT, pLBP
static const char S_SCROLL_NEXT[]      PROGMEM = "Scroll=Next";          // pMenu, pHitType
static const char S_SELECT_OK[]        PROGMEM = "Select=OK";            // pMenu, pTeams, pDetail, pPick
static const char S_HOLD_BACK[]        PROGMEM = "Hold=Back";            // pHist (empty), pHistDet
static const char S_EMPTY[]            PROGMEM = "";                     // pLBT, pLBP, pHist (empty), pHistDet

void pMenu() {
  loadFlashItems(MENU_ITEMS, 4);
  tftDrawMenu(FT(F("PICKLEBALL")), rowitems, 4, cur, FPSTR(S_SCROLL_NEXT), FPSTR(S_SELECT_OK));
}

void pTeams() {
  int8_t tc = teamCount();
  for (int8_t n = 0; n < tc; n++) {
    int8_t ti = nthTeam(n);
    snprintf_P(rowbuf[n], sizeof(rowbuf[n]), PSTR("%-10s W:%d L:%d"), T[ti].name, T[ti].wins, T[ti].losses);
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
  int8_t p1i = T[ti].p1, p2i = T[ti].p2;
  snprintf_P(titlebuf, sizeof(titlebuf), PSTR("%s  W:%d L:%d"), T[ti].name, T[ti].wins, T[ti].losses);
  loadFlashItems(DETAIL_ITEMS, 8);
  tftDrawMenu(titlebuf, rowitems, 8, cur, FPSTR(S_SCROLL_NEXT_BACK), FPSTR(S_SELECT_OK));
}

void pPick(bool reassign) {
  const char* title;
  if (reassign)         title = FT(F("REASSIGN TO"));
  else if (selA < 0)    title = FT(F("SELECT TEAM A"));
  else                  title = FT(F("SELECT TEAM B"));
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

  snprintf_P(rowbuf[0], sizeof(rowbuf[0]), PSTR("Top: %s"), names3[P[htPlayer].hitType[0]]);
  snprintf_P(rowbuf[1], sizeof(rowbuf[1]), PSTR("Mid: %s"), names3[P[htPlayer].hitType[1]]);
  snprintf_P(rowbuf[2], sizeof(rowbuf[2]), PSTR("Bot: %s"), names3[P[htPlayer].hitType[2]]);
  rowitems[0] = rowbuf[0]; rowitems[1] = rowbuf[1]; rowitems[2] = rowbuf[2];
  strcpy_P(rowbuf[3], CONFIRM_ITEM);
  rowitems[3] = rowbuf[3];

  tftDrawMenu(P[htPlayer].name, rowitems, 4, htCur, FPSTR(S_SCROLL_NEXT), F("Select=Cycle/OK"));
}

void pGame() {
  tftDrawGame();
}

void pLBT() {
  tftLoading(F("Sorting..."));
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
    snprintf_P(rowbuf[i+1], sizeof(rowbuf[i+1]), PSTR("%-10s W:%d L:%d"), T[ti].name, T[ti].wins, T[ti].losses);
    rowitems[i+1] = rowbuf[i+1];
  }
  tftDrawMenu(FT(F("TEAM LEADERS")), rowitems, n + 1, -1, FPSTR(S_SCROLL_SWAP_BACK), FPSTR(S_EMPTY));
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
    snprintf_P(rowbuf[i+1], sizeof(rowbuf[i+1]), PSTR("%-9s %3d/%2d/%2d"), P[pi].name, P[pi].careerPts, avg, P[pi].highScore);
    rowitems[i+1] = rowbuf[i+1];
  }
  tftDrawMenu(FT(F("PLAYER LEADERS")), rowitems, n + 1, -1, FPSTR(S_SCROLL_SWAP_BACK), FPSTR(S_EMPTY));
}

void pHist() {
  if (histCnt == 0) {
    strcpy_P(rowbuf[0], NO_RECORDS);
    rowitems[0] = rowbuf[0];
    tftDrawMenu(FT(F("MATCH HISTORY")), rowitems, 1, -1, FPSTR(S_HOLD_BACK), FPSTR(S_EMPTY));
    return;
  }
  for (int8_t i = 0; i < (int8_t)histCnt; i++) {
    int8_t idx = (int8_t)((histHead - 1 - i + MAX_HIST * 2) % MAX_HIST);
    snprintf_P(rowbuf[i], sizeof(rowbuf[i]), PSTR("#%-3u %s %d-%d %s"),
               H[idx].matchNum, H[idx].tA, H[idx].sA, H[idx].sB, H[idx].tB);
    rowitems[i] = rowbuf[i];
  }
  tftDrawMenu(FT(F("MATCH HISTORY")), rowitems, histCnt, cur, FPSTR(S_SCROLL_NEXT_BACK), F("Select=Detail"));
}

void pHistDet(int8_t idx) {
  snprintf_P(rowbuf[0], sizeof(rowbuf[0]), PSTR("Match #%u"), H[idx].matchNum);
  snprintf_P(rowbuf[1], sizeof(rowbuf[1]), PSTR("%s vs %s"), H[idx].tA, H[idx].tB);
  snprintf_P(rowbuf[2], sizeof(rowbuf[2]), PSTR("Score: %d - %d"), H[idx].sA, H[idx].sB);
  snprintf_P(rowbuf[3], sizeof(rowbuf[3]), PSTR("Rallies: %u"), H[idx].rallyCnt);
  snprintf_P(rowbuf[4], sizeof(rowbuf[4]), PSTR("Winner: %s"), H[idx].aWon ? H[idx].tA : H[idx].tB);
  rowitems[0]=rowbuf[0]; rowitems[1]=rowbuf[1]; rowitems[2]=rowbuf[2]; rowitems[3]=rowbuf[3]; rowitems[4]=rowbuf[4];
  tftDrawDetail(FT(F("MATCH DETAIL")), rowitems, 5, FPSTR(S_HOLD_BACK), FPSTR(S_EMPTY));
}

void pWin(uint8_t wt) {
  int8_t wti = (wt == 0) ? selA : selB;
  pScore();
  snprintf_P(rowbuf[0], sizeof(rowbuf[0]), PSTR("Winner: %s"), T[wti].name);
  snprintf_P(rowbuf[1], sizeof(rowbuf[1]), PSTR("%s %d - %d %s"), T[selA].name, rSA, rSB, T[selB].name);
  rowitems[0]=rowbuf[0]; rowitems[1]=rowbuf[1];
  tftDrawDetail(FT(F("MATCH OVER")), rowitems, 2, F("Hold=Menu"), F("Select=Menu"));
}