#include "ui.h"
#include "globals.h"
#include "helpers.h"
#include "hardware.h"
#include "game.h"

// ── DEBUG LOGGING ──────────────────────────────────────────────
// Flip to 1 while developing to get the "[LOG] ..." Serial trace back.
// At 0 the print calls AND their format strings are compiled out,
// which is what buys back flash for the real build.
#ifndef DEBUG
#define DEBUG 0
#endif
#if DEBUG
  #define DBG(x) x
#else
  #define DBG(x)
#endif

// ── SHARED ROW BUFFER ──────────────────────────────────────────
// Only one screen is ever drawn at a time, so every p*() function
// below reuses this same scratch space instead of declaring its own.
static char        rowbuf[MAX_PLAYERS][22];
static const char* rowitems[MAX_PLAYERS];

// Scratch for pulling a literal title out of flash right before handing
// it to tftDrawMenu/tftDrawDetail (title stays a plain RAM const char*
// since it's sometimes built at runtime, e.g. team name + W/L).
static char titlebuf[22];
static const char* FT(const __FlashStringHelper* f) {
  strncpy_P(titlebuf, (PGM_P)f, sizeof(titlebuf) - 1);
  titlebuf[sizeof(titlebuf) - 1] = '\0';
  return titlebuf;
}

// Copies a PROGMEM table of PROGMEM strings into rowbuf/rowitems.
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

void pMenu() {
  DBG(Serial.println(F("[LOG] -> Main Menu")));
  loadFlashItems(MENU_ITEMS, 4);
  tftDrawMenu(FT(F("PICKLEBALL")), rowitems, 4, cur, F("W/S=Nav E=Select"));
}

void pTeams() {
  DBG(Serial.println(F("[LOG] -> Teams list")));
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
  tftDrawMenu(FT(F("TEAMS")), rowitems, count, cur, F("E=Select B=Back"));
}

void pDetail(int8_t ti) {
  DBG(Serial.print(F("[LOG] -> Team detail: ")));
  DBG(Serial.println(T[ti].name));
  int8_t p1i = T[ti].p1, p2i = T[ti].p2;
  snprintf_P(titlebuf, sizeof(titlebuf), PSTR("%s  W:%d L:%d"), T[ti].name, T[ti].wins, T[ti].losses);
  loadFlashItems(DETAIL_ITEMS, 8);
  tftDrawMenu(titlebuf, rowitems, 8, cur, F("E=Select B=Back"));
  DBG(Serial.print(F("[LOG] P1=")));
  DBG(Serial.print(p1i>=0&&P[p1i].active ? P[p1i].name : "---"));
  DBG(Serial.print(F(" P2=")));
  DBG(Serial.println(p2i>=0&&P[p2i].active ? P[p2i].name : "---"));
}

void pPick(bool reassign) {
  const char* title;
  if (reassign)         title = FT(F("REASSIGN TO"));
  else if (selA < 0)    title = FT(F("SELECT TEAM A"));
  else                  title = FT(F("SELECT TEAM B"));
  DBG(Serial.print(F("[LOG] -> Pick screen: ")));
  DBG(Serial.println(title));
  int8_t tc = teamCount();
  for (int8_t n = 0; n < tc; n++) rowitems[n] = T[nthTeam(n)].name;
  tftDrawMenu(title, rowitems, tc, cur, F("E=Select B=Back"));
}

void pHitType() {
  DBG(Serial.print(F("[LOG] -> Hit types: ")));
  DBG(Serial.println(P[htPlayer].name));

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

  tftDrawMenu(P[htPlayer].name, rowitems, 4, htCur, F("E=Cycle/Confirm"));
}

void pGame() {
  DBG(Serial.print(F("[LOG] Ball x=")));
  DBG(Serial.print(bX));
  DBG(Serial.print(F(" y=")));
  DBG(Serial.print(bY));
  DBG(Serial.print(F(" z=")));
  DBG(Serial.print((int)bZ));
  DBG(Serial.print(F(" state=")));
  DBG(Serial.print(ballColorState()));
  DBG(Serial.print(F(" phase=")));
  DBG(Serial.println(rPhase == RP_SERVE ? F("SERVE") : rPhase == RP_FIRST_BOUNCE ? F("MUST_BOUNCE") : F("FREE")));
  tftDrawGame();
}

