#include "game.h"
#include "globals.h"
#include "hardware.h"
#include "ui.h"
#include "storage.h"
#include <Arduino.h>

// ══════════════════════════════════════════════════════════════
// POSITIONING
// ══════════════════════════════════════════════════════════════

void resetPosA() {
  p1aY = swappedA ? 6 : 2;
  p1bY = swappedA ? 2 : 6;
}

void resetPosB() {
  p2aY = swappedB ? 2 : 6;
  p2bY = swappedB ? 6 : 2;
}

// ══════════════════════════════════════════════════════════════
// COURT GEOMETRY
// ══════════════════════════════════════════════════════════════

bool inBoundsX(int8_t x)         { return x >= IN_X_MIN && x <= IN_X_MAX; }
bool inBoundsY(int8_t y)         { return y >= IN_Y_MIN && y <= IN_Y_MAX; }
bool inKitchenA(int8_t x)        { return x >= NVZ_L_START && x < NET_X; }
bool inKitchenB(int8_t x)        { return x > NET_X && x <= NVZ_R_END; }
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

// ══════════════════════════════════════════════════════════════
// Z-AXIS / BALL COLOR
// ══════════════════════════════════════════════════════════════

BallColor ballColor() {
  if (bBounceCnt >= 2)              return BC_BOUNCE2;
  if (bBounceCnt == 1) {
    if (bZ == 0)                    return BC_BOUNCE2;   // second Z=0 arriving
    return BC_LASTCHANCE;
  }
  if (bZ == 0)                      return BC_BOUNCE1;
  if (bVZ > 0)                      return BC_HIGH;
  return (bZ >= NET_CLEAR_Z) ? BC_HIGH : BC_NETRISK;
}

char ballColorChar() {
  switch (ballColor()) {
    case BC_HIGH:       return 'G';
    case BC_NETRISK:    return 'g';
    case BC_BOUNCE1:    return 'W';
    case BC_LASTCHANCE: return 'r';
    case BC_BOUNCE2:    return 'R';
  }
  return '?';
}

void rollSmash(int8_t &bvz0, int8_t &bvx) {
  bvz0 = SMASH_BVZ0_OPTS[random(3)];
  bvx  = SMASH_BVX_OPTS[random(2)];
}

bool netCleared() {
  return bZ >= NET_CLEAR_Z;
}

// ══════════════════════════════════════════════════════════════
// SECTION DEFLECTION
// ══════════════════════════════════════════════════════════════

int8_t sectionIndex(int8_t paddleCenterY, int8_t contactY) {
  if (contactY < paddleCenterY) return 0;   // top
  if (contactY > paddleCenterY) return 2;   // bot
  return 1;                                  // mid
}

// Sets bVY based on which paddle section was contacted.
// 0=top: 69% down, 30% straight, 1% up
// 1=mid: 50% straight, 25% up, 25% down
// 2=bot: 69% up,   30% straight, 1% down
void deflect(int8_t section) {
  uint8_t r = (uint8_t)random(100);
  switch (section) {
    case 0:
      bVY = (r < 1) ? 1 : (r < 31) ? 0 : -1;
      break;
    case 2:
      bVY = (r < 1) ? -1 : (r < 31) ? 0 : 1;
      break;
    default:   // mid
      bVY = (r < 25) ? -1 : (r < 50) ? 1 : 0;
      break;
  }
}

// ══════════════════════════════════════════════════════════════
// LAUNCH / SPAWN
// ══════════════════════════════════════════════════════════════

void launchBall(HitType type) {
  bType      = type;
  bMoveAccum = 0;
  bBounceCnt = 0;

  switch (type) {
    case HIT_NORMAL:
      bZ   = H_NORMAL;
      bVZ  = NORMAL_BVZ0;
      // bVX already set by caller (sign = direction)
      // bVX magnitude = NORMAL_BVX, but caller set it; keep sign only
      if (bVX > 0) bVX =  NORMAL_BVX;
      else         bVX = -NORMAL_BVX;
      break;

    case HIT_LOB:
      bZ  = H_LOB;
      bVZ = LOB_BVZ0;
      // Lob moves 3 cells per 4 ticks; bVX stores the sign (+1/-1),
      // actual advance handled in tickBall via bMoveAccum.
      bVX = (bVX >= 0) ? 1 : -1;
      break;

    case HIT_SMASH: {
      int8_t vz0, vx;
      rollSmash(vz0, vx);
      bZ  = H_SMASH;
      bVZ = vz0;
      bVX = (bVX >= 0) ? vx : -vx;
      break;
    }
  }
}

