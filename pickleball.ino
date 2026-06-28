// ================================================================
// PICKLEBALL SCORING SYSTEM — SERIAL PROTOTYPE v2
// Arduino Uno | 115200 baud | Line ending: Newline
//
// GAME CONTROLS:
//   Team A  : W/S = P1 up/down   E/D = P2 up/down   Q = net toggle
//   Team B  : I/K = P3 up/down   O/L = P4 up/down   Y = net toggle
//   Always  : U = Undo   R = Reset
//   Menu    : W/S = nav   E = confirm   B = back
//
// HARDWARE SWAP NOTES:
//   pScore()      -> 74HC595 shiftOut
//   pFlags()      -> MCP23017 digitalWrite
//   audio()       -> DFPlayer serial command
//   display funcs -> ILI9341 TFT draw calls
//   saveAll/loadAll -> 24LC256 I2C EEPROM
// ================================================================

#include <EEPROM.h>

// ── COURT ──────────────────────────────────────────────────────
#define CW          33
#define CH           9
#define NET_X       16
#define NVZ_HALF     4
#define NVZ_L_START (NET_X - NVZ_HALF)
#define NVZ_R_END   (NET_X + NVZ_HALF)
#define BASELINE_A   2
#define NETPOS_A    (NET_X - 2)
#define BASELINE_B  (CW - 3)
#define NETPOS_B    (NET_X + 2)
#define PAD_HALF     1

// ── TIMING ─────────────────────────────────────────────────────
#define BALL_MS     1000UL

// ── LIMITS ─────────────────────────────────────────────────────
#define MAX_TEAMS   10
#define MAX_PLAYERS 20
#define NAME_LEN    11
#define MAX_HIST     5
#define WIN_SCORE   11
#define WIN_LEAD     2
#define UNDO_DEPTH  10

// ── OPCODES ────────────────────────────────────────────────────
#define OP_UP   0x01
#define OP_DN   0x02
#define OP_SEL  0x03
#define OP_BCK  0x04
#define OP_UND  0x05
#define OP_RST  0x06
#define OP_P1AU 0x07
#define OP_P1AD 0x08
#define OP_P2AU 0x09
#define OP_P2AD 0x0A
#define OP_ANET 0x0B
#define OP_P3AU 0x0C
#define OP_P3AD 0x0D
#define OP_P4AU 0x0E
#define OP_P4AD 0x0F
#define OP_BNET 0x10
#define OP_BAD  0xFF

// ── STATES ─────────────────────────────────────────────────────
enum State {
  ST_MENU,
  ST_TEAMS, ST_DETAIL,
  ST_ADD_TN, ST_ADD_P1, ST_ADD_P2,
  ST_EDT_TN, ST_EDT_P1, ST_EDT_P2,
  ST_REASSIGN, ST_DEL_CONF,
  ST_LB_T, ST_LB_P,
  ST_HIST, ST_HIST_DET,
  ST_SET_A, ST_SET_B,
  ST_GAME, ST_WIN, ST_RST_CONF
};

enum RallyPhase { RP_SERVE, RP_FIRST_BOUNCE, RP_FREE };

// ── STRUCTS ────────────────────────────────────────────────────
struct Player {
  char     name[NAME_LEN];
  int8_t   teamIdx;
  uint16_t careerPts;
  uint8_t  highScore;
  uint8_t  played;
  bool     active;
};

struct Team {
  char    name[NAME_LEN];
  uint8_t wins, losses;
  int8_t  p1, p2;
  bool    active;
};

struct MatchRec {
  char     tA[NAME_LEN], tB[NAME_LEN];
  uint8_t  sA, sB;
  uint16_t rallyCnt;
  bool     aWon, valid;
};

struct Snap { uint8_t sA, sB, srv, srvT, srvS; bool swpA, swpB, srvU; };  // srvS added

// ── EEPROM ─────────────────────────────────────────────────────
#define EEPROM_MAGIC 0xAB
#define EEPROM_VER   0x03

// ── DATA ───────────────────────────────────────────────────────
Team     T[MAX_TEAMS];
Player   P[MAX_PLAYERS];
MatchRec H[MAX_HIST];
Snap     undoStk[UNDO_DEPTH];