void pLBT() {
  DBG(Serial.println(F("[LOG] -> Team leaderboard")));
  tftLoading(F("Sorting..."));
  int8_t ord[MAX_TEAMS]; int8_t n = 0;
  for (int i = 0; i < MAX_TEAMS; i++) if (T[i].active) ord[n++] = i;
  for (int a = 0; a < n-1; a++)
    for (int b = 0; b < n-a-1; b++)
      if (T[ord[b]].wins < T[ord[b+1]].wins) { int8_t t=ord[b]; ord[b]=ord[b+1]; ord[b+1]=t; }
  delay(150);
  for (int i = 0; i < n; i++) {
    int8_t ti = ord[i];
    snprintf_P(rowbuf[i], sizeof(rowbuf[i]), PSTR("%-10s W:%d L:%d"), T[ti].name, T[ti].wins, T[ti].losses);
    rowitems[i] = rowbuf[i];
  }
  tftDrawMenu(FT(F("TEAM LEADERS")), rowitems, n, -1, F("S=Players B=Back"));
}

void pLBP() {
  DBG(Serial.println(F("[LOG] -> Player leaderboard")));
  tftLoading(F("Sorting..."));
  int8_t ord[MAX_PLAYERS]; int8_t n = 0;
  for (int i = 0; i < MAX_PLAYERS; i++) if (P[i].active) ord[n++] = i;
  for (int a = 0; a < n-1; a++)
    for (int b = 0; b < n-a-1; b++)
      if (P[ord[b]].careerPts < P[ord[b+1]].careerPts) { int8_t t=ord[b]; ord[b]=ord[b+1]; ord[b+1]=t; }
  delay(150);
  for (int i = 0; i < n; i++) {
    int8_t pi = ord[i];
    uint8_t avg = P[pi].played > 0 ? (uint8_t)(P[pi].careerPts / P[pi].played) : 0;
    snprintf_P(rowbuf[i], sizeof(rowbuf[i]), PSTR("%-9s %3d/%2d/%2d"), P[pi].name, P[pi].careerPts, avg, P[pi].highScore);
    rowitems[i] = rowbuf[i];
  }
  tftDrawMenu(FT(F("PLAYER LEADERS")), rowitems, n, -1, F("W=Teams B=Back"));
}

void pHist() {
  DBG(Serial.println(F("[LOG] -> Match history")));
  if (histCnt == 0) {
    strcpy_P(rowbuf[0], NO_RECORDS);
    rowitems[0] = rowbuf[0];
    tftDrawMenu(FT(F("MATCH HISTORY")), rowitems, 1, -1, F("B=Back"));
    return;
  }
  for (int8_t i = 0; i < (int8_t)histCnt; i++) {
    int8_t idx = (int8_t)((histHead - histCnt + i + MAX_HIST) % MAX_HIST);
    snprintf_P(rowbuf[i], sizeof(rowbuf[i]), PSTR("%s %d-%d %s"), H[idx].tA, H[idx].sA, H[idx].sB, H[idx].tB);
    rowitems[i] = rowbuf[i];
  }
  tftDrawMenu(FT(F("MATCH HISTORY")), rowitems, histCnt, cur, F("E=Detail B=Back"));
}

void pHistDet(int8_t idx) {
  DBG(Serial.print(F("[LOG] -> Match detail #")));
  DBG(Serial.println(idx));
  snprintf_P(rowbuf[0], sizeof(rowbuf[0]), PSTR("%s vs %s"), H[idx].tA, H[idx].tB);
  snprintf_P(rowbuf[1], sizeof(rowbuf[1]), PSTR("Score: %d - %d"), H[idx].sA, H[idx].sB);
  snprintf_P(rowbuf[2], sizeof(rowbuf[2]), PSTR("Rallies: %u"), H[idx].rallyCnt);
  snprintf_P(rowbuf[3], sizeof(rowbuf[3]), PSTR("Winner: %s"), H[idx].aWon ? H[idx].tA : H[idx].tB);
  rowitems[0]=rowbuf[0]; rowitems[1]=rowbuf[1]; rowitems[2]=rowbuf[2]; rowitems[3]=rowbuf[3];
  tftDrawDetail(FT(F("MATCH DETAIL")), rowitems, 4, F("B=Back"));
}

void pWin(uint8_t wt) {
  int8_t wti = (wt == 0) ? selA : selB;
  DBG(Serial.print(F("[LOG] Match over. Winner: ")));
  DBG(Serial.println(T[wti].name));
  pScore();
  snprintf_P(rowbuf[0], sizeof(rowbuf[0]), PSTR("Winner: %s"), T[wti].name);
  snprintf_P(rowbuf[1], sizeof(rowbuf[1]), PSTR("%s %d - %d %s"), T[selA].name, rSA, rSB, T[selB].name);
  rowitems[0]=rowbuf[0]; rowitems[1]=rowbuf[1];
  tftDrawDetail(FT(F("MATCH OVER")), rowitems, 2, F("E or B = Menu"));
}