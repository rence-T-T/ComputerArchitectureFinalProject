#include "ui.h"
#include "globals.h"
#include "helpers.h"
#include "hardware.h"
#include "game.h"    // ballColorChar()

void pMenu() {
  clr(); sep();
  Serial.println(F("   PICKLEBALL SYSTEM"));
  sep();
  Serial.print(cur==0?F("> "):F("  ")); Serial.println(F("Start Match"));
  Serial.print(cur==1?F("> "):F("  ")); Serial.println(F("Teams"));
  Serial.print(cur==2?F("> "):F("  ")); Serial.println(F("Leaderboard"));
  Serial.print(cur==3?F("> "):F("  ")); Serial.println(F("Match History"));
  lin();
  Serial.println(F("W=Up  S=Down  E=Select"));
}

void pTeams() {
  clr(); sep(); Serial.println(F("TEAMS")); lin();
  int8_t tc = teamCount();
  for (int8_t n = 0; n < tc; n++) {
    int8_t ti = nthTeam(n);
    Serial.print(cur==n?F("> "):F("  "));
    Serial.print(T[ti].name);
    Serial.print(F("  W:")); Serial.print(T[ti].wins);
    Serial.print(F(" L:")); Serial.println(T[ti].losses);
  }
  if (tc < MAX_TEAMS) {
    Serial.print(cur==tc?F("> "):F("  ")); Serial.println(F("[+ Add New Team]"));
  }
  lin(); Serial.println(F("W/S=Nav  E=Select  B=Back"));
}

void pDetail(int8_t ti) {
  clr(); sep(); Serial.println(T[ti].name);
  Serial.print(F("W:")); Serial.print(T[ti].wins);
  Serial.print(F("  L:")); Serial.println(T[ti].losses); lin();
  int8_t p1i = T[ti].p1, p2i = T[ti].p2;
  Serial.print(F("P1: ")); Serial.println(p1i>=0&&P[p1i].active ? P[p1i].name : "---");
  Serial.print(F("P2: ")); Serial.println(p2i>=0&&P[p2i].active ? P[p2i].name : "---");
  lin();
  Serial.print(cur==0?F("> "):F("  ")); Serial.println(F("Edit Team Name"));
  Serial.print(cur==1?F("> "):F("  ")); Serial.println(F("Edit P1 Name"));
  Serial.print(cur==2?F("> "):F("  ")); Serial.println(F("Edit P2 Name"));
  Serial.print(cur==3?F("> "):F("  ")); Serial.println(F("Reassign P1"));
  Serial.print(cur==4?F("> "):F("  ")); Serial.println(F("Reassign P2"));
  Serial.print(cur==5?F("> "):F("  ")); Serial.println(F("Edit P1 Sections"));
  Serial.print(cur==6?F("> "):F("  ")); Serial.println(F("Edit P2 Sections"));
  Serial.print(cur==7?F("> "):F("  ")); Serial.println(F("Delete Team"));
  lin(); Serial.println(F("W/S=Nav  E=Select  B=Back"));
}

void pPick(bool reassign) {
  clr(); sep();
  if (reassign) {
    Serial.println(F("SELECT NEW TEAM FOR PLAYER"));
  } else {
    if (selA < 0) Serial.println(F("SELECT TEAM A"));
    else { Serial.print(F("A: ")); Serial.print(T[selA].name); Serial.println(F(" > SELECT TEAM B")); }
  }
  lin();
  int8_t tc = teamCount();
  for (int8_t n = 0; n < tc; n++) {
    Serial.print(cur==n?F("> "):F("  ")); Serial.println(T[nthTeam(n)].name);
  }
  lin(); Serial.println(F("W/S=Nav  E=Select  B=Back"));
}

static const __FlashStringHelper* hitName(HitType h) {
  switch (h) {
    case HIT_LOB:   return F("Lob");
    case HIT_SMASH: return F("Smash");
    default:        return F("Normal");
  }
}

void pSections(int8_t pi) {
  clr(); sep();
  if (pi < 0 || !P[pi].active) { Serial.println(F("No player")); return; }
  Serial.print(F("SECTIONS: ")); Serial.println(P[pi].name); lin();
  const char* sname[3] = {"Top","Mid","Bot"};
  for (uint8_t s = 0; s < 3; s++) {
    Serial.print(cur==(int8_t)s?F("> "):F("  "));
    Serial.print(sname[s]); Serial.print(F(": "));
    Serial.println(hitName(P[pi].section[s]));
  }
  lin(); Serial.println(F("W/S=Nav  E=Cycle  B=Back"));
}