int8_t  undoTop  = -1;
int8_t  histHead = 0;
uint8_t histCnt  = 0;
int8_t  histDet  = -1;

// ── UI STATE ───────────────────────────────────────────────────
State  st  = ST_MENU;
int8_t cur = 0;
int8_t selA = -1, selB = -1;
int8_t detT = -1;
int8_t editT = -1, editP = -1;
bool   reassignP1 = true;
bool   swappedA = false;   // false: P1=left(top) P2=right(btm,serves); true: swapped
bool   swappedB = false;   // false: P1=left(btm) P2=right(top,serves); true: swapped

// ── CPU REGISTERS ──────────────────────────────────────────────
uint8_t rSA = 0, rSB = 0;
uint8_t rSrv = 2, rSrvT = 0;
uint8_t srvSlot = 2;   // ← roster identity (1=P1, 2=P2) of current server; rSrv is just the "1st/2nd serve of this term" label, no longer tied to a fixed player

// ── STATUS FLAGS ───────────────────────────────────────────────
bool fZ = false, fOV = false, fN = false;

// ── MATCH POINT ATTRIBUTION [team: 0=A 1=B][srvSlot-1, i.e. roster P1/P2] ─
uint8_t mPts[2][2];

// ── TEXT INPUT ─────────────────────────────────────────────────
char    ibuf[NAME_LEN];
uint8_t ilen = 0;
bool    iMode = false;
char    tmpTN[NAME_LEN], tmpP1[NAME_LEN];

// ── PADDLES ────────────────────────────────────────────────────
int8_t p1aY = 2, p1bY = 6;
int8_t p2aY = 6, p2bY = 2;
int8_t pAx = BASELINE_A;
int8_t pBx = BASELINE_B;
bool   aAtNet = false, bAtNet = false;

// ── QUEUED MOVES (buffered per tick) ───────────────────────────
int8_t qP1a = 0, qP1b = 0;
int8_t qP2a = 0, qP2b = 0;
bool   qANetPend = false, qBNetPend = false;

// ── BALL ───────────────────────────────────────────────────────
int8_t  bX, bY, bVX, bVY;
bool    gRun = false;
unsigned long lastTick = 0;

// ── RULE STATE ─────────────────────────────────────────────────
RallyPhase rPhase = RP_FREE;
bool       ballBouncedSinceHit = false;
bool     srvUsed  = true;   // true = 2nd server is up (or game-start single); false = 1st server still to go
uint16_t rallyCount = 0;

// ── HELPERS ────────────────────────────────────────────────────
int8_t teamCount() {
  int8_t n = 0;
  for (int i = 0; i < MAX_TEAMS; i++) if (T[i].active) n++;
  return n;
}

int8_t nthTeam(int8_t n) {
  int8_t c = 0;
  for (int i = 0; i < MAX_TEAMS; i++)
    if (T[i].active) { if (c == n) return i; c++; }
  return -1;
}

void sep() { Serial.println(F("================================")); }
void lin() { Serial.println(F("--------------------------------")); }
void clr() { for (int i = 0; i < 20; i++) Serial.println(); }

// ── EEPROM SAVE / LOAD ─────────────────────────────────────────
void saveAll() {
  EEPROM.update(0, (uint8_t)EEPROM_MAGIC);
  EEPROM.update(1, (uint8_t)EEPROM_VER);
  int addr = 2;
  for (int i = 0; i < MAX_TEAMS;   i++) { EEPROM.put(addr, T[i]); addr += sizeof(Team);     }
  for (int i = 0; i < MAX_PLAYERS; i++) { EEPROM.put(addr, P[i]); addr += sizeof(Player);   }
  for (int i = 0; i < MAX_HIST;    i++) { EEPROM.put(addr, H[i]); addr += sizeof(MatchRec); }
  EEPROM.update(addr, (uint8_t)histHead); addr++;
  EEPROM.update(addr, histCnt);
  Serial.println(F("[EEPROM] Saved"));
}