void spawnBall() {
  resetPosA();
  resetPosB();
  bX         = (rSrvT == 0) ? BASELINE_A + 2 : BASELINE_B - 2;
  bY         = CH / 2;
  bVX        = (rSrvT == 0) ? 1 : -1;
  bVY        = 0;
  bZ         = H_NORMAL;
  bVZ        = NORMAL_BVZ0;
  bType      = HIT_NORMAL;
  bMoveAccum = 0;
  bBounceCnt = 0;
  rPhase     = RP_SERVE;
}

// ══════════════════════════════════════════════════════════════
// MATCH FLOW
// ══════════════════════════════════════════════════════════════

void startGame() {
  rSA = 0; rSB = 0; rSrv = 2; rSrvT = 0;
  undoTop    = -1;
  srvSlot    = 2;
  srvUsed    = true;
  rallyCount = 0;
  swappedA   = false;
  swappedB   = false;
  mPts[0][0] = mPts[0][1] = mPts[1][0] = mPts[1][1] = 0;
  pAx        = BASELINE_A;
  pBx        = BASELINE_B;
  aAtNet     = false;
  bAtNet     = false;
  qP1a = qP1b = qP2a = qP2b = 0;
  qANetPend = qBNetPend = false;
  gRun      = true;
  lastTick  = millis();
  st        = ST_GAME;
  setFlags(0, false);
  audio(F("MATCH_START"));
  initTFT();
  drawCourtFrameTFT();
  drawScoreTFT();
  spawnBall();
  pGame();
}

void applyMoves() {
  auto clamp = [](int8_t v, int8_t lo, int8_t hi) -> int8_t {
    return v < lo ? lo : (v > hi ? hi : v);
  };
  const int8_t yLo = (int8_t)PAD_HALF;
  const int8_t yHi = (int8_t)(CH - 1 - PAD_HALF);
  p1aY = clamp((int8_t)(p1aY + qP1a), yLo, yHi);
  p1bY = clamp((int8_t)(p1bY + qP1b), yLo, yHi);
  p2aY = clamp((int8_t)(p2aY + qP2a), yLo, yHi);
  p2bY = clamp((int8_t)(p2bY + qP2b), yLo, yHi);
  if (qANetPend) { aAtNet = !aAtNet; pAx = aAtNet ? NETPOS_A : BASELINE_A; }
  if (qBNetPend) { bAtNet = !bAtNet; pBx = bAtNet ? NETPOS_B : BASELINE_B; }
  qP1a = qP1b = qP2a = qP2b = 0;
  qANetPend = qBNetPend = false;
}

// ── Helpers for hitbox / player resolution ─────────────────────

// Which paddle section (0/1/2) did the ball contact on team A?
// Checks both players; returns section of the one covering bY.
static int8_t contactSectionA() {
  if (bY >= p1aY - PAD_HALF && bY <= p1aY + PAD_HALF)
    return sectionIndex(p1aY, bY);
  return sectionIndex(p1bY, bY);
}

static int8_t contactSectionB() {
  if (bY >= p2aY - PAD_HALF && bY <= p2aY + PAD_HALF)
    return sectionIndex(p2aY, bY);
  return sectionIndex(p2bY, bY);
}

// Which player index (P[] index) on team A is contacting the ball?
static int8_t contactPlayerA() {
  if (bY >= p1aY - PAD_HALF && bY <= p1aY + PAD_HALF) return T[selA].p1;
  return T[selA].p2;
}

static int8_t contactPlayerB() {
  if (bY >= p2aY - PAD_HALF && bY <= p2aY + PAD_HALF) return T[selB].p1;
  return T[selB].p2;
}

// ── tickBall ───────────────────────────────────────────────────

