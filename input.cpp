#include "input.h"
#include "globals.h"
#include "helpers.h"
#include "hardware.h"
#include "ui.h"
#include "game.h"
#include "storage.h"
#include <avr/pgmspace.h>

// ── FETCH ──────────────────────────────────────────────────────
uint8_t fetch(char c) {
  if (c == 'z' || c == 'Z') return OP_UND;
  if (c == 'x' || c == 'X') return OP_RST;
  if (st == ST_GAME) return OP_BAD;
  switch (c) {
    case 'w': case 'W': return OP_UP;
    case 's': case 'S': return OP_DN;
    case 'e': case 'E': return OP_SEL;
    case 'b': case 'B': return OP_BCK;
    default:             return OP_BAD;
  }
}

// ── ANALOG PADDLE CONTROLLERS ───────────────────────────────────
// CTRL_CAL/CTRL_PIN now live in flash (PROGMEM), not RAM - RAM was
// at 90%+ and colliding with the stack, corrupting the TFT's own
// buffers/state. This was the actual cause of the glitching, not
// the joysticks or wiring.
struct CtrlCal { int16_t normal, up, down, left, right; };

static const CtrlCal CTRL_CAL[4] PROGMEM = {
  { 521, 15, 1009, 1006, 17 },   // P1A
  { 513, 25, 1000, 1001, 26 },   // P1B
  { 518, 10, 1014, 1012,  4 },   // P2A
  { 513, 21, 1003, 1007, 11 },   // P2B
};
static const uint8_t CTRL_PIN[4] PROGMEM = { A2, A3, A4, A5 };

static uint8_t classifyDir(int16_t raw, uint8_t idx) {
  CtrlCal cal;
  memcpy_P(&cal, &CTRL_CAL[idx], sizeof(CtrlCal));
  int16_t d[5] = {
    (int16_t)abs(raw - cal.normal),
    (int16_t)abs(raw - cal.up),
    (int16_t)abs(raw - cal.down),
    (int16_t)abs(raw - cal.left),
    (int16_t)abs(raw - cal.right),
  };
  uint8_t best = 0;
  for (uint8_t i = 1; i < 5; i++) if (d[i] < d[best]) best = i;
  return best;
}

void pollGameControllers() {
  int16_t raw[4];
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t pin = pgm_read_byte(&CTRL_PIN[i]);
    raw[i] = analogRead(pin);
  }

  DBG(Serial.print(F("RAW -> P1: "))); DBG(Serial.print(raw[0]));
  DBG(Serial.print(F(" | P2: ")));     DBG(Serial.print(raw[1]));
  DBG(Serial.print(F(" | P3: ")));     DBG(Serial.print(raw[2]));
  DBG(Serial.print(F(" | P4: ")));     DBG(Serial.println(raw[3]));

  int8_t qY[4] = {0,0,0,0};
  int8_t qX[4] = {0,0,0,0};
  for (uint8_t i = 0; i < 4; i++) {
    switch (classifyDir(raw[i], i)) {
      case 1: qY[i] = -1; break;
      case 2: qY[i] =  1; break;
      case 3: qX[i] = -1; break;
      case 4: qX[i] =  1; break;
      default: break;
    }
  }

  qP1aY = qY[0]; qP1aX = qX[0];
  qP1bY = qY[1]; qP1bX = qX[1];
  qP2aY = qY[2]; qP2aX = qX[2];
  qP2bY = qY[3]; qP2bX = qX[3];
}

static void redrawCurrent() {
  switch (st) {
    case ST_MENU:     pMenu();          break;
    case ST_TEAMS:     pTeams();         break;
    case ST_DETAIL:    pDetail(detT);    break;
    case ST_GAME:      pGame();          break;
    case ST_LB_T:      pLBT();           break;
    case ST_LB_P:      pLBP();           break;
    case ST_HIST:      pHist();          break;
    case ST_HIST_DET:  pHistDet(histDet);break;
    default: break;
  }
}