void loadAll() {
  if (EEPROM.read(0) != EEPROM_MAGIC || EEPROM.read(1) != EEPROM_VER) {
    Serial.println(F("[EEPROM] No valid save - starting fresh")); return;
  }
  int addr = 2;
  for (int i = 0; i < MAX_TEAMS;   i++) { EEPROM.get(addr, T[i]); addr += sizeof(Team);     }
  for (int i = 0; i < MAX_PLAYERS; i++) { EEPROM.get(addr, P[i]); addr += sizeof(Player);   }
  for (int i = 0; i < MAX_HIST;    i++) { EEPROM.get(addr, H[i]); addr += sizeof(MatchRec); }
  histHead = (int8_t)EEPROM.read(addr); addr++;
  histCnt  = EEPROM.read(addr);
  Serial.println(F("[EEPROM] Loaded"));
}

// ── AUDIO ──────────────────────────────────────────────────────
void audio(const __FlashStringHelper* e) {
  Serial.print(F("[AUDIO] ")); Serial.println(e);
}

// ── 7-SEG SIMULATION ───────────────────────────────────────────
void pScore() {
  Serial.print(F("[7SEG] "));
  if (rSA < 10) Serial.print('0'); Serial.print(rSA);
  Serial.print(F(" | S:")); Serial.print(rSrv);
  Serial.print(F(" | "));
  if (rSB < 10) Serial.print('0'); Serial.println(rSB);
}

// ── FLAGS ──────────────────────────────────────────────────────
void pFlags() {
  Serial.print(F("[FLAGS] Z=")); Serial.print(fZ  ? '1' : '0');
  Serial.print(F(" OV="));      Serial.print(fOV ? '1' : '0');
  Serial.print(F(" N="));       Serial.println(fN  ? '1' : '0');
}

void setFlags(int val, bool win) {
  fZ = (val == 0); fOV = win; fN = (val < 0); pFlags();
}

// ── ALU ────────────────────────────────────────────────────────
int  ALU_add(int a, int b) { return a + b; }
int  ALU_sub(int a, int b) { return a - b; }
bool ALU_win(uint8_t sA, uint8_t sB) {
  int hi   = sA > sB ? sA : sB;
  int diff = sA > sB ? ALU_sub(sA, sB) : ALU_sub(sB, sA);
  return hi >= WIN_SCORE && diff >= WIN_LEAD;
}

// ── SETUP ──────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  for (int i = 0; i < MAX_TEAMS;   i++) { T[i].active = false; T[i].p1 = -1; T[i].p2 = -1; }
  for (int i = 0; i < MAX_PLAYERS; i++) { P[i].active = false; }
  for (int i = 0; i < MAX_HIST;    i++) { H[i].valid  = false; }
  loadAll();
  audio(F("BOOT"));
  pMenu();
}

// ── LOOP ───────────────────────────────────────────────────────
void loop() {
  if (st == ST_GAME && gRun) {
    if (millis() - lastTick >= BALL_MS) {
      lastTick = millis();
      tickBall();
    }
  }
  if (!Serial.available()) return;
  char c = Serial.read();

  if (iMode) {
    if (c == '\r') return;
    if (c == '\n') {
      ibuf[ilen] = '\0'; iMode = false; Serial.println(); onText();
    } else if ((c == 8 || c == 127) && ilen > 0) {
      ilen--; Serial.print(F("\b \b"));
    } else if (ilen < NAME_LEN - 1 && c >= 32 && c <= 126) {
      ibuf[ilen++] = c; Serial.print(c);
    }
    return;
  }

  if (c == '\r' || c == '\n') return;
  uint8_t op = fetch(c);
  decode(op);
}

// ── FETCH ──────────────────────────────────────────────────────
uint8_t fetch(char c) {
  if (c == 'u' || c == 'U') return OP_UND;
  if (c == 'r' || c == 'R') return OP_RST;

  if (st == ST_GAME) {
    switch (c) {
      case 'w': case 'W': return OP_P1AU;
      case 's': case 'S': return OP_P1AD;
      case 'e': case 'E': return OP_P2AU;
      case 'd': case 'D': return OP_P2AD;
      case 'q': case 'Q': return OP_ANET;
      case 'i': case 'I': return OP_P3AU;
      case 'k': case 'K': return OP_P3AD;
      case 'o': case 'O': return OP_P4AU;
      case 'l': case 'L': return OP_P4AD;
      case 'y': case 'Y': return OP_BNET;
      default:             return OP_BAD;
    }
  }

  switch (c) {
    case 'w': case 'W': return OP_UP;
    case 's': case 'S': return OP_DN;
    case 'e': case 'E': return OP_SEL;
    case 'b': case 'B': return OP_BCK;
    default:             return OP_BAD;
  }
}