void pGame() {
  clr();
  pScore();
  Serial.print(F("Rally: ")); Serial.println(rallyCount);
  Serial.print(F("Ball : ")); Serial.print(ballColorChar());
  Serial.print(F(" Z=")); Serial.println(bZ);

  int8_t sti = (rSrvT == 0) ? selA : selB;
  int8_t spi = (srvSlot == 1) ? T[sti].p1 : T[sti].p2;
  Serial.print(F("Serving: ")); Serial.print(T[sti].name);
  Serial.print(F(" / "));
  if (spi >= 0 && P[spi].active) Serial.println(P[spi].name); else Serial.println(F("---"));

  const char* ph;
  if      (rPhase == RP_SERVE)        ph = "SERVE";
  else if (rPhase == RP_FIRST_BOUNCE) ph = "MUST BOUNCE";
  else                                ph = "FREE PLAY";
  Serial.print(F("Phase: ")); Serial.println(ph);

  int8_t aTopIdx = (p1aY <= p1bY) ? T[selA].p1 : T[selA].p2;
  int8_t aBotIdx = (p1aY <= p1bY) ? T[selA].p2 : T[selA].p1;
  int8_t bTopIdx = (p2aY <= p2bY) ? T[selB].p1 : T[selB].p2;
  int8_t bBotIdx = (p2aY <= p2bY) ? T[selB].p2 : T[selB].p1;

  const char* aTopN = (aTopIdx >= 0 && P[aTopIdx].active) ? P[aTopIdx].name : "---";
  const char* aBotN = (aBotIdx >= 0 && P[aBotIdx].active) ? P[aBotIdx].name : "---";
  const char* bTopN = (bTopIdx >= 0 && P[bTopIdx].active) ? P[bTopIdx].name : "---";
  const char* bBotN = (bBotIdx >= 0 && P[bBotIdx].active) ? P[bBotIdx].name : "---";

  {
    int rowW = CW * 2 + 2;
    int sp   = rowW - 8 - (int)strlen(aTopN) - (int)strlen(bTopN);
    if (sp < 1) sp = 1;
    Serial.print(F("L - ")); Serial.print(aTopN);
    for (int i = 0; i < sp; i++) Serial.print(' ');
    Serial.print(bTopN); Serial.println(F(" - R"));
  }

  // Top border (2 chars per X cell per spec)
  Serial.print('+');
  for (int x = 0; x < CW; x++) {
    if (x == NVZ_L_START || x == NVZ_R_END) { Serial.print('K'); Serial.print('K'); }
    else if (x == NET_X)                    { Serial.print('N'); Serial.print('N'); }
    else                                    { Serial.print('-'); Serial.print('-'); }
  }
  Serial.println('+');

  for (int8_t y = 0; y < CH; y++) {
    Serial.print('|');
    for (int8_t x = 0; x < CW; x++) {
      bool kL  = (x >= NVZ_L_START && x < NET_X);
      bool kR  = (x > NET_X && x <= NVZ_R_END);
      bool a1  = (x == pAx && y >= p1aY - PAD_HALF && y <= p1aY + PAD_HALF);
      bool a2  = (x == pAx && y >= p1bY - PAD_HALF && y <= p1bY + PAD_HALF);
      bool b1  = (x == pBx && y >= p2aY - PAD_HALF && y <= p2aY + PAD_HALF);
      bool b2  = (x == pBx && y >= p2bY - PAD_HALF && y <= p2bY + PAD_HALF);
      bool ctr = (y == CH / 2 && x != NET_X && !(kL || kR));
      char c1, c2;
      if      (x == bX && y == bY) { c1 = ballColorChar(); c2 = ballColorChar(); }
      else if (a1)                  { c1 = '1'; c2 = '1'; }
      else if (a2)                  { c1 = '2'; c2 = '2'; }
      else if (b1)                  { c1 = '3'; c2 = '3'; }
      else if (b2)                  { c1 = '4'; c2 = '4'; }
      else if (x == NET_X)          { c1 = '|'; c2 = '|'; }
      else if (kL || kR)            { c1 = '.'; c2 = '.'; }
      else if (ctr)                 { c1 = '-'; c2 = '-'; }
      else                          { c1 = ' '; c2 = ' '; }
      Serial.print(c1); Serial.print(c2);
    }
    Serial.println('|');
  }

  Serial.print('+');
  for (int x = 0; x < CW; x++) { Serial.print('-'); Serial.print('-'); }
  Serial.println('+');

  {
    int rowW = CW * 2 + 2;
    int sp   = rowW - 8 - (int)strlen(aBotN) - (int)strlen(bBotN);
    if (sp < 1) sp = 1;
    Serial.print(F("R - ")); Serial.print(aBotN);
    for (int i = 0; i < sp; i++) Serial.print(' ');
    Serial.print(bBotN); Serial.println(F(" - L"));
  }

  Serial.print(F("  ")); Serial.print(T[selA].name);
  int sp = (CW * 2 + 2) - (int)strlen(T[selA].name) - (int)strlen(T[selB].name) - 2;
  if (sp < 1) sp = 1;
  for (int s = 0; s < sp; s++) Serial.print(' ');
  Serial.println(T[selB].name);
  Serial.println(F("A: W/S=P1  E/D=P2  Q=net"));
  Serial.println(F("B: I/K=P3  O/L=P4  Y=net"));
  Serial.println(F("U=Undo  R=Reset"));

  // TFT update
  clearCourtTFT();
  drawCourtFrameTFT();
  drawPaddlesTFT();
  drawBallTFT(bX, bY);
}