// ── DECODE / EXECUTE ───────────────────────────────────────────
void decode(uint8_t op) {
  if (op == OP_UND) {
    if (undoTop < 0) {
      fN = true; pFlags(); audio(SND_UNDO_FAIL);
      Serial.println(F("[!] Nothing to undo"));
      tftMessage(F("Nothing to undo"));
      redrawCurrent();
    } else {
      rSA      = undoStk[undoTop].sA;
      rSB      = undoStk[undoTop].sB;
      rSrv     = undoStk[undoTop].srv;
      rSrvT    = undoStk[undoTop].srvT;
      swappedA = undoStk[undoTop].swpA;
      swappedB = undoStk[undoTop].swpB;
      srvUsed  = undoStk[undoTop].srvU;
      srvSlot  = undoStk[undoTop].srvS;
      resetPosA();
      resetPosB();
      undoTop--;
      setFlags(0, false); audio(SND_UNDO); pScore();
      if (st == ST_GAME) pGame();
    }
    return;
  }
  if (op == OP_RST && st == ST_GAME) {
    st = ST_RST_CONF;
    Serial.println(F("--- RESET SCORES? E=Yes  B=No ---"));
    tftConfirm(F("RESET SCORES?"), F(""));
    return;
  }
  if (op == OP_BAD) return;

  switch (st) {
    case ST_MENU:     execMenu(op);     break;
    case ST_TEAMS:    execTeams(op);    break;
    case ST_DETAIL:   execDetail(op);   break;
    case ST_REASSIGN: execReassign(op); break;
    case ST_DEL_CONF: execDelConf(op);  break;
    case ST_HITTYPE:  execHitType(op);  break;
    case ST_LB_T:     execLBT(op);      break;
    case ST_LB_P:     execLBP(op);      break;
    case ST_HIST:     execHist(op);     break;
    case ST_HIST_DET: execHistDet(op);  break;
    case ST_SET_A:    execSetA(op);     break;
    case ST_SET_B:    execSetB(op);     break;
    case ST_WIN:      execWin(op);      break;
    case ST_RST_CONF: execRstConf(op);  break;
    default: break;
  }
}

// ── STATE HANDLERS ─────────────────────────────────────────────
void execMenu(uint8_t op) {
  if (op == OP_UP) { cur = (cur + 3) % 4; pMenu(); return; }
  if (op == OP_DN) { cur = (cur + 1) % 4; pMenu(); return; }
  if (op == OP_SEL) {
    switch (cur) {
      case 0:
        if (teamCount() < 2) { Serial.println(F("[!] Register 2+ teams first")); tftMessage(F("Need 2+ teams")); pMenu(); return; }
        st = ST_SET_A; cur = 0; pPick(false); break;
      case 1: st = ST_TEAMS; cur = 0; pTeams(); break;
      case 2: st = ST_LB_T;  cur = 0; pLBT();  break;
      case 3: st = ST_HIST;  cur = 0; pHist(); break;
    }
  }
}

void execTeams(uint8_t op) {
  int8_t tc  = teamCount();
  int8_t tot = tc + (tc < MAX_TEAMS ? 1 : 0);
  if (op == OP_UP) { cur = (cur - 1 + tot) % tot; pTeams(); return; }
  if (op == OP_DN) { cur = (cur + 1) % tot; pTeams(); return; }
  if (op == OP_SEL) {
    if (cur == tc) { st = ST_ADD_TN; ilen = 0; iMode = true; tftPrompt(F("Team name:"), ibuf); }
    else           { detT = nthTeam(cur); cur = 0; st = ST_DETAIL; pDetail(detT); }
  }
  if (op == OP_BCK) { st = ST_MENU; cur = 0; pMenu(); }
}