// ── DECODE / EXECUTE ───────────────────────────────────────────
void decode(uint8_t op) {
  if (op == OP_UND) {
    if (undoTop < 0) {
      fN = true; pFlags(); audio(F("UNDO_FAIL"));
      Serial.println(F("[!] Nothing to undo"));
    } else {
      rSA      = undoStk[undoTop].sA;
      rSB      = undoStk[undoTop].sB;
      rSrv     = undoStk[undoTop].srv;
      rSrvT    = undoStk[undoTop].srvT;
      swappedA = undoStk[undoTop].swpA;
      swappedB = undoStk[undoTop].swpB;
      srvUsed  = undoStk[undoTop].srvU;
      srvSlot  = undoStk[undoTop].srvS;   // ← new
      resetPosA();
      resetPosB();
      undoTop--;
      setFlags(0, false); audio(F("UNDO")); pScore();
      if (st == ST_GAME) pGame();
    }
    return;
  }
  if (op == OP_RST && st == ST_GAME) {
    st = ST_RST_CONF;
    Serial.println(F("--- RESET SCORES? E=Yes  B=No ---"));
    return;
  }
  if (op == OP_BAD) return;

  switch (st) {
    case ST_MENU:     execMenu(op);     break;
    case ST_TEAMS:    execTeams(op);    break;
    case ST_DETAIL:   execDetail(op);   break;
    case ST_REASSIGN: execReassign(op); break;
    case ST_DEL_CONF: execDelConf(op);  break;
    case ST_LB_T:     execLBT(op);      break;
    case ST_LB_P:     execLBP(op);      break;
    case ST_HIST:     execHist(op);     break;
    case ST_HIST_DET: execHistDet(op);  break;
    case ST_SET_A:    execSetA(op);     break;
    case ST_SET_B:    execSetB(op);     break;
    case ST_GAME:     execGame(op);     break;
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
        if (teamCount() < 2) { Serial.println(F("[!] Register 2+ teams first")); return; }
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
    if (cur == tc) { st = ST_ADD_TN; ilen = 0; iMode = true; Serial.print(F("Team name: ")); }
    else           { detT = nthTeam(cur); cur = 0; st = ST_DETAIL; pDetail(detT); }
  }
  if (op == OP_BCK) { st = ST_MENU; cur = 0; pMenu(); }
}

void execDetail(uint8_t op) {
  if (op == OP_UP) { cur = (cur + 5) % 6; pDetail(detT); return; }
  if (op == OP_DN) { cur = (cur + 1) % 6; pDetail(detT); return; }
  if (op == OP_SEL) {
    switch (cur) {
      case 0: editT=detT; st=ST_EDT_TN; ilen=0; iMode=true; Serial.print(F("New team name: ")); break;
      case 1: editT=detT; editP=T[detT].p1; st=ST_EDT_P1; ilen=0; iMode=true; Serial.print(F("New P1 name: ")); break;
      case 2: editT=detT; editP=T[detT].p2; st=ST_EDT_P2; ilen=0; iMode=true; Serial.print(F("New P2 name: ")); break;
      case 3: editP=T[detT].p1; reassignP1=true;  st=ST_REASSIGN; cur=0; pPick(true); break;
      case 4: editP=T[detT].p2; reassignP1=false; st=ST_REASSIGN; cur=0; pPick(true); break;
      case 5: editT=detT; st=ST_DEL_CONF; Serial.println(F("Delete team+players+history? E=Yes B=No")); break;
    }
  }
  if (op == OP_BCK) { st = ST_TEAMS; cur = 0; pTeams(); }
}

