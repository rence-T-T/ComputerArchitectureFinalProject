#include "ui.h"
#include "globals.h"
#include "helpers.h"
#include "hardware.h"
#include "game.h"

// ── SHARED ROW BUFFER ──────────────────────────────────────────
// Only one screen is ever drawn at a time, so every p*() function
// below reuses this same scratch space instead of declaring its own.
// Sized to the largest list we ever render (MAX_PLAYERS rows).
static char        rowbuf[MAX_PLAYERS][22];
static const char* rowitems[MAX_PLAYERS];

void pMenu() {
  Serial.println(F("[LOG] -> Main Menu"));
  static const char* items[4] = {"Start Match", "Teams", "Leaderboard", "Match History"};
  tftDrawMenu("PICKLEBALL", items, 4, cur, "W/S=Nav E=Select");
}

void pTeams() {
  Serial.println(F("[LOG] -> Teams list"));
  int8_t tc = teamCount();
  for (int8_t n = 0; n < tc; n++) {
    int8_t ti = nthTeam(n);
    snprintf(rowbuf[n], sizeof(rowbuf[n]), "%-10s W:%d L:%d", T[ti].name, T[ti].wins, T[ti].losses);
    rowitems[n] = rowbuf[n];
  }
  int8_t count = tc;
  if (tc < MAX_TEAMS) { rowitems[tc] = "[+ Add New Team]"; count = tc + 1; }
  tftDrawMenu("TEAMS", rowitems, count, cur, "E=Select B=Back");
}

void pDetail(int8_t ti) {
  Serial.print(F("[LOG] -> Team detail: ")); Serial.println(T[ti].name);
  int8_t p1i = T[ti].p1, p2i = T[ti].p2;
  snprintf(rowbuf[0], sizeof(rowbuf[0]), "%s  W:%d L:%d", T[ti].name, T[ti].wins, T[ti].losses);
  static const char* items[8] = {
    "Edit Team Name", "Edit P1 Name", "Edit P2 Name",
    "Reassign P1", "Reassign P2", "Delete Team",
    "Edit P1 Hit Types", "Edit P2 Hit Types"
  };
  tftDrawMenu(rowbuf[0], items, 8, cur, "E=Select B=Back");
  Serial.print(F("[LOG] P1=")); Serial.print(p1i>=0&&P[p1i].active ? P[p1i].name : "---");
  Serial.print(F(" P2=")); Serial.println(p2i>=0&&P[p2i].active ? P[p2i].name : "---");
}

void pPick(bool reassign) {
  const char* title;
  if (reassign)         title = "REASSIGN TO";
  else if (selA < 0)    title = "SELECT TEAM A";
  else                  title = "SELECT TEAM B";
  Serial.print(F("[LOG] -> Pick screen: ")); Serial.println(title);
  int8_t tc = teamCount();
  for (int8_t n = 0; n < tc; n++) rowitems[n] = T[nthTeam(n)].name;
  tftDrawMenu(title, rowitems, tc, cur, "E=Select B=Back");
}

void pHitType() {
  Serial.print(F("[LOG] -> Hit types: ")); Serial.println(P[htPlayer].name);
  static const char* names[3] = {"NORMAL", "SMASH", "LOB"};
  snprintf(rowbuf[0], sizeof(rowbuf[0]), "Top: %s", names[P[htPlayer].hitType[0]]);
  snprintf(rowbuf[1], sizeof(rowbuf[1]), "Mid: %s", names[P[htPlayer].hitType[1]]);
  snprintf(rowbuf[2], sizeof(rowbuf[2]), "Bot: %s", names[P[htPlayer].hitType[2]]);
  rowitems[0] = rowbuf[0]; rowitems[1] = rowbuf[1]; rowitems[2] = rowbuf[2]; rowitems[3] = "[Confirm]";
  tftDrawMenu(P[htPlayer].name, rowitems, 4, htCur, "E=Cycle/Confirm");
}