void execDetail(uint8_t op) {
  if (op == OP_UP) { cur = (cur + 7) % 8; pDetail(detT); return; }
  if (op == OP_DN) { cur = (cur + 1) % 8; pDetail(detT); return; }
  if (op == OP_SEL) {
    switch (cur) {
      case 0: editT=detT; st=ST_EDT_TN; ilen=0; iMode=true; tftPrompt(F("New team name:"), ibuf); break;
      case 1: editT=detT; editP=T[detT].p1; st=ST_EDT_P1; ilen=0; iMode=true; tftPrompt(F("New P1 name:"), ibuf); break;
      case 2: editT=detT; editP=T[detT].p2; st=ST_EDT_P2; ilen=0; iMode=true; tftPrompt(F("New P2 name:"), ibuf); break;
      case 3: editP=T[detT].p1; reassignP1=true;  st=ST_REASSIGN; cur=0; pPick(true); break;
      case 4: editP=T[detT].p2; reassignP1=false; st=ST_REASSIGN; cur=0; pPick(true); break;
      case 5: editT=detT; st=ST_DEL_CONF; Serial.println(F("Delete team+players+history? E=Yes B=No")); tftConfirm(F("DELETE TEAM?"), F("+players+history")); break;
      case 6:
        if (T[detT].p1 < 0) { Serial.println(F("[!] No P1 assigned")); tftMessage(F("No P1 assigned")); pDetail(detT); break; }
        htPlayer = T[detT].p1; htChainPlayer2 = -1; htCur = 0;
        htFinalState = ST_DETAIL; htFinalCur = 6;
        st = ST_HITTYPE; pHitType();
        break;
      case 7:
        if (T[detT].p2 < 0) { Serial.println(F("[!] No P2 assigned")); tftMessage(F("No P2 assigned")); pDetail(detT); break; }
        htPlayer = T[detT].p2; htChainPlayer2 = -1; htCur = 0;
        htFinalState = ST_DETAIL; htFinalCur = 7;
        st = ST_HITTYPE; pHitType();
        break;
    }
  }
  if (op == OP_BCK) { st = ST_TEAMS; cur = 0; pTeams(); }
}

void execReassign(uint8_t op) {
  int8_t tc = teamCount();
  if (op == OP_UP) { cur = (cur - 1 + tc) % tc; pPick(true); return; }
  if (op == OP_DN) { cur = (cur + 1) % tc; pPick(true); return; }
  if (op == OP_SEL) {
    if (op == OP_SEL) {
      int8_t nt = nthTeam(cur);
      if (nt == P[editP].teamIdx)          { Serial.println(F("[!] Same team")); tftMessage(F("Already on team")); pPick(true); return; }
      if (T[nt].p1 >= 0 && T[nt].p2 >= 0) { Serial.println(F("[!] Target team full")); tftMessage(F("Target team full")); pPick(true); return; }
      int8_t ot = P[editP].teamIdx;
      if (ot >= 0) { if (T[ot].p1 == editP) T[ot].p1 = -1; else T[ot].p2 = -1; }
      if (T[nt].p1 < 0) T[nt].p1 = editP; else T[nt].p2 = editP;
      P[editP].teamIdx = nt;
      saveAll();
      Serial.println(F("[OK] Reassigned"));
      tftMessage(F("Reassigned"));
      st = ST_DETAIL; cur = reassignP1 ? 3 : 4; pDetail(detT);
    }
  }
  if (op == OP_BCK) { st = ST_DETAIL; cur = reassignP1 ? 3 : 4; pDetail(detT); }
}

void execDelConf(uint8_t op) {
  if (op == OP_SEL) {
    int8_t ti = editT;
    for (int i = 0; i < MAX_HIST; i++) {
      if (!H[i].valid) continue;
      if (strncmp(H[i].tA, T[ti].name, NAME_LEN) == 0 ||
          strncmp(H[i].tB, T[ti].name, NAME_LEN) == 0) {
        H[i].valid = false; if (histCnt > 0) histCnt--;
      }
    }
    if (T[ti].p1 >= 0) { P[T[ti].p1].active = false; T[ti].p1 = -1; }
    if (T[ti].p2 >= 0) { P[T[ti].p2].active = false; T[ti].p2 = -1; }
    T[ti].active = false;
    saveAll();
    Serial.println(F("[OK] Deleted"));
    tftMessage(F("Team deleted"));
    st = ST_TEAMS; cur = 0; pTeams();
  }
  if (op == OP_BCK) { st = ST_DETAIL; cur = 5; pDetail(detT); }
}

