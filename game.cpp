#include "game.h"
#include "globals.h"
#include "hardware.h"
#include "ui.h"
#include "storage.h"

// ── POSITIONING ────────────────────────────────────────────────
void resetPosA() {
  p1aX = READY_A;
  p1bX = READY_A;
  if (!swappedA) { p1aY = 7; p1bY = 14; }
  else           { p1aY = 14; p1bY = 7; }
}

void resetPosB() {
  p2aX = READY_B;
  p2bX = READY_B;
  if (!swappedB) { p2aY = 14; p2bY = 7; }
  else           { p2aY = 7;  p2bY = 14; }
}

// ── BALL ───────────────────────────────────────────────────────
// Serve is always a Normal-arc shot (real pickleball serves are constrained
// underhand shots too) - regardless of the server's per-section hit-type
// assignments, which only apply once the ball is actually in a rally.
void spawnBall() {
  resetPosA();
  resetPosB();
  bX = CW / 2; bY = CH / 2;
  bVXdir = (rSrvT == 0) ? 1 : -1;
  bVXnum = VXNUM_SERVE; bVXden = VXDEN_SERVE; bXAccum = 0;
  bVY = 0;
  bZ  = H_SERVE;
  int16_t vz0;
  rollServe(vz0);
  bVZ = vz0;
  bounces = 0;
  lastBounceInKitchen = false;
  ballLastHitTeam = rSrvT;
  rPhase = RP_SERVE;
}

// ── COURT GEOMETRY ─────────────────────────────────────────────
bool inKitchenA(int8_t x) { return x >= NVZ_L_START && x <= NET_X - 1; }
bool inKitchenB(int8_t x) { return x >= NET_X + 1   && x <= NVZ_R_END; }

bool paddleCoversY(int8_t centerY, int8_t y) {
  return (y >= centerY - PAD_HALF && y <= centerY + PAD_HALF);
}

// ── HIT TYPES / PHYSICS HELPERS ─────────────────────────────────
// top = center-1, mid = center, bot = center+1  (PAD_HALF == 1)
int8_t sectionOf(int8_t centerY, int8_t y) {
  if (y == centerY - PAD_HALF) return 0;  // top
  if (y == centerY + PAD_HALF) return 2;  // bot
  return 1;                                // mid
}

void rollSmash(int16_t &vz0, uint8_t &vxnum) {
  static const int16_t VZ_OPTS[3] = {8, 10, 12};
  static const uint8_t VX_OPTS[2] = {2, 3};
  vz0   = VZ_OPTS[random(0, 3)];
  vxnum = VX_OPTS[random(0, 2)];
}

void rollServe(int16_t &vz0) {
  vz0 = (int16_t)random(VZ0_SERVE_MIN, VZ0_SERVE_MAX + 1);  // random() upper bound is exclusive
}

void applyHitType(uint8_t ht) {
  if (ht == HT_SMASH) {
    int16_t vz0; uint8_t vxnum;
    rollSmash(vz0, vxnum);
    bZ = H_SMASH; bVZ = vz0; bVXnum = vxnum; bVXden = VXDEN_SMASH;
  } else if (ht == HT_LOB) {
    bZ = H_LOB; bVZ = VZ0_LOB; bVXnum = VXNUM_LOB; bVXden = VXDEN_LOB;
  } else { // HT_NORMAL (and default/unassigned)
    bZ = H_NORMAL; bVZ = VZ0_NORMAL; bVXnum = VXNUM_NORMAL; bVXden = VXDEN_NORMAL;
  }
  bXAccum = 0;
}

// Fixed probabilities, independent of hit type. Y grows downward, so
// "up" = -1, "down" = +1.
void rollDeflection(int8_t section) {
  uint8_t r = (uint8_t)random(0, 100);
  if (section == 0) {
    bVY = (r < 70) ? 1 : (r < 99 ? 0 : -1);
  } else if (section == 2) {
    bVY = (r < 70) ? -1 : (r < 99 ? 0 : 1);
  } else {
    bVY = (r < 80) ? 0 : (r < 90 ? -1 : 1);
  }
  bYTickCtr = 0;   // next tick after this hit starts with an xy step
}