void execReassign(uint8_t op) {
  int8_t tc = teamCount();
  if (op == OP_UP) { cur = (cur - 1 + tc) % tc; pPick(true); return; }
  if (op == OP_DN) { cur = (cur + 1) % tc; pPick(true); return; }
  if (op == OP_SEL) {
    int8_t nt = nthTeam(cur);
    if (nt == P[editP].teamIdx)          { Serial.println(F("[!] Same team")); return; }
    if (T[nt].p1 >= 0 && T[nt].p2 >= 0) { Serial.println(F("[!] Target team full")); return; }
    int8_t ot = P[editP].teamIdx;
    if (ot >= 0) { if (T[ot].p1 == editP) T[ot].p1 = -1; else T[ot].p2 = -1; }
    if (T[nt].p1 < 0) T[nt].p1 = editP; else T[nt].p2 = editP;
    P[editP].teamIdx = nt;
    saveAll();
    Serial.println(F("[OK] Reassigned"));
    st = ST_DETAIL; cur = reassignP1 ? 3 : 4; pDetail(detT);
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
    st = ST_TEAMS; cur = 0; pTeams();
  }
  if (op == OP_BCK) { st = ST_DETAIL; cur = 5; pDetail(detT); }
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
    if (pick == selA) { Serial.println(F("[!] Cannot pick same team")); return; }
    selB = pick; startGame();
  }
  if (op == OP_BCK) { selA = -1; st = ST_SET_A; cur = 0; pPick(false); }
}

void execGame(uint8_t op) {
  switch (op) {
    case OP_P1AU: if (qP1a == 0) qP1a = -1; break;
    case OP_P1AD: if (qP1a == 0) qP1a =  1; break;
    case OP_P2AU: if (qP1b == 0) qP1b = -1; break;
    case OP_P2AD: if (qP1b == 0) qP1b =  1; break;
    case OP_ANET: if (!qANetPend) qANetPend = true; break;
    case OP_P3AU: if (qP2a == 0) qP2a = -1; break;
    case OP_P3AD: if (qP2a == 0) qP2a =  1; break;
    case OP_P4AU: if (qP2b == 0) qP2b = -1; break;
    case OP_P4AD: if (qP2b == 0) qP2b =  1; break;
    case OP_BNET: if (!qBNetPend) qBNetPend = true; break;
    default: break;
  }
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
    pAx = BASELINE_A; pBx = BASELINE_B;
    aAtNet = false; bAtNet = false;
    gRun = true;
    fZ = true; fOV = false; fN = false; pFlags();
    audio(F("RESET"));
    spawnBall();
    st = ST_GAME; pGame();
  }
  if (op == OP_BCK) { st = ST_GAME; pGame(); }
}

// ── TEXT CONFIRM ───────────────────────────────────────────────
void onText() {
  if (ilen == 0) { iMode = true; Serial.print(F("Cannot be empty: ")); return; }
  switch (st) {
    case ST_ADD_TN:
      strncpy(tmpTN, ibuf, NAME_LEN);
      st = ST_ADD_P1; ilen = 0; iMode = true; Serial.print(F("Player 1 name: "));
      break;
    case ST_ADD_P1:
      strncpy(tmpP1, ibuf, NAME_LEN);
      st = ST_ADD_P2; ilen = 0; iMode = true; Serial.print(F("Player 2 name: "));
      break;
    case ST_ADD_P2: {
      int8_t ti = -1, pi1 = -1, pi2 = -1;
      for (int i = 0; i < MAX_TEAMS   && ti  < 0; i++) if (!T[i].active) ti  = i;
      for (int i = 0; i < MAX_PLAYERS && pi1 < 0; i++) if (!P[i].active) pi1 = i;
      for (int i = pi1+1; i < MAX_PLAYERS && pi2 < 0; i++) if (!P[i].active) pi2 = i;
      if (ti < 0 || pi1 < 0 || pi2 < 0) {
        Serial.println(F("[!] Limit reached")); st = ST_TEAMS; cur = 0; pTeams(); break;
      }
      strncpy(T[ti].name, tmpTN, NAME_LEN);
      T[ti].wins = 0; T[ti].losses = 0; T[ti].p1 = pi1; T[ti].p2 = pi2; T[ti].active = true;
      strncpy(P[pi1].name, tmpP1, NAME_LEN);
      P[pi1].teamIdx = ti; P[pi1].careerPts = 0; P[pi1].highScore = 0; P[pi1].played = 0; P[pi1].active = true;
      strncpy(P[pi2].name, ibuf, NAME_LEN);
      P[pi2].teamIdx = ti; P[pi2].careerPts = 0; P[pi2].highScore = 0; P[pi2].played = 0; P[pi2].active = true;
      saveAll();
      audio(F("CONFIRM")); Serial.println(F("[OK] Team registered"));
      st = ST_TEAMS; cur = 0; pTeams();
      break;
    }
    case ST_EDT_TN:
      strncpy(T[editT].name, ibuf, NAME_LEN);
      saveAll(); Serial.println(F("[OK] Updated"));
      st = ST_DETAIL; cur = 0; pDetail(editT); break;
    case ST_EDT_P1:
      strncpy(P[editP].name, ibuf, NAME_LEN);
      saveAll(); Serial.println(F("[OK] Updated"));
      st = ST_DETAIL; cur = 1; pDetail(editT); break;
    case ST_EDT_P2:
      strncpy(P[editP].name, ibuf, NAME_LEN);
      saveAll(); Serial.println(F("[OK] Updated"));
      st = ST_DETAIL; cur = 2; pDetail(editT); break;
    default: break;
  }
}

