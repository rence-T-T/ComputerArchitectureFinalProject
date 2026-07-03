#include "globals.h"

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
bool   swappedA = false;
bool   swappedB = false;

// ── HIT-TYPE ASSIGNMENT SCREEN ─────────────────────────────────
int8_t htPlayer = -1;
int8_t htCur = 0;
int8_t htChainPlayer2 = -1;
State  htFinalState = ST_TEAMS;
int8_t htFinalCur = 0;

// ── CPU REGISTERS ──────────────────────────────────────────────
uint8_t rSA = 0, rSB = 0;
uint8_t rSrv = 2, rSrvT = 0;
uint8_t srvSlot = 2;

// ── STATUS FLAGS ───────────────────────────────────────────────
bool fZ = false, fOV = false, fN = false;

// ── MATCH POINT ATTRIBUTION ────────────────────────────────────
uint8_t mPts[2][2];
uint16_t totalMatches = 0;

// ── TEXT INPUT ─────────────────────────────────────────────────
char    ibuf[NAME_LEN];
uint8_t ilen = 0;
bool    iMode = false;
char    tmpTN[NAME_LEN], tmpP1[NAME_LEN];

// ── PADDLES ────────────────────────────────────────────────────
int8_t p1aY = 2, p1bY = 6;
int8_t p2aY = 6, p2bY = 2;
int8_t p1aX = READY_A, p1bX = READY_A;
int8_t p2aX = READY_B, p2bX = READY_B;

// ── QUEUED MOVES ───────────────────────────────────────────────
int8_t qP1aY = 0, qP1bY = 0;
int8_t qP2aY = 0, qP2bY = 0;
int8_t qP1aX = 0, qP1bX = 0;
int8_t qP2aX = 0, qP2bX = 0;

// ── BALL: X/Y ──────────────────────────────────────────────────
int8_t  bX, bY;
int8_t  bVXdir = 1;
uint8_t bVXnum = VXNUM_NORMAL, bVXden = VXDEN_NORMAL;
int8_t  bXAccum = 0;
int8_t  bVY = 0;
uint8_t bYTickCtr = 0;

// ── BALL: Z ────────────────────────────────────────────────────
int16_t bZ = 0;
int16_t bVZ = 0;

// ── BALL: RULE-STATE ───────────────────────────────────────────
uint8_t bounces = 0;
bool    lastBounceInKitchen = false;
uint8_t ballLastHitTeam = 0;

bool    gRun = false;
unsigned long lastTick = 0;

// ── RULE STATE ─────────────────────────────────────────────────
RallyPhase rPhase = RP_FREE;
bool       srvUsed  = true;
uint16_t   rallyCount = 0;