void tickBall() {
  applyMoves();

  // ── Z physics (apply every tick) ───────────────────────────
  bVZ -= GRAVITY;
  bZ  += bVZ;

  if (bZ <= GROUND_Z) {
    bZ = GROUND_Z;

    if (bBounceCnt == 0) {
      // First bounce
      bBounceCnt = 1;
      bool outBounce = !inBoundsX(bX) || !inBoundsY(bY);
      if (outBounce) {
        Serial.println(F("[FAULT] Bounce out of bounds"));
        audio(F("FAULT_BOUNCE_OUT"));
        resolvePt(rSrvT == 0 ? 1 : 0);
        return;
      }
      Serial.print(F("[BOUNCE1] Z=0 at (")); Serial.print(bX); Serial.print(','); Serial.print(bY); Serial.println(')');
      audio(F("BOUNCE1"));
      // Reflect Z velocity for the ball to continue in a shallow arc
      bVZ = bVZ < 0 ? -bVZ / 2 : 2;   // small upward kick so it rolls a tick
      rPhase = RP_FREE;                 // after first bounce, free play

    } else if (bBounceCnt == 1) {
      // Second bounce — point over
      bBounceCnt = 2;
      bool outBounce = !inBoundsX(bX) || !inBoundsY(bY);
      Serial.println(F("[BOUNCE2] Point over"));
      audio(F("BOUNCE2"));
      // Whichever side the ball is on, the other team wins the rally.
      // Ball on A side (bX < NET_X) → A failed to return → B wins.
      uint8_t loser = (bX < NET_X) ? 0 : 1;
      if (outBounce) loser = (bX < NET_X) ? 0 : 1;  // same logic
      resolvePt(loser == 0 ? 1 : 0);
      return;
    }
  }

  // ── X movement (type-dependent) ────────────────────────────
  int8_t nx = bX;
  if (bType == HIT_LOB) {
    bMoveAccum++;
    if (bMoveAccum >= LOB_BVX_DEN) {
      bMoveAccum = 0;
      // advance LOB_BVX_NUM cells, one at a time, checking collisions
      for (uint8_t step = 0; step < LOB_BVX_NUM; step++) {
        nx += bVX;
        // handle collisions inline per step so we don't overshoot
        // (full collision check done after loop; break on event)
      }
    }
    // else: no X movement this tick
  } else {
    nx = bX + bVX;
  }

  int8_t ny = bY + bVY;

  // ── Y clamp (in-bounds chase zone: 0..CH-1) ────────────────
  if (ny < 0)      ny = 0;
  if (ny >= CH)    ny = CH - 1;

  // ── Net crossing check ─────────────────────────────────────
  bool crossesNet = (bVX > 0 && bX < NET_X && nx >= NET_X) ||
                    (bVX < 0 && bX > NET_X && nx <= NET_X);
  if (crossesNet && !netCleared()) {
    Serial.println(F("[FAULT] Net"));
    audio(F("FAULT_NET"));
    // Side that hit last caused the fault
    uint8_t faultTeam = (bVX > 0) ? 0 : 1;
    resolvePt(faultTeam == 0 ? 1 : 0);
    return;
  }

  // ── Outermost edge = unreachable ───────────────────────────
  if (atOutermostEdge(nx, ny) && bBounceCnt < 2) {
    Serial.println(F("[FAULT] Unreachable edge"));
    audio(F("FAULT_EDGE"));
    uint8_t side = (nx <= 0) ? 0 : 1;   // ball at A edge = A couldn't return
    resolvePt(side == 0 ? 1 : 0);
    return;
  }

  // ── Team A paddle ──────────────────────────────────────────
  if (bVX < 0 && nx <= pAx && bX > pAx) {
    if (paddleCoversY_A(ny)) {
      // Kitchen volley fault
      if (inKitchenA(pAx) && bBounceCnt == 0) {
        Serial.println(F("[FAULT] Kitchen volley A"));
        audio(F("FAULT_KITCHEN"));
        resolvePt(1); return;
      }
      // First-bounce rule: receiving team must let serve bounce first
      if (rPhase == RP_SERVE) {
        Serial.println(F("[FAULT] Must let serve bounce - A"));
        audio(F("FAULT_NOBOUNCE"));
        resolvePt(1); return;
      }
      // Valid hit
      int8_t sec = contactSectionA();
      int8_t pi  = contactPlayerA();
      HitType ht = (pi >= 0 && P[pi].active) ? P[pi].section[sec] : HIT_NORMAL;
      deflect(sec);
      bVX = 1;   // set direction before launchBall so it can preserve sign
      launchBall(ht);
      nx = pAx + 1;
      audio(F("HIT"));
      Serial.print(F("[HIT-A] sec=")); Serial.print(sec);
      Serial.print(F(" type=")); Serial.println((int)ht);
    } else {
      // Ball past paddle without contact
      resolvePt(1); return;
    }
  }

  // ── Team B paddle ──────────────────────────────────────────
  if (bVX > 0 && nx >= pBx && bX < pBx) {
    if (paddleCoversY_B(ny)) {
      if (inKitchenB(pBx) && bBounceCnt == 0) {
        Serial.println(F("[FAULT] Kitchen volley B"));
        audio(F("FAULT_KITCHEN"));
        resolvePt(0); return;
      }
      if (rPhase == RP_SERVE || rPhase == RP_FIRST_BOUNCE) {
        // Receiving team (B when A serves) must let it bounce once
        if (rPhase == RP_FIRST_BOUNCE && bBounceCnt == 0) {
          Serial.println(F("[FAULT] Must let serve bounce - B"));
          audio(F("FAULT_NOBOUNCE"));
          resolvePt(0); return;
        }
      }
      int8_t sec = contactSectionB();
      int8_t pi  = contactPlayerB();
      HitType ht = (pi >= 0 && P[pi].active) ? P[pi].section[sec] : HIT_NORMAL;
      deflect(sec);
      bVX = -1;
      launchBall(ht);
      nx = pBx - 1;
      audio(F("HIT"));
      Serial.print(F("[HIT-B] sec=")); Serial.print(sec);
      Serial.print(F(" type=")); Serial.println((int)ht);
    } else {
      resolvePt(0); return;
    }
  }

  // ── Commit position ───────────────────────────────────────
  bX = nx;
  bY = ny;

  // ── TFT redraw ────────────────────────────────────────────
  clearCourtTFT();
  drawPaddlesTFT();
  drawBallTFT(bX, bY);
  drawScoreTFT();

  pGame();   // serial court
}

