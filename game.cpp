#include "game.h"
#include "globals.h"
#include "hardware.h"
#include "ui.h"
#include "storage.h"

// ── POSITIONING ────────────────────────────────────────────────
void resetPosA() {
  if (!swappedA) { p1aY = 2; p1bY = 6; }
  else           { p1aY = 6; p1bY = 2; }
}

void resetPosB() {
  if (!swappedB) { p2aY = 6; p2bY = 2; }
  else           { p2aY = 2; p2bY = 6; }
}

// ── BALL ───────────────────────────────────────────────────────
void spawnBall() {
  resetPosA();
  resetPosB();
  bX = CW / 2; bY = CH / 2;
  bVX = (rSrvT == 0) ? 1 : -1;
  bVY = 1;
  rPhase = RP_SERVE;
  ballBouncedSinceHit = false;
}

// ── COURT GEOMETRY ─────────────────────────────────────────────
bool inKitchenA(int8_t x) { return x >= NVZ_L_START && x <= NET_X - 1; }
bool inKitchenB(int8_t x) { return x >= NET_X + 1   && x <= NVZ_R_END; }

bool paddleCoversY_A(int8_t y) {
  return (y >= p1aY - PAD_HALF && y <= p1aY + PAD_HALF) ||
         (y >= p1bY - PAD_HALF && y <= p1bY + PAD_HALF);
}

bool paddleCoversY_B(int8_t y) {
  return (y >= p2aY - PAD_HALF && y <= p2aY + PAD_HALF) ||
         (y >= p2bY - PAD_HALF && y <= p2bY + PAD_HALF);
}

// ── MATCH FLOW ─────────────────────────────────────────────────
void startGame() {
  rSA = 0; rSB = 0; rSrv = 2; rSrvT = 0; undoTop = -1;
  srvSlot  = 2;       // canonical start: P2 occupies the right-side court
  srvUsed  = true;    // game starts with only one serve for serving team
  rallyCount = 0;
  swappedA = false; swappedB = false;
  mPts[0][0] = mPts[0][1] = mPts[1][0] = mPts[1][1] = 0;
  pAx = BASELINE_A; pBx = BASELINE_B;
  aAtNet = false; bAtNet = false;
  qP1a = qP1b = qP2a = qP2b = 0;
  qANetPend = qBNetPend = false;
  gRun = true; lastTick = millis();
  st = ST_GAME;
  setFlags(0, false);
  audio(F("MATCH_START"));
  spawnBall();
  pGame();
}

void applyMoves() {
  auto clamp = [](int8_t v, int8_t lo, int8_t hi) -> int8_t {
    return v < lo ? lo : (v > hi ? hi : v);
  };
  p1aY = clamp(p1aY + qP1a, PAD_HALF, (int8_t)(CH - 1 - PAD_HALF));
  p1bY = clamp(p1bY + qP1b, PAD_HALF, (int8_t)(CH - 1 - PAD_HALF));
  p2aY = clamp(p2aY + qP2a, PAD_HALF, (int8_t)(CH - 1 - PAD_HALF));
  p2bY = clamp(p2bY + qP2b, PAD_HALF, (int8_t)(CH - 1 - PAD_HALF));
  if (qANetPend) { aAtNet = !aAtNet; pAx = aAtNet ? NETPOS_A : BASELINE_A; }
  if (qBNetPend) { bAtNet = !bAtNet; pBx = bAtNet ? NETPOS_B : BASELINE_B; }
  qP1a = qP1b = qP2a = qP2b = 0;
  qANetPend = qBNetPend = false;
}