// ── GAME ENGINE ────────────────────────────────────────────────

// ── CANONICAL POSITIONING ──────────────────────────────────────
// Snaps a team's paddles back to their official starting rows.
// Which paddle lands on top vs bottom is decided purely by that
// team's swap flag — mid-rally drift from manual movement is wiped
// out every time this runs, so positions never desync from the flag.
void resetPosA() {
  if (!swappedA) { p1aY = 2; p1bY = 6; }
  else           { p1aY = 6; p1bY = 2; }
}

void resetPosB() {
  if (!swappedB) { p2aY = 6; p2bY = 2; }
  else           { p2aY = 2; p2bY = 6; }
}

void spawnBall() {
  resetPosA();
  resetPosB();
  bX = CW / 2; bY = CH / 2;
  bVX = (rSrvT == 0) ? 1 : -1;
  bVY = 1;
  rPhase = RP_SERVE;
  ballBouncedSinceHit = false;
}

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

void startGame() {
  rSA = 0; rSB = 0; rSrv = 2; rSrvT = 0; undoTop = -1;
  srvSlot  = 2;       // canonical start: P2 occupies the right-side court
  srvUsed  = true;    // ← game starts with only one serve for serving team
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
    undoStk[undoTop].srvS = srvSlot;   // ← new
  }
}