void processHit(uint8_t team, int8_t centerY, int8_t ny, int8_t hitterIdx) {
  int8_t  section = sectionOf(centerY, ny);
  uint8_t ht = HT_NORMAL;
  if (hitterIdx >= 0 && hitterIdx < MAX_PLAYERS && P[hitterIdx].active) {
    ht = P[hitterIdx].hitType[section];
  }
  applyHitType(ht);
  rollDeflection(section);
  bVXdir = (team == 0) ? 1 : -1;
  bounces = 0;
  lastBounceInKitchen = false;
  ballLastHitTeam = team;
  if      (rPhase == RP_SERVE)        rPhase = RP_FIRST_BOUNCE;
  else if (rPhase == RP_FIRST_BOUNCE) rPhase = RP_FREE;
  audio(F("HIT"));
}

// ── BALL COLOR STATE ─────────────────────────────────────────────
char ballColorState() {
  if (bounces >= 2) return 'R';
  if (bounces == 1) return (bZ <= 0) ? 'W' : 'r';
  if (bVZ >= 0 || bZ >= NET_THRESHOLD) return 'G';
  return 'g';
}

// ── MATCH FLOW ─────────────────────────────────────────────────
void startGame() {
  rSA = 0; rSB = 0; rSrv = 2; rSrvT = 0; undoTop = -1;
  srvSlot  = 2;       // canonical start: P2 occupies the right-side court
  srvUsed  = true;    // game starts with only one serve for serving team
  rallyCount = 0;
  swappedA = false; swappedB = false;
  mPts[0][0] = mPts[0][1] = mPts[1][0] = mPts[1][1] = 0;
  qP1aY = qP1bY = qP2aY = qP2bY = 0;
  qP1aX = qP1bX = qP2aX = qP2bX = 0;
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
  p1aY = clamp(p1aY + qP1aY, PAD_HALF, (int8_t)(CH - 1 - PAD_HALF));
  p1bY = clamp(p1bY + qP1bY, PAD_HALF, (int8_t)(CH - 1 - PAD_HALF));
  p2aY = clamp(p2aY + qP2aY, PAD_HALF, (int8_t)(CH - 1 - PAD_HALF));
  p2bY = clamp(p2bY + qP2bY, PAD_HALF, (int8_t)(CH - 1 - PAD_HALF));

  p1aX = clamp(p1aX + qP1aX, 0, (int8_t)(NET_X - 1));
  p1bX = clamp(p1bX + qP1bX, 0, (int8_t)(NET_X - 1));
  p2aX = clamp(p2aX + qP2aX, (int8_t)(NET_X + 1), (int8_t)(CW - 1));
  p2bX = clamp(p2bX + qP2bX, (int8_t)(NET_X + 1), (int8_t)(CW - 1));

  qP1aY = qP1bY = qP2aY = qP2bY = 0;
  qP1aX = qP1bX = qP2aX = qP2bX = 0;
}