// ══════════════════════════════════════════════════════════════
// SNAP / UNDO / RESOLVE / END
// ══════════════════════════════════════════════════════════════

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
    // Serving team wins the rally → score + swap
    if (rSrvT == 0) rSA = (uint8_t)ALU_add(rSA, 1);
    else            rSB = (uint8_t)ALU_add(rSB, 1);

    mPts[rSrvT][srvSlot - 1]++;

    if (rSrvT == 0) swappedA = !swappedA;
    else            swappedB = !swappedB;

    bool win = ALU_win(rSA, rSB);
    setFlags(rSrvT == 0 ? (int)rSA : (int)rSB, win);
    audio(F("POINT")); pScore();
    if (win) { gRun = false; endMatch(rSrvT); return; }

  } else {
    // Receiving team wins the rally → side-out or second-server
    if (!srvUsed) {
      srvUsed = true;
      rSrv    = 2;
      srvSlot = (srvSlot == 1) ? 2 : 1;
      setFlags(0, false);
      audio(F("SECOND_SERVER"));
    } else {
      rSrvT   = (rSrvT == 0) ? 1 : 0;
      rSrv    = 1;
      srvSlot = (rSrvT == 0) ? (swappedA ? 1 : 2)
                               : (swappedB ? 1 : 2);
      srvUsed = false;
      setFlags(0, false);
      audio(F("SIDE_OUT"));
    }
    pScore();
  }

  spawnBall();
  clearCourtTFT();
  drawPaddlesTFT();
  drawBallTFT(bX, bY);
  drawScoreTFT();
  pGame();
}

void endMatch(uint8_t wt) {
  int8_t wti = (wt == 0) ? selA : selB;
  int8_t lti = (wt == 0) ? selB : selA;
  T[wti].wins++;
  T[lti].losses++;

  for (int t = 0; t < 2; t++) {
    int8_t ti = (t == 0) ? selA : selB;
    for (int s = 0; s < 2; s++) {
      int8_t pi = (s == 0) ? T[ti].p1 : T[ti].p2;
      if (pi < 0 || !P[pi].active) continue;
      P[pi].careerPts += mPts[t][s];
      P[pi].played++;
      if (mPts[t][s] > P[pi].highScore) P[pi].highScore = (uint8_t)mPts[t][s];
    }
  }

  H[histHead].valid    = true;
  strncpy(H[histHead].tA, T[selA].name, NAME_LEN);
  strncpy(H[histHead].tB, T[selB].name, NAME_LEN);
  H[histHead].sA       = rSA;
  H[histHead].sB       = rSB;
  H[histHead].aWon     = (wt == 0);
  H[histHead].rallyCnt = rallyCount;
  histHead = (histHead + 1) % MAX_HIST;
  if (histCnt < MAX_HIST) histCnt++;

  saveAll();
  fOV = true; pFlags();
  audio(F("WIN"));

  // Win screen on TFT: clear everything and print winner
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(10, 30);
  tft.print(F("WINNER"));
  tft.setCursor(10, 55);
  tft.setTextColor(ST77XX_WHITE);
  tft.print(T[wti].name);
  tft.setTextSize(1);
  tft.setCursor(10, 90);
  tft.print(rSA); tft.print(F(" - ")); tft.print(rSB);

  st = ST_WIN;
  pWin(wt);
}