void execHitType(uint8_t op) {
  if (op == OP_UP) { htCur = (htCur + 3) % 4; pHitType(); return; }
  if (op == OP_DN) { htCur = (htCur + 1) % 4; pHitType(); return; }
  if (op != OP_SEL && op != OP_BCK) return;

  if (htCur < 3) {
    if (op == OP_SEL) {
      P[htPlayer].hitType[htCur] = (P[htPlayer].hitType[htCur] + 1) % 3;
      pHitType();
    }
    return; // B on a section row: no-op, navigate to Confirm to finish
  }

  // Confirm row
  saveAll();
  if (htChainPlayer2 >= 0) {
    htPlayer = htChainPlayer2; htChainPlayer2 = -1; htCur = 0;
    pHitType();
    return;
  }
  st = htFinalState; cur = htFinalCur;
  switch (st) {
    case ST_DETAIL: pDetail(detT); break;
    case ST_TEAMS:  pTeams();      break;
    default:        st = ST_MENU; cur = 0; pMenu(); break;
  }
}

void execLBT(uint8_t op) {
  if (op == OP_DN || op == OP_SEL) { st = ST_LB_P; pLBP(); }
  if (op == OP_BCK) { st = ST_MENU; cur = 0; pMenu(); }
}

void execLBP(uint8_t op) {
  if (op == OP_UP) { st = ST_LB_T; pLBT(); }
  if (op == OP_BCK) { st = ST_MENU; cur = 0; pMenu(); }
}

void execHist(uint8_t op) {
  if (histCnt == 0) { if (op == OP_BCK) { st = ST_MENU; cur = 0; pMenu(); } return; }
  if (op == OP_UP)  { cur = (cur - 1 + (int8_t)histCnt) % histCnt; pHist(); return; }
  if (op == OP_DN)  { cur = (cur + 1) % histCnt; pHist(); return; }
  if (op == OP_SEL) {
    histDet = (int8_t)((histHead - histCnt + cur + MAX_HIST) % MAX_HIST);
    st = ST_HIST_DET; pHistDet(histDet);
  }
  if (op == OP_BCK) { st = ST_MENU; cur = 0; pMenu(); }
}

void execHistDet(uint8_t op) {
  if (op == OP_BCK) { st = ST_HIST; cur = 0; pHist(); }
}

void execSetA(uint8_t op) {
  int8_t tc = teamCount();
  if (op == OP_UP)  { cur = (cur - 1 + tc) % tc; pPick(false); return; }
  if (op == OP_DN)  { cur = (cur + 1) % tc; pPick(false); return; }
  if (op == OP_SEL) { selA = nthTeam(cur); cur = 0; st = ST_SET_B; pPick(false); }
  if (op == OP_BCK) { st = ST_MENU; cur = 0; pMenu(); }
}

void execSetB(uint8_t op) {
  int8_t tc = teamCount();
  if (op == OP_UP)  { cur = (cur - 1 + tc) % tc; pPick(false); return; }
  if (op == OP_DN)  { cur = (cur + 1) % tc; pPick(false); return; }
  if (op == OP_SEL) {
    int8_t pick = nthTeam(cur);
    if (pick == selA) { Serial.println(F("[!] Cannot pick same team")); tftMessage(F("Cannot pick same team")); pPick(false); return; }
    selB = pick; startGame();
  }
  if (op == OP_BCK) { selA = -1; st = ST_SET_A; cur = 0; pPick(false); }
}

void execWin(uint8_t op) {
  if (op == OP_SEL || op == OP_BCK) { st = ST_MENU; cur = 0; pMenu(); }
}

