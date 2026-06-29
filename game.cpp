#include "game.h"
#include "globals.h"
#include "hardware.h"
#include "ui.h"
#include "storage.h"
#include <stdlib.h>   // rand()

// ── POSITIONING ────────────────────────────────────────────────
void resetPosA() {
  int8_t half = CH / 2;
  if (!swappedA) { p1aY = half - 2; p1bY = half + 2; }
  else           { p1aY = half + 2; p1bY = half - 2; }
}

void resetPosB() {
  int8_t half = CH / 2;
  if (!swappedB) { p2aY = half + 2; p2bY = half - 2; }
  else           { p2aY = half - 2; p2bY = half + 2; }
}

// ── Z HELPERS ─────────────────────────────────────────────────
void rollSmash(int8_t &bvz0, int8_t &bvx) {
  bvz0 = SMASH_BVZ0_OPTS[rand() % 3];
  bvx  = SMASH_BVX_OPTS [rand() % 2];
}

void launchBall(HitType type) {
  bType      = type;
  bMoveAccum = 0;
  bBounceCnt = 0;
  switch (type) {
    case HIT_NORMAL:
      bZ   = H_NORMAL;
      bVZ  = NORMAL_BVZ0;
      // bVX already set to direction by caller, magnitude fixed at 1
      break;
    case HIT_LOB:
      bZ   = H_LOB;
      bVZ  = LOB_BVZ0;
      // bVX direction set by caller; magnitude handled via bMoveAccum in tickBall
      break;
    case HIT_SMASH: {
      int8_t vz0, spd;
      rollSmash(vz0, spd);
      bZ  = H_SMASH;
      bVZ = vz0;
      // preserve direction, apply speed magnitude
      bVX = (bVX > 0) ? spd : -spd;
      break;
    }
  }
}

BallColor ballColor() {
  if (bBounceCnt >= 2) return BC_BOUNCE2;
  if (bBounceCnt == 1) return BC_LASTCHANCE;
  if (bZ == GROUND_Z && bBounceCnt == 0) return BC_BOUNCE1;
  if (bVZ > 0 || bZ >= NET_CLEAR_Z)      return BC_HIGH;
  return BC_NETRISK;
}

char ballColorChar() {
  switch (ballColor()) {
    case BC_HIGH:       return 'G';
    case BC_NETRISK:    return 'g';
    case BC_BOUNCE1:    return 'W';
    case BC_LASTCHANCE: return 'r';
    case BC_BOUNCE2:    return 'R';
    default:            return '?';
  }
}

// ── COURT GEOMETRY ─────────────────────────────────────────────
bool inKitchenA(int8_t x) { return x >= NVZ_L_START && x <  NET_X; }
bool inKitchenB(int8_t x) { return x >  NET_X       && x <= NVZ_R_END; }

bool inBoundsX(int8_t x)  { return x >= IN_X_MIN && x <= IN_X_MAX; }
bool inBoundsY(int8_t y)  { return y >= IN_Y_MIN && y <= IN_Y_MAX; }

bool atOutermostEdge(int8_t x, int8_t y) {
  return x <= 0 || x >= CW - 1 || y <= 0 || y >= CH - 1;
}

bool paddleCoversY_A(int8_t y) {
  return (y >= p1aY - PAD_HALF && y <= p1aY + PAD_HALF) ||
         (y >= p1bY - PAD_HALF && y <= p1bY + PAD_HALF);
}

bool paddleCoversY_B(int8_t y) {
  return (y >= p2aY - PAD_HALF && y <= p2aY + PAD_HALF) ||
         (y >= p2bY - PAD_HALF && y <= p2bY + PAD_HALF);
}

// ── SECTION DETECTION & DEFLECTION ────────────────────────────
int8_t sectionIndex(int8_t paddleCenterY, int8_t contactY) {
  if (contactY <= paddleCenterY - 1) return 0;  // top
  if (contactY >= paddleCenterY + 1) return 2;  // bot
  return 1;                                      // mid
}