void tickBall() {
  applyMoves();

  int8_t nx = bX + bVX;
  int8_t ny = bY + bVY;

  if (ny < 0)   { ny = 0;     bVY =  1; }
  if (ny >= CH) { ny = CH-1;  bVY = -1; }

  // Net collision
  if ((bVX == 1  && nx >= NET_X && bX < NET_X) ||
      (bVX == -1 && nx <= NET_X && bX > NET_X)) {
    Serial.println(F("[FAULT] Hit net"));
    audio(F("FAULT_NET"));
    resolvePt(rSrvT == 0 ? 1 : 0);
    return;
  }

  // Team A paddle zone
  if (bVX == -1 && nx <= pAx && bX > pAx) {
    if (paddleCoversY_A(ny)) {
      if (inKitchenA(pAx) && !ballBouncedSinceHit) {
        Serial.println(F("[FAULT] Kitchen volley - Team A"));
        resolvePt(1); return;
      }
      if (rPhase == RP_FIRST_BOUNCE && !ballBouncedSinceHit) {
        Serial.println(F("[FAULT] Two-bounce violated - Team A"));
        resolvePt(1); return;
      }
      bVX = 1; nx = pAx + 1;
      ballBouncedSinceHit = false;
      if      (rPhase == RP_SERVE)        rPhase = RP_FIRST_BOUNCE;
      else if (rPhase == RP_FIRST_BOUNCE) rPhase = RP_FREE;
      audio(F("HIT"));
    } else {
      resolvePt(1); return;
    }
  }

  // Team B paddle zone
  if (bVX == 1 && nx >= pBx && bX < pBx) {
    if (paddleCoversY_B(ny)) {
      if (inKitchenB(pBx) && !ballBouncedSinceHit) {
        Serial.println(F("[FAULT] Kitchen volley - Team B"));
        resolvePt(0); return;
      }
      if (rPhase == RP_FIRST_BOUNCE && !ballBouncedSinceHit) {
        Serial.println(F("[FAULT] Two-bounce violated - Team B"));
        resolvePt(0); return;
      }
      bVX = -1; nx = pBx - 1;
      ballBouncedSinceHit = false;
      if (rPhase == RP_FIRST_BOUNCE) rPhase = RP_FREE;
      audio(F("HIT"));
    } else {
      resolvePt(0); return;
    }
  }

  if (nx < 0)   { resolvePt(1); return; }
  if (nx >= CW) { resolvePt(0); return; }

  if (ny == 0 || ny == CH - 1) ballBouncedSinceHit = true;

  bX = nx; bY = ny;
  pGame();
}

void pushSnap() {
  if (undoTop < UNDO_DEPTH - 1) {
    undoTop++;
    undoStk[undoTop].sA   = rSA;
    undoStk[undoTop].sB   = rSB;
    undoStk[undoTop].srv  = rSrv;
    undoStk[undoTop].srvT = rSrvT;
    undoStk[undoTop].swpA = swappedA;
    undoStk[undoTop].swpB = swappedB;
    undoStk[undoTop].srvU = srvUsed;
    undoStk[undoTop].srvS = srvSlot;
  }
}

void resolvePt(uint8_t rallyWinner) {
  rallyCount++;
  pushSnap();
  if (rallyWinner == rSrvT) {
    if (rSrvT == 0) rSA = (uint8_t)ALU_add(rSA, 1);
    else            rSB = (uint8_t)ALU_add(rSB, 1);

    mPts[rSrvT][srvSlot - 1]++;   // credit the actual serving player

    if (rSrvT == 0) swappedA = !swappedA;
    else            swappedB = !swappedB;

    bool win = ALU_win(rSA, rSB);
    setFlags(rSrvT == 0 ? rSA : rSB, win);
    audio(F("POINT")); pScore();
    if (win) { gRun = false; endMatch(rSrvT); return; }
  } else {
    // Receiving team wins the rally
    if (!srvUsed) {
      // First server of this stint lost -> second server steps up, same team.
      srvUsed = true;
      rSrv    = 2;
      srvSlot = (srvSlot == 1) ? 2 : 1;
      setFlags(0, false);
      audio(F("SECOND_SERVER"));
    } else {
      // Second server (or game-start single) lost -> side-out.
      // srvSlot is re-derived from position: whichever roster player the new
      // serving team currently has in the right-side court serves first.
      rSrvT = (rSrvT == 0) ? 1 : 0;
      rSrv  = 1;
      if (rSrvT == 0) srvSlot = swappedA ? 1 : 2;
      else            srvSlot = swappedB ? 1 : 2;
      srvUsed = false;   // new team gets both servers
      setFlags(0, false);
      audio(F("SIDE_OUT"));
    }
    pScore();
  }
  spawnBall();
  pGame();
}

void endMatch(uint8_t wt) {
  int8_t wti = (wt == 0) ? selA : selB;
  int8_t lti = (wt == 0) ? selB : selA;
  T[wti].wins++; T[lti].losses++;

  for (int t = 0; t < 2; t++) {
    int8_t ti = (t == 0) ? selA : selB;
    for (int s = 0; s < 2; s++) {
      int8_t pi = (s == 0) ? T[ti].p1 : T[ti].p2;
      if (pi < 0 || !P[pi].active) continue;
      P[pi].careerPts += mPts[t][s];
      P[pi].played++;
      if (mPts[t][s] > P[pi].highScore) P[pi].highScore = mPts[t][s];
    }
  }

  H[histHead].valid = true;
  strncpy(H[histHead].tA, T[selA].name, NAME_LEN);
  strncpy(H[histHead].tB, T[selB].name, NAME_LEN);
  H[histHead].sA = rSA; H[histHead].sB = rSB; H[histHead].aWon = (wt == 0);
  H[histHead].rallyCnt = rallyCount;
  histHead = (histHead + 1) % MAX_HIST;
  if (histCnt < MAX_HIST) histCnt++;

  saveAll();
  fOV = true; pFlags();
  audio(F("WIN"));
  st = ST_WIN;
  pWin(wt);
}