void pGame() {
  Serial.print(F("[LOG] Ball x=")); Serial.print(bX);
  Serial.print(F(" y=")); Serial.print(bY);
  Serial.print(F(" z=")); Serial.print((int)bZ);
  Serial.print(F(" state=")); Serial.print(ballColorState());
  Serial.print(F(" phase="));
  Serial.println(rPhase == RP_SERVE ? F("SERVE") : rPhase == RP_FIRST_BOUNCE ? F("MUST_BOUNCE") : F("FREE"));
  tftDrawGame();
}

void pLBT() {
  Serial.println(F("[LOG] -> Team leaderboard"));
  tftLoading(F("Sorting..."));
  int8_t ord[MAX_TEAMS]; int8_t n = 0;
  for (int i = 0; i < MAX_TEAMS; i++) if (T[i].active) ord[n++] = i;
  for (int a = 0; a < n-1; a++)
    for (int b = 0; b < n-a-1; b++)
      if (T[ord[b]].wins < T[ord[b+1]].wins) { int8_t t=ord[b]; ord[b]=ord[b+1]; ord[b+1]=t; }
  delay(150);
  for (int i = 0; i < n; i++) {
    int8_t ti = ord[i];
    snprintf(rowbuf[i], sizeof(rowbuf[i]), "%-10s W:%d L:%d", T[ti].name, T[ti].wins, T[ti].losses);
    rowitems[i] = rowbuf[i];
  }
  tftDrawMenu("TEAM LEADERS", rowitems, n, -1, "S=Players B=Back");
}

void pLBP() {
  Serial.println(F("[LOG] -> Player leaderboard"));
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
    snprintf(rowbuf[i], sizeof(rowbuf[i]), "%-9s %3d/%2d/%2d", P[pi].name, P[pi].careerPts, avg, P[pi].highScore);
    rowitems[i] = rowbuf[i];
  }
  tftDrawMenu("PLAYER LEADERS", rowitems, n, -1, "W=Teams B=Back");
}

void pHist() {
  Serial.println(F("[LOG] -> Match history"));
  if (histCnt == 0) {
    static const char* empty[1] = {"No records yet"};
    tftDrawMenu("MATCH HISTORY", empty, 1, -1, "B=Back");
    return;
  }
  for (int8_t i = 0; i < (int8_t)histCnt; i++) {
    int8_t idx = (int8_t)((histHead - histCnt + i + MAX_HIST) % MAX_HIST);
    snprintf(rowbuf[i], sizeof(rowbuf[i]), "%s %d-%d %s", H[idx].tA, H[idx].sA, H[idx].sB, H[idx].tB);
    rowitems[i] = rowbuf[i];
  }
  tftDrawMenu("MATCH HISTORY", rowitems, histCnt, cur, "E=Detail B=Back");
}

void pHistDet(int8_t idx) {
  Serial.print(F("[LOG] -> Match detail #")); Serial.println(idx);
  snprintf(rowbuf[0], sizeof(rowbuf[0]), "%s vs %s", H[idx].tA, H[idx].tB);
  snprintf(rowbuf[1], sizeof(rowbuf[1]), "Score: %d - %d", H[idx].sA, H[idx].sB);
  snprintf(rowbuf[2], sizeof(rowbuf[2]), "Rallies: %u", H[idx].rallyCnt);
  snprintf(rowbuf[3], sizeof(rowbuf[3]), "Winner: %s", H[idx].aWon ? H[idx].tA : H[idx].tB);
  rowitems[0]=rowbuf[0]; rowitems[1]=rowbuf[1]; rowitems[2]=rowbuf[2]; rowitems[3]=rowbuf[3];
  tftDrawDetail("MATCH DETAIL", rowitems, 4, "B=Back");
}

void pWin(uint8_t wt) {
  int8_t wti = (wt == 0) ? selA : selB;
  Serial.print(F("[LOG] Match over. Winner: ")); Serial.println(T[wti].name);
  pScore();
  snprintf(rowbuf[0], sizeof(rowbuf[0]), "Winner: %s", T[wti].name);
  snprintf(rowbuf[1], sizeof(rowbuf[1]), "%s %d - %d %s", T[selA].name, rSA, rSB, T[selB].name);
  rowitems[0]=rowbuf[0]; rowitems[1]=rowbuf[1];
  tftDrawDetail("MATCH OVER", rowitems, 2, "E or B = Menu");
}