void execRstConf(uint8_t op) {
  if (op == OP_SEL) {
    rSA = 0; rSB = 0; rSrv = 2; rSrvT = 0; undoTop = -1;
    swappedA = false; swappedB = false;
    srvSlot  = 2;
    srvUsed  = true;
    rallyCount = 0;
    mPts[0][0] = mPts[0][1] = mPts[1][0] = mPts[1][1] = 0;
    gRun = true;
    fZ = true; fOV = false; fN = false; pFlags();
    audio(SND_RESET); 
    spawnBall();
    st = ST_GAME; pGame();
  }
  if (op == OP_BCK) { st = ST_GAME; pGame(); }
}

// ── TEXT INPUT HANDLER ─────────────────────────────────────────
void onText() {
  if (ilen == 0) { iMode = true; tftPrompt(F("Cannot be empty:"), ibuf); return; }
  switch (st) {
    case ST_ADD_TN:
      strncpy(tmpTN, ibuf, NAME_LEN);
      st = ST_ADD_P1; ilen = 0; iMode = true; tftPrompt(F("Player 1 name:"), ibuf);
      break;
    case ST_ADD_P1:
      strncpy(tmpP1, ibuf, NAME_LEN);
      st = ST_ADD_P2; ilen = 0; iMode = true; tftPrompt(F("Player 2 name:"), ibuf);
      break;
    case ST_ADD_P2: {
      int8_t ti = -1, pi1 = -1, pi2 = -1;
      for (int i = 0; i < MAX_TEAMS   && ti  < 0; i++) if (!T[i].active) ti  = i;
      for (int i = 0; i < MAX_PLAYERS && pi1 < 0; i++) if (!P[i].active) pi1 = i;
      for (int i = pi1+1; i < MAX_PLAYERS && pi2 < 0; i++) if (!P[i].active) pi2 = i;
      if (ti < 0 || pi1 < 0 || pi2 < 0) {
        Serial.println(F("[!] Limit reached"));
        tftMessage(F("Limit reached"));
        st = ST_TEAMS; cur = 0; pTeams(); break;
      }
      strncpy(T[ti].name, tmpTN, NAME_LEN);
      T[ti].wins = 0; T[ti].losses = 0; T[ti].p1 = pi1; T[ti].p2 = pi2; T[ti].active = true;
      strncpy(P[pi1].name, tmpP1, NAME_LEN);
      P[pi1].teamIdx = ti; P[pi1].careerPts = 0; P[pi1].highScore = 0; P[pi1].played = 0; P[pi1].active = true;
      P[pi1].hitType[0] = P[pi1].hitType[1] = P[pi1].hitType[2] = HT_NORMAL;
      strncpy(P[pi2].name, ibuf, NAME_LEN);
      P[pi2].teamIdx = ti; P[pi2].careerPts = 0; P[pi2].highScore = 0; P[pi2].played = 0; P[pi2].active = true;
      P[pi2].hitType[0] = P[pi2].hitType[1] = P[pi2].hitType[2] = HT_NORMAL;
      saveAll();
      audio(SND_CONFIRM); Serial.println(F("[OK] Team registered - set hit types:"));
      tftMessage(F("Team registered!"));
      htPlayer = pi1; htChainPlayer2 = pi2; htCur = 0;
      htFinalState = ST_TEAMS; htFinalCur = 0;
      st = ST_HITTYPE; pHitType();
      break;
    }
    case ST_EDT_TN:
      strncpy(T[editT].name, ibuf, NAME_LEN);
      saveAll(); Serial.println(F("[OK] Updated"));
      tftMessage(F("Updated"));
      st = ST_DETAIL; cur = 0; pDetail(editT); break;
    case ST_EDT_P1:
      strncpy(P[editP].name, ibuf, NAME_LEN);
      saveAll(); Serial.println(F("[OK] Updated"));
      tftMessage(F("Updated"));
      st = ST_DETAIL; cur = 1; pDetail(editT); break;
    case ST_EDT_P2:
      strncpy(P[editP].name, ibuf, NAME_LEN);
      saveAll(); Serial.println(F("[OK] Updated"));
      tftMessage(F("Updated"));
      st = ST_DETAIL; cur = 2; pDetail(editT); break;
    default: break;
  }
}