void pLBT() {
  clr(); sep(); Serial.println(F("TEAM LEADERBOARD")); lin();
  Serial.println(F("Team           W    L")); lin();
  int8_t ord[MAX_TEAMS]; int8_t n = 0;
  for (int i = 0; i < MAX_TEAMS; i++) if (T[i].active) ord[n++] = i;
  for (int a = 0; a < n-1; a++)
    for (int b = 0; b < n-a-1; b++)
      if (T[ord[b]].wins < T[ord[b+1]].wins) { int8_t t=ord[b]; ord[b]=ord[b+1]; ord[b+1]=t; }
  for (int i = 0; i < n; i++) {
    int8_t ti = ord[i];
    Serial.print(T[ti].name);
    for (uint8_t s = strlen(T[ti].name); s < 15; s++) Serial.print(' ');
    if (T[ti].wins   < 10) Serial.print(' '); Serial.print(T[ti].wins);
    Serial.print(F("   "));
    if (T[ti].losses < 10) Serial.print(' '); Serial.println(T[ti].losses);
  }
  lin(); Serial.println(F("S=Players  B=Back"));
}

void pLBP() {
  clr(); sep(); Serial.println(F("PLAYER LEADERBOARD")); lin();
  Serial.println(F("Player         Pts  Avg  Best")); lin();
  int8_t ord[MAX_PLAYERS]; int8_t n = 0;
  for (int i = 0; i < MAX_PLAYERS; i++) if (P[i].active) ord[n++] = i;
  for (int a = 0; a < n-1; a++)
    for (int b = 0; b < n-a-1; b++)
      if (P[ord[b]].careerPts < P[ord[b+1]].careerPts) { int8_t t=ord[b]; ord[b]=ord[b+1]; ord[b+1]=t; }
  for (int i = 0; i < n; i++) {
    int8_t pi = ord[i];
    Serial.print(P[pi].name);
    for (uint8_t s = strlen(P[pi].name); s < 15; s++) Serial.print(' ');
    if (P[pi].careerPts < 100) Serial.print(' ');
    if (P[pi].careerPts < 10)  Serial.print(' ');
    Serial.print(P[pi].careerPts); Serial.print(F("  "));
    uint8_t avg = P[pi].played > 0 ? (uint8_t)(P[pi].careerPts / P[pi].played) : 0;
    if (avg < 10) Serial.print(' ');
    Serial.print(avg); Serial.print(F("   "));
    if (P[pi].highScore < 10) Serial.print(' ');
    Serial.println(P[pi].highScore);
  }
  lin(); Serial.println(F("W=Teams  B=Back"));
}

void pHist() {
  clr(); sep(); Serial.println(F("MATCH HISTORY")); lin();
  if (histCnt == 0) { Serial.println(F("No records yet")); lin(); Serial.println(F("B=Back")); return; }
  for (int8_t i = 0; i < (int8_t)histCnt; i++) {
    int8_t idx = (int8_t)((histHead - histCnt + i + MAX_HIST) % MAX_HIST);
    Serial.print(cur==i?F("> "):F("  "));
    Serial.print(H[idx].tA); Serial.print(F(" vs ")); Serial.print(H[idx].tB);
    Serial.print(F("  ")); Serial.print(H[idx].sA); Serial.print('-'); Serial.println(H[idx].sB);
  }
  lin(); Serial.println(F("W/S=Nav  E=Detail  B=Back"));
}

void pHistDet(int8_t idx) {
  clr(); sep(); Serial.println(F("MATCH DETAIL")); lin();
  Serial.print(H[idx].tA); Serial.print(F(" vs ")); Serial.println(H[idx].tB);
  Serial.print(F("Score  : ")); Serial.print(H[idx].sA); Serial.print(F(" - ")); Serial.println(H[idx].sB);
  Serial.print(F("Rallies: ")); Serial.println(H[idx].rallyCnt);
  Serial.print(F("Winner : ")); Serial.println(H[idx].aWon ? H[idx].tA : H[idx].tB);
  lin();
  Serial.print(F("[7SEG] "));
  if (H[idx].sA < 10) Serial.print('0'); Serial.print(H[idx].sA);
  Serial.print(F(" | -- | "));
  if (H[idx].sB < 10) Serial.print('0'); Serial.println(H[idx].sB);
  lin(); Serial.println(F("B=Back"));
}

void pWin(uint8_t wt) {
  clr(); sep(); Serial.println(F("*** MATCH OVER ***")); lin();
  int8_t wti = (wt == 0) ? selA : selB;
  Serial.print(F("WINNER : ")); Serial.println(T[wti].name);
  Serial.print(T[selA].name); Serial.print(F("  "));
  Serial.print(rSA); Serial.print(F(" - ")); Serial.print(rSB);
  Serial.print(F("  ")); Serial.println(T[selB].name);
  pScore();
  lin(); Serial.println(F("E or B = Main Menu"));
}