void tickBall() {
  applyMoves();

  // X step - supports fractional speeds (Lob ~0.75/tick) and multi-cell
  // steps (Smash 2-3/tick) via an accumulator.
  int8_t nx = bX;
  bXAccum += (int8_t)bVXnum;
  while (bXAccum >= (int8_t)bVXden) {
    bXAccum -= (int8_t)bVXden;
    nx += bVXdir;
  }

  int8_t ny = bY;
    if (bVY != 0) {
      if (bYTickCtr == 0) {
        ny = bY + bVY;   // xy tick
      }
      bYTickCtr = (bYTickCtr + 1) % 3;   // 0=xy, 1=x-only, 2=x-only, repeat
    }
  // Bias diagonal trajectories toward X: after the diagonal step, take one
  // extra X-only step, so deflected shots flatten to a 2:1 X:Y ratio instead
  // of a pure 45° diagonal. Applies uniformly to Normal/Lob/Smash/Serve.
  if (bVY != 0) {
    nx += bVXdir;
  }

  bVZ -= GRAVITY;
  int16_t newZ = bZ + bVZ;

  // Net collision: only relevant the tick the ball actually crosses NET_X
  if ((bVXdir ==  1 && nx >= NET_X && bX < NET_X) ||
      (bVXdir == -1 && nx <= NET_X && bX > NET_X)) {
    if (newZ < NET_THRESHOLD) {
      Serial.println(F("[FAULT] Hit net"));
      audio(F("FAULT_NET"));
      resolvePt(ballLastHitTeam == 0 ? 1 : 0);
      return;
    }
  }

// Y outermost boundary reached while still airborne & unreturned = fault
  if (ny < 0 || ny >= CH) {
    Serial.println(F("[FAULT] Unreachable - Y boundary"));
    if (bounces == 0) resolvePt(ballLastHitTeam == 0 ? 1 : 0);  // never bounced - hitter's fault
    else              resolvePt(ballLastHitTeam);               // already bounced legally - receiver's fault
    return;
  }

  // Team A paddle zone - each paddle has its own X now, so check whichever
  // one the ball reaches first (larger X = closer to net = hit first).
  if (bVXdir == -1) {
    int8_t idxOrder[2] = { 0, 1 };            // 0=p1a, 1=p1b
    if (p1bX > p1aX) { idxOrder[0] = 1; idxOrder[1] = 0; }

    for (int8_t k = 0; k < 2; k++) {
      bool   isA = (idxOrder[k] == 0);
      int8_t px  = isA ? p1aX : p1bX;
      int8_t py  = isA ? p1aY : p1bY;

      if (nx <= px && paddleCoversY(py, ny)) {
        if (inKitchenA(px) && bZ > 0 && !lastBounceInKitchen) {
          Serial.println(F("[FAULT] Kitchen volley - Team A"));
          resolvePt(1); return;
        }
        if ((rPhase == RP_SERVE || rPhase == RP_FIRST_BOUNCE) && bounces == 0) {
          Serial.println(F("[FAULT] Two-bounce violated - Team A"));
          resolvePt(1); return;
        }
        int8_t hitterIdx = isA ? T[selA].p1 : T[selA].p2;
        processHit(0, py, ny, hitterIdx);
        nx = px + 1;
        break;
      }
    }
  }

  // Team B paddle zone (mirrors A)
  if (bVXdir == 1) {
    int8_t idxOrder[2] = { 0, 1 };            // 0=p2a, 1=p2b
    if (p2bX < p2aX) { idxOrder[0] = 1; idxOrder[1] = 0; }

    for (int8_t k = 0; k < 2; k++) {
      bool   isA = (idxOrder[k] == 0);
      int8_t px  = isA ? p2aX : p2bX;
      int8_t py  = isA ? p2aY : p2bY;

      if (nx >= px && paddleCoversY(py, ny)) {
        if (inKitchenB(px) && bZ > 0 && !lastBounceInKitchen) {
          Serial.println(F("[FAULT] Kitchen volley - Team B"));
          resolvePt(0); return;
        }
        if ((rPhase == RP_SERVE || rPhase == RP_FIRST_BOUNCE) && bounces == 0) {
          Serial.println(F("[FAULT] Two-bounce violated - Team B"));
          resolvePt(0); return;
        }
        int8_t hitterIdx = isA ? T[selB].p1 : T[selB].p2;
        processHit(1, py, ny, hitterIdx);
        nx = px - 1;
        break;
      }
    }
  }

// X outermost boundary reached while still airborne & unreturned = fault
  if (nx < 0 || nx >= CW) {
    Serial.println(F("[FAULT] Unreachable - X boundary"));
    if (bounces == 0) resolvePt(ballLastHitTeam == 0 ? 1 : 0);  // never bounced - hitter's fault
    else              resolvePt(ballLastHitTeam);               // already bounced legally - receiver's fault
    return;
  }

  // Bounce detection (Z = 0)
  if (newZ <= 0 && bVZ < 0) {
    bounces++;

    // Second bounce = receiving side failed to return a ball that already
    // landed legally once. Where THIS bounce lands is irrelevant - the
    // fault already happened the instant nobody touched it after bounce #1.
    if (bounces >= 2) {
      Serial.println(F("[FAULT] Second bounce"));
      resolvePt(ballLastHitTeam);
      return;
    }

    bool inX = (nx >= BASELINE_A && nx <= BASELINE_B);
    bool inY = (ny >= Y_IN_MIN  && ny <= Y_IN_MAX);
    lastBounceInKitchen = inKitchenA(nx) || inKitchenB(nx);   // only ever relevant on bounce #1
    if (!inX || !inY) {
      Serial.println(F("[FAULT] Landed out of bounds"));
      resolvePt(ballLastHitTeam == 0 ? 1 : 0);
      return;
    }

    newZ = 0;
    bVZ  = BOUNCE_REBOUND_VZ;
  }

  bX = nx; bY = ny; bZ = newZ;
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