// Which paddle (A or B) actually contacted the ball; pass its center Y.
void deflect(int8_t section) {
  // Roll 0-99
  uint8_t r = (uint8_t)(rand() % 100);
  switch (section) {
    case 0:  // top: 79% down, 20% straight, 1% up
      if      (r < 79) bVY =  1;
      else if (r < 99) bVY =  0;
      else             bVY = -1;
      break;
    case 1:  // mid: 60% straight, 20% up, 20% down
      if      (r < 60) bVY =  0;
      else if (r < 80) bVY = -1;
      else             bVY =  1;
      break;
    case 2:  // bot: 79% up, 20% straight, 1% down
      if      (r < 79) bVY = -1;
      else if (r < 99) bVY =  0;
      else             bVY =  1;
      break;
  }
}

// ── BALL ───────────────────────────────────────────────────────
void spawnBall() {
  resetPosA();
  resetPosB();
  bX = CW / 2; bY = CH / 2;
  bVX = (rSrvT == 0) ? 1 : -1;
  bVY = 0;
  bZ  = 0; bVZ = 0;
  bBounceCnt = 0;
  bMoveAccum = 0;
  rPhase = RP_SERVE;
}

// ── MATCH FLOW ─────────────────────────────────────────────────
void startGame() {
  rSA = 0; rSB = 0; rSrv = 2; rSrvT = 0; undoTop = -1;
  srvSlot   = 2;
  srvUsed   = true;
  rallyCount = 0;
  swappedA  = false; swappedB = false;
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

  // ── Z physics ───────────────────────────────────────────────
  bVZ -= GRAVITY;
  bZ  += bVZ;

  if (bZ <= GROUND_Z) {
    bZ  = GROUND_Z;
    bVZ = 0;
    bBounceCnt++;

    if (bBounceCnt == 1) {
      // First bounce: fault if outside in-bounds
      if (!inBoundsX(bX) || !inBoundsY(bY)) {
        Serial.println(F("[FAULT] Bounced out of bounds"));
        audio(F("FAULT_BOUNCE_OUT"));
        resolvePt(rSrvT == 0 ? 1 : 0);
        return;
      }
      audio(F("BOUNCE1"));
      pGame(); return;
    }

    if (bBounceCnt >= 2) {
      // Second bounce: fault if inside in-bounds (point over)
      // also fault if outside (already would have been caught at first bounce,
      // but guard anyway)
      if (!inBoundsX(bX) || !inBoundsY(bY)) {
        Serial.println(F("[FAULT] Bounced out of bounds"));
        audio(F("FAULT_BOUNCE_OUT"));
        resolvePt(rSrvT == 0 ? 1 : 0);
      } else {
        Serial.println(F("[FAULT] Second bounce - point over"));
        audio(F("BOUNCE2"));
        // Receiver of the ball loses: last hitter's team scored
        resolvePt(bVX > 0 ? 0 : 1);
      }
      return;
    }
  }

  // ── X movement (Lob is fractional: 3 cells per 4 ticks) ────
  int8_t nx = bX;
  if (bType == HIT_LOB) {
    bMoveAccum++;
    if (bMoveAccum >= LOB_BVX_DEN) bMoveAccum = 0;
    if (bMoveAccum < LOB_BVX_NUM) {
      nx += (bVX > 0) ? 1 : -1;
    }
  } else {
    nx += bVX;
  }

  int8_t ny = bY + bVY;

  // ── Y boundary (out-zone Y walls bounce) ───────────────────
  if (ny < 0)   { ny = 0;      bVY =  1; }
  if (ny >= CH) { ny = CH - 1; bVY = -1; }

  // ── Outermost edge: unreachable ─────────────────────────────
  if (atOutermostEdge(nx, ny)) {
    Serial.println(F("[FAULT] Ball reached edge - unreachable"));
    audio(F("FAULT_EDGE"));
    resolvePt(bVX > 0 ? 1 : 0);
    return;
  }

  // ── Net check at NET_X crossing ─────────────────────────────
  bool crossesNet = (bVX > 0 && nx >= NET_X && bX < NET_X) ||
                    (bVX < 0 && nx <= NET_X && bX > NET_X);
  if (crossesNet && bZ < NET_CLEAR_Z) {
    Serial.println(F("[FAULT] Hit net (Z too low)"));
    audio(F("FAULT_NET"));
    resolvePt(bVX > 0 ? 1 : 0);
    return;
  }

  // ── Team A paddle zone ──────────────────────────────────────
  if (bVX < 0 && nx <= pAx && bX > pAx) {
    if (paddleCoversY_A(ny)) {
      // Kitchen volley fault: in NVZ AND ball hasn't bounced yet
      if (inKitchenA(pAx) && bBounceCnt == 0) {
        Serial.println(F("[FAULT] Kitchen volley - Team A"));
        audio(F("FAULT_NVZ"));
        resolvePt(1); return;
      }
      // Two-bounce rule: must let ball bounce once after serve
      if (rPhase == RP_FIRST_BOUNCE && bBounceCnt == 0) {
        Serial.println(F("[FAULT] Two-bounce violated - Team A"));
        audio(F("FAULT_2BOUNCE"));
        resolvePt(1); return;
      }

      // Determine which paddle (a=P1, b=P2) was contacted and section
      bool   usedA  = (ny >= p1aY - PAD_HALF && ny <= p1aY + PAD_HALF);
      int8_t center = usedA ? p1aY : p1bY;
      int8_t sec    = sectionIndex(center, ny);

      // Determine hit type from player's section assignment
      int8_t pi     = usedA ? T[selA].p1 : T[selA].p2;
      HitType ht    = (pi >= 0 && P[pi].active) ? P[pi].section[sec] : HIT_NORMAL;

      bVX = 1; nx = pAx + 1;
      deflect(sec);
      launchBall(ht);

      if      (rPhase == RP_SERVE)        rPhase = RP_FIRST_BOUNCE;
      else if (rPhase == RP_FIRST_BOUNCE) rPhase = RP_FREE;
      audio(F("HIT"));
    } else {
      resolvePt(1); return;
    }
  }

  // ── Team B paddle zone ──────────────────────────────────────
  if (bVX > 0 && nx >= pBx && bX < pBx) {
    if (paddleCoversY_B(ny)) {
      if (inKitchenB(pBx) && bBounceCnt == 0) {
        Serial.println(F("[FAULT] Kitchen volley - Team B"));
        audio(F("FAULT_NVZ"));
        resolvePt(0); return;
      }
      if (rPhase == RP_FIRST_BOUNCE && bBounceCnt == 0) {
        Serial.println(F("[FAULT] Two-bounce violated - Team B"));
        audio(F("FAULT_2BOUNCE"));
        resolvePt(0); return;
      }

      bool   usedA  = (ny >= p2aY - PAD_HALF && ny <= p2aY + PAD_HALF);
      int8_t center = usedA ? p2aY : p2bY;
      int8_t sec    = sectionIndex(center, ny);

      int8_t pi     = usedA ? T[selB].p1 : T[selB].p2;
      HitType ht    = (pi >= 0 && P[pi].active) ? P[pi].section[sec] : HIT_NORMAL;

      bVX = -1; nx = pBx - 1;
      deflect(sec);
      launchBall(ht);

      if (rPhase == RP_FIRST_BOUNCE) rPhase = RP_FREE;
      audio(F("HIT"));
    } else {
      resolvePt(0); return;
    }
  }

  // ── Out-of-court X (past baselines) ─────────────────────────
  if (nx < 0)      { resolvePt(1); return; }
  if (nx >= CW)    { resolvePt(0); return; }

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
    mPts[rSrvT][srvSlot - 1]++;
    if (rSrvT == 0) swappedA = !swappedA;
    else            swappedB = !swappedB;
    bool win = ALU_win(rSA, rSB);
    setFlags(rSrvT == 0 ? rSA : rSB, win);
    audio(F("POINT")); pScore();
    if (win) { gRun = false; endMatch(rSrvT); return; }
  } else {
    if (!srvUsed) {
      srvUsed = true;
      rSrv    = 2;
      srvSlot = (srvSlot == 1) ? 2 : 1;
      setFlags(0, false);
      audio(F("SECOND_SERVER"));
    } else {
      rSrvT   = (rSrvT == 0) ? 1 : 0;
      rSrv    = 1;
      if (rSrvT == 0) srvSlot = swappedA ? 1 : 2;
      else            srvSlot = swappedB ? 1 : 2;
      srvUsed = false;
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