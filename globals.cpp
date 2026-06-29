#include "globals.h"
#include "types.h"

// ── DATA ───────────────────────────────────────────────────────
Team     T[MAX_TEAMS];
Player   P[MAX_PLAYERS];
MatchRec H[MAX_HIST];
Snap     undoStk[UNDO_DEPTH];

int8_t  undoTop  = -1;
int8_t  histHead =  0;
uint8_t histCnt  =  0;
int8_t  histDet  = -1;

// ── UI STATE ───────────────────────────────────────────────────
State  st         = ST_MENU;
int8_t cur        = 0;
int8_t selA       = -1, selB = -1;
int8_t detT       = -1;
int8_t editT      = -1, editP = -1;
bool   reassignP1 = false;
bool   swappedA   = false;
bool   swappedB   = false;

// ── CPU REGISTERS ──────────────────────────────────────────────
uint8_t rSA     = 0, rSB   = 0;
uint8_t rSrv    = 0, rSrvT = 0;
uint8_t srvSlot = 1;

// ── STATUS FLAGS ───────────────────────────────────────────────
bool fZ  = false;
bool fOV = false;
bool fN  = false;

// ── MATCH POINT ATTRIBUTION ────────────────────────────────────
uint8_t mPts[2][2] = {{0,0},{0,0}};

// ── TEXT INPUT ─────────────────────────────────────────────────
char    ibuf[NAME_LEN] = {0};
uint8_t ilen  = 0;
bool    iMode = false;
char    tmpTN[NAME_LEN] = {0};
char    tmpP1[NAME_LEN] = {0};

// ── PADDLES ────────────────────────────────────────────────────
int8_t p1aY = CH / 2;
int8_t p1bY = CH / 2;
int8_t p2aY = CH / 2;
int8_t p2bY = CH / 2;
int8_t pAx  = BASELINE_A;
int8_t pBx  = BASELINE_B;
bool   aAtNet = false;
bool   bAtNet = false;

// ── QUEUED MOVES ───────────────────────────────────────────────
int8_t qP1a = 0, qP1b = 0;
int8_t qP2a = 0, qP2b = 0;
bool   qANetPend = false;
bool   qBNetPend = false;

// ── BALL ───────────────────────────────────────────────────────
int8_t  bX          = NET_X;
int8_t  bY          = CH / 2;
int8_t  bVX         = 0;
int8_t  bVY         = 0;
int8_t  bZ          = 0;
int8_t  bVZ         = 0;
HitType bType       = HIT_NORMAL;
uint8_t bMoveAccum  = 0;
uint8_t bBounceCnt  = 0;
bool    gRun        = false;
unsigned long lastTick = 0;

// ── RULE STATE ─────────────────────────────────────────────────
RallyPhase rPhase     = RP_SERVE;
bool       srvUsed    = false;
uint16_t   rallyCount = 0;