void resolvePt(uint8_t rallyWinner) {
  rallyCount++;
  pushSnap();
  if (rallyWinner == rSrvT) {
    if (rSrvT == 0) rSA = (uint8_t)ALU_add(rSA, 1);
    else            rSB = (uint8_t)ALU_add(rSB, 1);

    mPts[rSrvT][srvSlot - 1]++;   // ← credit the actual serving player, not the term-sequence label

    if (rSrvT == 0) swappedA = !swappedA;
    else            swappedB = !swappedB;
    // position reset now handled by spawnBall() for every rally

    bool win = ALU_win(rSA, rSB);
    setFlags(rSrvT == 0 ? rSA : rSB, win);
    audio(F("POINT")); pScore();
    if (win) { gRun = false; endMatch(rSrvT); return; }
  } else {
    // ── Receiving team wins the rally ──────────────────────────
    if (!srvUsed) {
      // First server of this stint lost → second server steps up, same team.
      // The second server is always the partner of whoever was just serving.
      srvUsed = true;
      rSrv    = 2;
      srvSlot = (srvSlot == 1) ? 2 : 1;
      setFlags(0, false);
      audio(F("SECOND_SERVER"));
    } else {
      // Second server (or game-start single) lost → side-out.
      // A fresh term always starts at "1st serve" — rSrv resets unconditionally.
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

// ── DISPLAY ────────────────────────────────────────────────────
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
  Serial.print(cur==5?F("> "):F("  ")); Serial.println(F("Delete Team"));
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

void pGame() {
  clr();
  pScore();
  Serial.print(F("Rally: ")); Serial.println(rallyCount);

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

  // ── player-name header ──────────────────────────────────────
  // Paddle slot -> player identity is fixed for the whole match (controls
  // never change hands): paddle1(W/S)=P1, paddle2(E/D)=P2, paddle3(I/K)=P1,
  // paddle4(O/L)=P2. A point-swap only moves the Y *value* between the two
  // registers, so whoever currently holds the smaller Y is on top — that's
  // the only check needed, and it reads the exact same registers the
  // on-court markers ('1','2','3','4') are drawn from, so it can't desync.
  int8_t aTopIdx = (p1aY <= p1bY) ? T[selA].p1 : T[selA].p2;
  int8_t aBotIdx = (p1aY <= p1bY) ? T[selA].p2 : T[selA].p1;

  int8_t bTopIdx = (p2aY <= p2bY) ? T[selB].p1 : T[selB].p2;
  int8_t bBotIdx = (p2aY <= p2bY) ? T[selB].p2 : T[selB].p1;

  const char* aTopN = (aTopIdx >= 0 && P[aTopIdx].active) ? P[aTopIdx].name : "---";
  const char* aBotN = (aBotIdx >= 0 && P[aBotIdx].active) ? P[aBotIdx].name : "---";
  const char* bTopN = (bTopIdx >= 0 && P[bTopIdx].active) ? P[bTopIdx].name : "---";
  const char* bBotN = (bBotIdx >= 0 && P[bBotIdx].active) ? P[bBotIdx].name : "---";

  {
    int rowW = CW + 2;
    int sp = rowW - 8 - (int)strlen(aTopN) - (int)strlen(bTopN);
    if (sp < 1) sp = 1;
    Serial.print(F("L - ")); Serial.print(aTopN);
    for (int i = 0; i < sp; i++) Serial.print(' ');
    Serial.print(bTopN); Serial.println(F(" - R"));
  }

  Serial.print('+');
  for (int x = 0; x < CW; x++) {
    if (x == NVZ_L_START || x == NVZ_R_END) Serial.print('K');
    else if (x == NET_X)                    Serial.print('N');
    else                                    Serial.print('-');
  }
  Serial.println('+');

  for (int8_t y = 0; y < CH; y++) {
    Serial.print('|');
    for (int8_t x = 0; x < CW; x++) {
      bool kL  = (x >= NVZ_L_START && x < NET_X);
      bool kR  = (x > NET_X && x <= NVZ_R_END);
      bool a1  = (x==pAx && y>=p1aY-PAD_HALF && y<=p1aY+PAD_HALF);
      bool a2  = (x==pAx && y>=p1bY-PAD_HALF && y<=p1bY+PAD_HALF);
      bool b1  = (x==pBx && y>=p2aY-PAD_HALF && y<=p2aY+PAD_HALF);
      bool b2  = (x==pBx && y>=p2bY-PAD_HALF && y<=p2bY+PAD_HALF);
      bool ctr = (y == CH / 2 && x != NET_X && !(kL || kR));
      if      (x==bX && y==bY) Serial.print('O');
      else if (a1)              Serial.print('1');
      else if (a2)              Serial.print('2');
      else if (b1)              Serial.print('3');
      else if (b2)              Serial.print('4');
      else if (x==NET_X)        Serial.print('|');
      else if (kL || kR)        Serial.print('.');
      else if (ctr)             Serial.print('-');
      else                      Serial.print(' ');
    }
    Serial.println('|');
  }

  Serial.print('+');
  for (int x = 0; x < CW; x++) Serial.print('-');
  Serial.println('+');

{
    int rowW = CW + 2;
    int sp = rowW - 8 - (int)strlen(aBotN) - (int)strlen(bBotN);
    if (sp < 1) sp = 1;
    Serial.print(F("R - ")); Serial.print(aBotN);
    for (int i = 0; i < sp; i++) Serial.print(' ');
    Serial.print(bBotN); Serial.println(F(" - L"));
  }

  Serial.print(F("  ")); Serial.print(T[selA].name);
  int sp = (CW + 2) - (int)strlen(T[selA].name) - (int)strlen(T[selB].name) - 2;
  if (sp < 1) sp = 1;
  for (int s = 0; s < sp; s++) Serial.print(' ');
  Serial.println(T[selB].name);
  Serial.println(F("A: W/S=P1  E/D=P2  Q=net"));
  Serial.println(F("B: I/K=P3  O/L=P4  Y=net"));
  Serial.println(F("U=Undo  R=Reset  .=NVZ  |=Net"));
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