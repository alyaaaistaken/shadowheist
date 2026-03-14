#include "minigames.h"
#include "utils.h"
#include <string.h>
#include <math.h>

/* ==================================================================
   PREP LEVELS -- Robbery Bob style warehouse mini-heists
   Player moves through a warehouse, avoids laser traps,
   uses teleporters, grabs a key item and reaches exit.
   No guards. Completing earns a tool for the real heist.
================================================================== */

#define PREP_TS    48     /* tile size for prep levels */
#define PREP_SPD  180.0f
#define PREP_PSIZE 18

typedef struct {
    Vector2 pos;
    Direction dir;
    int animFrame;
    float animTimer;
    bool hasKey;
} PrepPlayer;

typedef struct {
    Vector2 start, end;
    bool active;
    float timer, onTime, offTime;
} PrepLaser;

typedef struct {
    Vector2 posA, posB;
    float cooldown;
} PrepTeleporter;

typedef struct {
    Vector2 p1, p2;
    float speed;
} PrepGuardDef;

typedef struct {
    int tiles[20][26];
    int w, h;
    Vector2 spawn;
    Vector2 exitPos;
    Vector2 keyPos;
    PrepLaser lasers[10];
    int laserCount;
    PrepTeleporter teles[3];
    int teleCount;
    PrepGuardDef guards[5];
    int guardCount;
    const char *title;
    const char *hint;
    Color theme;
    ItemType reward;
} PrepLevelDef;

/*  Tile legend: 0=empty, 1=floor, 2=wall, 6=door(open pass), 9=crate/furn */

/* -- PREP A: Warehouse Grab --- single open warehouse floor, crate clusters --
   Layout: one large open room — no interior dividing walls. Crate stacks (9)
   scatter the floor as obstacles. Guards patrol clear rows 5 and 10 across
   the full width. Key is in the far top-right corner; spawn bottom-left.
   Very different from prepB (subdivided rooms) and prepC (garden sections). */
static PrepLevelDef prepA = {
  .tiles = {
/*r0  outer wall */
{2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
/*r1  open — key corner at top-right */
{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
/*r2  top crate clusters: left pair + right block (key behind it) */
{2,1,9,9,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,9,9,9,1,2},
/*r3  top crate row with mid obstacles */
{2,1,9,9,1,1,9,9,1,1,1,1,1,1,9,9,1,1,1,1,1,9,9,9,1,2},
/*r4  crate row, clear aisles between clusters */
{2,1,1,1,1,1,9,9,1,1,1,1,1,1,9,9,1,1,1,1,1,1,1,1,1,2},
/*r5  CLEAR — guard 1 patrols full width */
{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
/*r6  mid crate scatter — pairs and singles */
{2,1,1,9,1,1,1,1,9,9,1,1,1,9,9,1,1,1,9,9,1,1,1,9,1,2},
/*r7  mid crate scatter continued */
{2,1,1,9,1,1,1,1,9,9,1,1,1,9,9,1,1,1,9,9,1,1,1,9,1,2},
/*r8  open — teleporter row */
{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
/*r9  L-shaped crate groups flanking center */
{2,1,9,9,9,1,1,1,1,1,1,1,1,1,1,1,1,1,9,9,9,1,1,1,1,2},
/*r10 CLEAR — guard 2 patrols full width */
{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
/*r11 lower crate rows */
{2,1,1,1,1,9,9,1,1,9,9,1,1,9,9,1,1,9,9,1,1,1,1,1,1,2},
/*r12 lower crate rows */
{2,1,1,1,1,9,9,1,1,9,9,1,1,9,9,1,1,9,9,1,1,1,1,1,1,2},
/*r13 near-bottom: a pair in the right area */
{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,9,9,1,1,1,2},
/*r14 bottom open — spawn here */
{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,9,9,1,1,1,2},
/*r15 outer wall */
{2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  },
  .w = 26, .h = 16,
  .spawn   = {1*48+24,  14*48+24},   /* bottom-left open area */
  .exitPos = {24*48+24,  1*48+24},   /* top-right open corner */
  .keyPos  = {24*48+24,  2*48+24},   /* behind top-right crate cluster; r2 x=24=floor */
  .lasers  = {
      /* Vertical beams in crate-cluster choke points */
      {{ 6*48.0f,  2*48.0f}, { 6*48.0f,  5*48.0f}, true,  0,    2.0f, 1.5f},
      {{14*48.0f,  2*48.0f}, {14*48.0f,  5*48.0f}, true,  0.7f, 2.0f, 1.5f},
      /* Horizontal sweep blocking the mid open aisle */
      {{ 3*48.0f,  8*48.0f+24}, {12*48.0f,  8*48.0f+24}, false, 1.0f, 1.5f, 2.0f},
      {{16*48.0f,  8*48.0f+24}, {24*48.0f,  8*48.0f+24}, false, 1.5f, 2.0f, 1.5f},
  },
  .laserCount = 4,
  /* Teleporter: left open row-8 → right open row-8 (skips mid hazard) */
  .teles = {{{2*48+24, 8*48+24}, {23*48+24, 8*48+24}, 0}},
  .teleCount = 1,
  /* Guards patrol the full-width clear rows — opposite travel directions */
  .guards = {
      {{ 1*48.0f+24,  5*48.0f+24}, {24*48.0f+24,  5*48.0f+24}, 120.0f},
      {{24*48.0f+24, 10*48.0f+24}, { 1*48.0f+24, 10*48.0f+24}, 140.0f},
  },
  .guardCount = 2,
  .title = "WAREHOUSE GRAB",
  .hint  = "Dodge GUARDS and LASERS! Grab the KEY and escape!",
  .theme = {255, 200, 50, 255},
  .reward = ITEM_KEY
};

/* -- PREP B: Server Hack --- lab building, memorise 4-terminal sequence -- */
/* Layout: 3 lab zones (top/mid/bot) separated by walls with open doors.
   Terminals (T0-T3) on clear floor tiles — verified against map below:
     T0 → tile (4,  3)  upper-left  lab
     T1 → tile (21, 3)  upper-right lab
     T2 → tile (21,11)  lower-right lab
     T3 → tile (10,11)  lower-centre lab
   Guards patrol clear rows (3, 7, 10) — no furniture on those rows.    */
static PrepLevelDef prepB = {
  .tiles = {
/*r0*/ {2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
/*r1*/ {2,1,1,1,1,1,2,1,1,1,1,1,2,1,1,1,1,1,2,1,1,1,1,1,1,2},
/*r2*/ {2,1,9,1,9,1,2,1,9,1,1,9,2,1,9,1,9,1,2,1,9,1,1,9,1,2},
/*r3*/ {2,1,1,1,1,1,6,1,1,1,1,1,6,1,1,1,1,1,6,1,1,1,1,1,1,2},/*T0@(4,3) T1@(21,3)*/
/*r4*/ {2,1,9,1,1,9,2,1,1,9,1,1,2,1,1,9,1,1,2,1,1,9,1,1,1,2},
/*r5*/ {2,2,2,6,2,2,2,2,2,2,6,2,2,2,2,6,2,2,2,2,2,2,6,2,2,2},
/*r6*/ {2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},/*teleporter*/
/*r7*/ {2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},/*guard1 row*/
/*r8*/ {2,2,6,2,2,2,2,6,2,2,2,2,2,6,2,2,2,2,6,2,2,2,2,2,2,2},
/*r9*/ {2,1,1,1,1,9,1,1,1,9,1,1,1,1,1,9,1,1,1,1,9,1,1,1,1,2},
/*r10*/{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},/*guard2 row*/
/*r11*/{2,1,9,1,1,1,9,1,1,1,1,1,1,1,1,9,1,1,1,1,1,1,1,9,1,2},/*T3@(10,11) T2@(21,11)*/
/*r12*/{2,1,1,1,1,1,1,9,1,1,9,1,1,9,1,1,9,1,1,9,1,1,1,1,1,2},
/*r13*/{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
/*r14*/{2,2,2,2,2,2,2,2,2,2,2,2,6,2,2,2,2,2,2,2,2,2,2,2,2,2},
/*r15*/{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
       {0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0},
       {0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0},
       {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
       {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  },
  .w = 26, .h = 16,
  .spawn   = {1*48+24,  15*48+24},
  .exitPos = {12*48+24, 15*48+24},
  .keyPos  = {0, 0},
  .lasers  = {
      /* Vertical blockers across the row-5 wall gaps */
      {{ 3*48.0f, 5*48.0f},{ 3*48.0f, 8*48.0f}, true,  0,    1.8f, 1.5f},
      {{10*48.0f, 5*48.0f},{10*48.0f, 8*48.0f}, true,  0.4f, 2.0f, 1.2f},
      {{22*48.0f, 5*48.0f},{22*48.0f, 8*48.0f}, true,  0.7f, 1.6f, 1.8f},
      /* Horizontal blockers across the row-8 wall gaps (lower entry) */
      {{ 2*48.0f, 8*48.0f},{ 7*48.0f, 8*48.0f}, false, 0.5f, 1.4f, 1.8f},
      {{17*48.0f, 8*48.0f},{23*48.0f, 8*48.0f}, false, 1.1f, 1.4f, 1.8f},
  },
  .laserCount = 5,
  /* Teleporter on row 6 (clear corridor) — both ends are floor tiles */
  .teles = {{{3*48+24,6*48+24},{22*48+24,6*48+24},0}},
  .teleCount = 1,
  /* Guards patrol clear rows only — no furniture on rows 3, 7, 10 */
  .guards = {
      {{1*48.0f+24,  3*48.0f+24}, {24*48.0f+24,  3*48.0f+24}, 62.0f},
      {{1*48.0f+24,  7*48.0f+24}, {24*48.0f+24,  7*48.0f+24}, 68.0f},
      {{1*48.0f+24, 10*48.0f+24}, {24*48.0f+24, 10*48.0f+24}, 58.0f},
  },
  .guardCount = 3,
  .title = "SERVER HACK",
  .hint  = "MEMORISE the terminal order — then activate them in sequence!",
  .theme = {60, 255, 140, 255},   /* lab green — distinct from prepA yellow */
  .reward = ITEM_LOCKPICK
};

/* -- PREP C: Estate Grounds --- garden with three VERTICAL sections --------
   STRUCTURALLY distinct from prepA (open floor) and prepB (horizontal rooms).
   Two vertical hedge walls at x=6 and x=19 split the map into:
     Left garden  (x=1-5):   flower beds, guard patrols up-down at x=5
     Central court(x=7-18):  open courtyard with two flower-bed clusters
     Right garden (x=20-24): flower beds, guard patrols up-down at x=20
   Gates in the hedges at rows 5 and 9. Key in bottom-right corner.
   Exit in top-right corner. Teleporter links left-mid to right-mid.   */
static PrepLevelDef prepC = {
  .tiles = {
/*r0  stone fence */
{2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
/*r1  top path; vertical hedges at x=6 and x=19 start here */
{2,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,2},
/*r2  flower beds in side sections */
{2,1,9,9,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,9,9,1,2},
/*r3  flower beds */
{2,1,9,9,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,9,9,1,2},
/*r4  clear side paths */
{2,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,2},
/*r5  GATES in hedges at x=6 and x=19 (upper entry) */
{2,1,1,1,1,1,6,1,1,1,1,1,1,1,1,1,1,1,1,6,1,1,1,1,1,2},
/*r6  central courtyard flower clusters; side beds */
{2,1,9,9,1,1,2,1,1,9,9,9,1,1,9,9,9,1,1,2,1,1,9,9,1,2},
/*r7  courtyard continued */
{2,1,1,1,1,1,2,1,1,9,9,9,1,1,9,9,9,1,1,2,1,1,1,1,1,2},
/*r8  open row — teleporter here */
{2,1,9,9,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,9,9,1,2},
/*r9  LOWER GATES at x=6 and x=19 */
{2,1,1,1,1,1,6,1,1,1,1,1,1,1,1,1,1,1,1,6,1,1,1,1,1,2},
/*r10 clear lower side paths */
{2,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,2},
/*r11 lower flower beds */
{2,1,9,9,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,9,9,1,2},
/*r12 lower flower beds — key at x=24 (floor tile, verified) */
{2,1,9,9,1,1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,9,9,1,2},
/*r13 bottom open path */
{2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2},
/*r14 stone fence */
{2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  },
  .w = 26, .h = 15,
  .spawn   = {1*48+24,  13*48+24},   /* left section, bottom path */
  .exitPos = {24*48+24,  1*48+24},   /* right section, top corner */
  .keyPos  = {24*48+24, 12*48+24},   /* right section, bottom corner; r12 x=24=floor */
  .lasers  = {
      /* Horizontal tripwires spanning the central courtyard */
      {{ 7*48.0f,  3*48.0f+24}, {18*48.0f,  3*48.0f+24}, true,  0,    2.5f, 2.0f},
      {{ 7*48.0f, 11*48.0f+24}, {18*48.0f, 11*48.0f+24}, true,  0.9f, 2.0f, 2.5f},
      /* Vertical beam down the centre of the courtyard */
      {{12*48.0f,  5*48.0f},    {12*48.0f,  9*48.0f},     false, 1.5f, 1.8f, 2.2f},
  },
  .laserCount = 3,
  /* Teleporter links left-garden mid (5,7) → right-garden mid (20,7) */
  .teles = {{{5*48+24, 7*48+24}, {20*48+24, 7*48+24}, 0}},
  .teleCount = 1,
  /* Guards patrol VERTICALLY in side sections — different from prepA/prepB horizontal */
  .guards = {
      {{5*48.0f+24,  1*48.0f+24}, {5*48.0f+24,  13*48.0f+24}, 50.0f},  /* left section x=5 */
      {{20*48.0f+24, 13*48.0f+24},{20*48.0f+24,  1*48.0f+24}, 46.0f},  /* right section x=20 */
  },
  .guardCount = 2,
  .title  = "ESTATE GROUNDS",
  .hint   = "Navigate the garden sections -- grab the DEVICE and reach EXIT!",
  .theme  = {100, 220, 50, 255},
  .reward = ITEM_HACK_DEVICE
};

/* -- Active prep state -------------------------------------------- */
typedef struct {
    Vector2 pos;
    Vector2 p1, p2;
    float speed;
    bool toP2;
    Direction facing;  /* which cardinal direction the guard faces — used for sprite + cone */
} ActivePrepGuard;

static PrepLevelDef *curPrep = NULL;
static PrepPlayer   pp;
static PrepLaser    activeLasers[10];
static int          activeLaserCount;
static PrepTeleporter activeTeles[3];
static int          activeTeleCount;
static ActivePrepGuard activeGuards[5];
static int          activeGuardCount;
static float        teleAnimTimer;
static Vector2      teleAnimPos;
static bool         prepCompleted;
static bool         prepFailed;
static float        prepTimer;
static float        prepMaxTime;
static Camera2D     prepCam;
static int          prepIdx;
static float        keyPulse;
static float        exitPulse;
static bool         showTipTimer;
static float        tipTimer;
static char         tipText[128];

/* -- Memory-hack state (used only when curPrep == &prepB) ---------- */
/* 4 fixed terminal world positions (must match floor tiles in prepB map) */
static const Vector2 MEM_TERM[4] = {
    {4*48+24,  3*48+24},   /* T0 upper-left  */
    {21*48+24, 3*48+24},   /* T1 upper-right */
    {21*48+24, 11*48+24},  /* T2 lower-right */
    {10*48+24, 11*48+24},  /* T3 lower-centre */
};
static int   memSeq[4];         /* random permutation: memSeq[i] = which terminal is step i+1 */
static int   memNextHit;        /* how many terminals correctly activated so far */
static bool  memShowPhase;      /* true = showing sequence, false = input phase */
static float memShowTimer;      /* countdown during show phase */
static float memFlashTimer[4];  /* >0 = flash that terminal (green/red) */
static bool  memFlashGood[4];   /* true = green flash, false = red flash */
static bool  memFrozen;         /* player frozen during show phase */
static int   memLives;          /* 3 lives — wrong terminal respawns player, 0 = fail */

/* -- Prep tile helpers -------------------------------------------- */
static bool PrepTileSolid(PrepLevelDef *p, int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= p->w || ty >= p->h) return true;
    int t = p->tiles[ty][tx];
    return (t == 2 || t == 9);  /* wall or crate */
}

static bool PrepCanPass(PrepLevelDef *p, float x, float y, float hw) {
    int tileX0 = (int)((x - hw) / PREP_TS);
    int tileX1 = (int)((x + hw) / PREP_TS);
    int tileY0 = (int)((y - hw) / PREP_TS);
    int tileY1 = (int)((y + hw) / PREP_TS);
    for (int ty = tileY0; ty <= tileY1; ty++)
        for (int tx = tileX0; tx <= tileX1; tx++)
            if (PrepTileSolid(p, tx, ty)) return false;
    return true;
}

static void ShowTip(const char *msg) {
    strncpy(tipText, msg, sizeof(tipText)-1);
    tipTimer = 3.0f;
    showTipTimer = true;
}

/* -- Init ---------------------------------------------------------- */
static void InitPrepLevel(PrepLevelDef *def, int idx) {
    curPrep = def;
    prepIdx = idx;
    pp.pos    = def->spawn;
    pp.dir    = DIR_RIGHT;
    pp.hasKey = false;
    pp.animFrame = 0;
    pp.animTimer = 0;
    prepCompleted  = false;
    prepFailed     = false;
    prepTimer      = 0;
    prepMaxTime    = 120.0f;
    keyPulse       = 0;
    exitPulse      = 0;
    tipTimer       = 0;
    showTipTimer   = true;
    strncpy(tipText, def->hint, sizeof(tipText)-1);
    tipTimer = 4.0f;

    /* Copy lasers */
    activeLaserCount = def->laserCount;
    for (int i = 0; i < activeLaserCount; i++) {
        activeLasers[i] = def->lasers[i];
        activeLasers[i].timer = (float)i * 0.4f; /* stagger */
    }
    /* Copy teleporters */
    activeTeleCount = def->teleCount;
    for (int i = 0; i < activeTeleCount; i++) {
        activeTeles[i] = def->teles[i];
        activeTeles[i].cooldown = 0;
    }
    /* Copy guards */
    activeGuardCount = def->guardCount;
    for (int i = 0; i < activeGuardCount; i++) {
        activeGuards[i].pos   = def->guards[i].p1;
        activeGuards[i].p1    = def->guards[i].p1;
        activeGuards[i].p2    = def->guards[i].p2;
        activeGuards[i].speed = def->guards[i].speed;
        activeGuards[i].toP2  = true;
        /* Compute initial facing from patrol direction (p1 → p2) */
        float gdx = def->guards[i].p2.x - def->guards[i].p1.x;
        float gdy = def->guards[i].p2.y - def->guards[i].p1.y;
        if (fabsf(gdx) >= fabsf(gdy))
            activeGuards[i].facing = (gdx >= 0) ? DIR_RIGHT : DIR_LEFT;
        else
            activeGuards[i].facing = (gdy >= 0) ? DIR_DOWN : DIR_UP;
    }
    teleAnimTimer = 0;

    /* Memory-hack setup — only for prepB */
    if (def == &prepB) {
        /* Build a random permutation of {0,1,2,3} for the terminal sequence */
        int pool[4] = {0,1,2,3};
        for (int s = 0; s < 4; s++) {
            int r = s + (GetRandomValue(0, 32767) % (4 - s));
            int tmp = pool[s]; pool[s] = pool[r]; pool[r] = tmp;
        }
        for (int s = 0; s < 4; s++) memSeq[s] = pool[s];
        memNextHit   = 0;
        memShowPhase = true;
        memShowTimer = 4.0f;
        memFrozen    = true;
        memLives     = 3;
        for (int s = 0; s < 4; s++) { memFlashTimer[s] = 0; memFlashGood[s] = false; }
        /* Override the hint while in show phase */
        strncpy(tipText, "MEMORISE the order! Sequence hidden in 4s...", sizeof(tipText)-1);
        tipTimer = 4.5f;
    }

    /* Set up camera */
    prepCam.zoom = 1.0f;
    prepCam.rotation = 0;
    prepCam.offset = (Vector2){SCREEN_WIDTH/2.0f, SCREEN_HEIGHT/2.0f};
    prepCam.target = pp.pos;
}

void InitMaze(void)     { InitPrepLevel(&prepA, 0); }
void InitLockpick(void) { InitPrepLevel(&prepB, 1); }
void InitHack(void)     { InitPrepLevel(&prepC, 2); }

/* -- Update -------------------------------------------------------- */
static void UpdatePrepLevel(void) {
    float dt = game.deltaTime;
    prepTimer += dt;
    keyPulse  += dt * 3.0f;
    exitPulse += dt * 2.0f;
    if (tipTimer > 0) tipTimer -= dt;

    if (prepFailed) {
        if (IsKeyPressed(KEY_ENTER)) {
            if      (curPrep == &prepA) InitMaze();
            else if (curPrep == &prepB) InitLockpick();  /* re-randomises sequence */
            else if (curPrep == &prepC) InitHack();
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_Q)) {
            ChangeState(STATE_LEVEL_SELECT);
        }
        return;
    }

    /* Escape to setup */
    if (IsKeyPressed(KEY_ESCAPE)) {
        ChangeState(STATE_SETUP);
        return;
    }
    
    if (prepTimer >= prepMaxTime) {
        prepFailed = true;
        return;
    }

    /* Memory-hack logic — handle show/input phases for prepB */
    if (curPrep == &prepB) {
        for (int s = 0; s < 4; s++)
            if (memFlashTimer[s] > 0) memFlashTimer[s] -= dt;

        if (memShowPhase) {
            memShowTimer -= dt;
            if (memShowTimer <= 0) {
                memShowPhase = false;
                memFrozen    = false;
                ShowTip("GO! Activate terminals in the correct order!");
            }
            /* Freeze player during show phase */
            if (memFrozen) goto skip_movement;
        } else {
            /* Check if player stepped onto any terminal */
            for (int t = 0; t < 4; t++) {
                float dx = pp.pos.x - MEM_TERM[t].x;
                float dy = pp.pos.y - MEM_TERM[t].y;
                if (dx*dx + dy*dy < (float)(PREP_TS*PREP_TS)*0.25f) {
                    /* Skip terminals already activated — prevents re-triggering
                       when player is still standing on a previously correct terminal */
                    bool alreadyDone = false;
                    for (int d2 = 0; d2 < memNextHit; d2++)
                        if (memSeq[d2] == t) { alreadyDone = true; break; }
                    if (alreadyDone) break;

                    if (memSeq[memNextHit] == t) {
                        /* Correct terminal */
                        memFlashTimer[t] = 0.6f;
                        memFlashGood[t]  = true;
                        memNextHit++;
                        if (memNextHit >= 4) {
                            pp.hasKey = true;
                            ShowTip("HACK COMPLETE! Reach the EXIT!");
                        } else {
                            ShowTip(TextFormat("Correct! %d / 4", memNextHit));
                        }
                    } else {
                        /* Wrong terminal — lose a life, respawn, reset sequence */
                        memFlashTimer[t] = 0.8f;
                        memFlashGood[t]  = false;
                        memLives--;
                        if (memLives <= 0) {
                            prepFailed = true;
                            return;
                        }
                        /* Reset progress and send player back to spawn */
                        memNextHit = 0;
                        for (int s2 = 0; s2 < 4; s2++) {
                            memFlashTimer[s2] = 0;
                            memFlashGood[s2]  = false;
                        }
                        pp.pos = curPrep->spawn;
                        ShowTip(TextFormat("WRONG! %d %s left — restart sequence",
                                           memLives, memLives == 1 ? "life" : "lives"));
                    }
                    break;
                }
            }
        }
    }

    /* Player movement */
    float hw = PREP_PSIZE / 2.0f;
    bool running = IsKeyDown(KEY_LEFT_SHIFT);
    float spd = running ? PREP_SPD * 1.6f : PREP_SPD;

    Vector2 move = {0, 0};
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))   move.y -= 1;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  move.y += 1;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  move.x -= 1;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 1;

    float len = sqrtf(move.x*move.x + move.y*move.y);
    if (len > 0.01f) {
        move.x /= len; move.y /= len;
        if (fabsf(move.x) > fabsf(move.y))
            pp.dir = (move.x < 0) ? DIR_LEFT : DIR_RIGHT;
        else
            pp.dir = (move.y < 0) ? DIR_UP : DIR_DOWN;

        pp.animTimer += dt;
        if (pp.animTimer > 0.15f) { pp.animTimer = 0; pp.animFrame = (pp.animFrame+1)%4; }
    } else {
        pp.animFrame = 0;
    }

    float newX = pp.pos.x + move.x * spd * dt;
    if (PrepCanPass(curPrep, newX, pp.pos.y, hw)) pp.pos.x = newX;
    float newY = pp.pos.y + move.y * spd * dt;
    if (PrepCanPass(curPrep, pp.pos.x, newY, hw)) pp.pos.y = newY;

    skip_movement:;   /* jumped here when player is frozen during memory-show phase */

    /* Camera follow */
    prepCam.target = pp.pos;
    float mapW = curPrep->w * PREP_TS;
    float mapH = curPrep->h * PREP_TS;
    if (prepCam.target.x < SCREEN_WIDTH/2.0f)  prepCam.target.x = SCREEN_WIDTH/2.0f;
    if (prepCam.target.y < SCREEN_HEIGHT/2.0f) prepCam.target.y = SCREEN_HEIGHT/2.0f;
    if (prepCam.target.x > mapW - SCREEN_WIDTH/2.0f)  prepCam.target.x = mapW - SCREEN_WIDTH/2.0f;
    if (prepCam.target.y > mapH - SCREEN_HEIGHT/2.0f) prepCam.target.y = mapH - SCREEN_HEIGHT/2.0f;

    /* Update lasers */
    for (int i = 0; i < activeLaserCount; i++) {
        PrepLaser *la = &activeLasers[i];
        la->timer += dt;
        if (la->active && la->timer >= la->onTime)  { la->active = false; la->timer = 0; }
        if (!la->active && la->timer >= la->offTime) { la->active = true;  la->timer = 0; }
        if (!la->active) continue;
        float lx1 = fminf(la->start.x, la->end.x) - 5;
        float ly1 = fminf(la->start.y, la->end.y) - 5;
        float lx2 = fmaxf(la->start.x, la->end.x) + 5;
        float ly2 = fmaxf(la->start.y, la->end.y) + 5;
        if (pp.pos.x+hw > lx1 && pp.pos.x-hw < lx2 &&
            pp.pos.y+hw > ly1 && pp.pos.y-hw < ly2) {
            prepFailed = true;
            return;
        }
    }

    /* Update guards */
    for (int i = 0; i < activeGuardCount; i++) {
        ActivePrepGuard *g = &activeGuards[i];
        Vector2 target = g->toP2 ? g->p2 : g->p1;
        float dirX = target.x - g->pos.x;
        float dirY = target.y - g->pos.y;
        float d = sqrtf(dirX*dirX + dirY*dirY);
        if (d < 4.0f) {
            g->toP2 = !g->toP2;  /* reached waypoint — reverse direction */
        } else {
            /* Update facing from current movement direction */
            if (fabsf(dirX) >= fabsf(dirY))
                g->facing = (dirX >= 0) ? DIR_RIGHT : DIR_LEFT;
            else
                g->facing = (dirY >= 0) ? DIR_DOWN : DIR_UP;
            g->pos.x += (dirX/d) * g->speed * dt;
            g->pos.y += (dirY/d) * g->speed * dt;
        }
        /* Vision cone detection — same logic as heist guards */
        float facingAngle;
        switch (g->facing) {
            case DIR_RIGHT: facingAngle =  0.0f;    break;
            case DIR_DOWN:  facingAngle =  PI/2.0f; break;
            case DIR_LEFT:  facingAngle =  PI;       break;
            default:        facingAngle = -PI/2.0f; break; /* DIR_UP */
        }
        float vdx = pp.pos.x - g->pos.x;
        float vdy = pp.pos.y - g->pos.y;
        float vd  = sqrtf(vdx*vdx + vdy*vdy);
        if (vd < PREP_TS * 5.0f) {
            float atp  = atan2f(vdy, vdx);
            float diff = atp - facingAngle;
            while (diff >  PI) diff -= 2.0f * PI;
            while (diff < -PI) diff += 2.0f * PI;
            if (fabsf(diff) < 0.6f) { prepFailed = true; return; }
        }
        /* Touch detection as last resort */
        float pd = sqrtf(powf(pp.pos.x - g->pos.x, 2) + powf(pp.pos.y - g->pos.y, 2));
        if (pd < PREP_PSIZE + 10) { prepFailed = true; return; }
    }

    if (teleAnimTimer > 0) teleAnimTimer -= dt;
    /* Teleporter */
    for (int i = 0; i < activeTeleCount; i++) {
        PrepTeleporter *tp = &activeTeles[i];
        if (tp->cooldown > 0) { tp->cooldown -= dt; continue; }
        float dA = sqrtf((pp.pos.x-tp->posA.x)*(pp.pos.x-tp->posA.x)+(pp.pos.y-tp->posA.y)*(pp.pos.y-tp->posA.y));
        float dB = sqrtf((pp.pos.x-tp->posB.x)*(pp.pos.x-tp->posB.x)+(pp.pos.y-tp->posB.y)*(pp.pos.y-tp->posB.y));
        if (dA < PREP_TS * 0.55f) { pp.pos = tp->posB; tp->cooldown = 2.5f; teleAnimTimer = 0.5f; teleAnimPos = pp.pos; ShowTip("TELEPORTED!"); }
        else if (dB < PREP_TS * 0.55f) { pp.pos = tp->posA; tp->cooldown = 2.5f; teleAnimTimer = 0.5f; teleAnimPos = pp.pos; ShowTip("TELEPORTED!"); }
    }

    /* Key pickup — skip for memory-hack level (key is granted by terminal sequence) */
    if (!pp.hasKey && curPrep != &prepB) {
        float dx = pp.pos.x - curPrep->keyPos.x;
        float dy = pp.pos.y - curPrep->keyPos.y;
        float d = sqrtf(dx*dx + dy*dy);
        if (d < PREP_TS * 0.7f) {
            pp.hasKey = true;
            ShowTip("KEY GRABBED! Now reach the EXIT!");
        }
    }

    /* Exit check */
    if (pp.hasKey) {
        float dx = pp.pos.x - curPrep->exitPos.x;
        float dy = pp.pos.y - curPrep->exitPos.y;
        float d = sqrtf(dx*dx + dy*dy);
        if (d < PREP_TS * 0.7f) {
            prepCompleted = true;
            if (game.currentSetupIdx >= 0 && game.currentSetupIdx < game.level.setupCount) {
                game.level.setups[game.currentSetupIdx].completed = true;
            }
            ChangeState(STATE_SETUP);
            return;
        }
    }
}

void UpdateMaze(void)     { UpdatePrepLevel(); }
void UpdateLockpick(void) { UpdatePrepLevel(); }
void UpdateHack(void)     { UpdatePrepLevel(); }

static void DrawPrepLevel(void) {
    bool isLab    = (curPrep == &prepB);
    bool isGarden = (curPrep == &prepC);
    if      (isLab)    ClearBackground((Color){8,  20, 16, 255});
    else if (isGarden) ClearBackground((Color){5,  12,  5, 255});
    else               ClearBackground((Color){15, 18, 28, 255});
    BeginMode2D(prepCam);
    for (int ty = 0; ty < curPrep->h; ty++) {
        for (int tx = 0; tx < curPrep->w; tx++) {
            int tile = curPrep->tiles[ty][tx];
            int px2  = tx * PREP_TS;
            int py2  = ty * PREP_TS;
            float S  = (float)PREP_TS;
            if (tile == 0) continue;
            if (tile == 1 || tile == 6 || tile == 9) {
                Color fc  = isLab    ? (Color){18, 42, 32, 255} :
                            isGarden ? (Color){32, 80, 28, 255} : (Color){45, 50, 60, 255};
                Color ln  = isLab    ? (Color){24, 58, 44, 255} :
                            isGarden ? (Color){22, 65, 20, 255} : (Color){55, 62, 72, 255};
                Color alt = isLab    ? (Color){20, 50, 38, 255} :
                            isGarden ? (Color){42, 95, 35, 255} : (Color){48, 54, 64, 255};
                DrawRectangle(px2, py2, (int)S, (int)S, fc);
                DrawLine(px2, py2, px2+(int)S, py2, ln);
                DrawLine(px2, py2, px2, py2+(int)S, ln);
                if ((tx+ty)%3==0) DrawRectangle(px2+2, py2+2, (int)S-4, (int)S-4, alt);
                /* Garden: add subtle grass-blade flicker dots */
                if (isGarden && (tx*7+ty*3)%5 == 0) {
                    float g2 = sinf(GetTime()*1.5f+(float)(tx+ty))*0.2f+0.8f;
                    DrawRectangle(px2+8, py2+12, 2, 8, (Color){20,(unsigned char)(55*g2+20),15,100});
                    DrawRectangle(px2+20, py2+6, 2, 10,(Color){20,(unsigned char)(55*g2+20),15,80});
                }
            }
            if (tile == 2) {
                if (isLab) {
                    DrawRectangle(px2, py2, (int)S, (int)S, (Color){22, 48, 36, 255});
                    DrawRectangle(px2+2, py2+2, (int)S-4, (int)S-4, (Color){28, 60, 45, 255});
                    DrawRectangle(px2, py2+(int)S/2-1, (int)S, 2, (Color){40, 90, 65, 255});
                    DrawRectangle(px2, py2, (int)S, 2, (Color){50, 110, 78, 255});
                } else if (isGarden) {
                    /* Stone fence / hedge wall */
                    DrawRectangle(px2, py2, (int)S, (int)S, (Color){60, 58, 48, 255});
                    DrawRectangle(px2+2, py2+2, (int)S-4, (int)S-4, (Color){80, 76, 64, 255});
                    /* Staggered stone-block joints */
                    int rowOff = (ty % 2) * 22;
                    for (int bx = rowOff; bx < (int)S; bx += 44) {
                        DrawRectangle(px2+bx, py2+1, 20, 2, (Color){48, 45, 36, 255});
                        DrawRectangle(px2+bx, py2+(int)S-4, 20, 2, (Color){48, 45, 36, 255});
                    }
                    DrawRectangle(px2, py2, (int)S, 2, (Color){100, 95, 80, 255});
                    /* Occasional moss patch */
                    if ((tx+ty*5)%7 == 0)
                        DrawRectangle(px2+4, py2+6, 12, 8, (Color){40, 80, 30, 120});
                } else {
                    DrawRectangle(px2, py2, (int)S, (int)S, (Color){35,38,50,255});
                    DrawRectangle(px2+2, py2+2, (int)S-4, (int)S-4, (Color){42,46,58,255});
                    int row = ty % 2;
                    for (int bx = (row*24); bx < (int)S; bx += 48) {
                        DrawRectangle(px2+bx, py2+1, 22, 2, (Color){30,33,44,255});
                        DrawRectangle(px2+bx, py2+(int)S-4, 22, 2, (Color){30,33,44,255});
                    }
                    DrawRectangle(px2, py2, (int)S, 2, (Color){55,60,75,255});
                }
            }
            if (tile == 9) {
                if (isLab) {
                    /* Lab computer / server rack */
                    DrawRectangle(px2+3, py2+3, (int)S-6, (int)S-6, (Color){10, 28, 22, 255});
                    DrawRectangle(px2+5, py2+5, (int)S-10, (int)S-10, (Color){14, 50, 38, 255});
                    float g = sinf(GetTime()*2.0f + (float)(tx*3+ty*7))*0.3f+0.7f;
                    DrawRectangle(px2+7, py2+7, (int)S-14, 16, (Color){0,0,0,200});
                    DrawRectangle(px2+9, py2+9, (int)S-18, 12,
                                  (Color){0,(unsigned char)(160*g+20),80,(unsigned char)(220*g)});
                    if ((int)(GetTime()*2+tx+ty) % 2 == 0)
                        DrawCircle(px2+(int)S-8, py2+6, 3, (Color){0,255,120,220});
                } else if (isGarden) {
                    /* Hedge/flower bed — dark green base with colourful blooms */
                    DrawRectangle(px2+2, py2+2, (int)S-4, (int)S-4, (Color){18, 55, 12, 255});
                    DrawRectangle(px2+4, py2+4, (int)S-8, (int)S-8, (Color){26, 78, 20, 255});
                    /* Leaf texture blobs */
                    for (int li = 0; li < 4; li++) {
                        int lx = px2 + 7 + (li * 10 % ((int)S-14));
                        int ly = py2 + 7 + ((li*7 + tx*3) % ((int)S-14));
                        DrawCircle(lx, ly, 5, (Color){14, 50, 10, 180});
                    }
                    /* Flowers — colour cycles through tile position */
                    int ft = (tx*3 + ty*5) % 4;
                    Color flc = ft==0 ? (Color){255, 70, 70, 230} :   /* red   */
                                ft==1 ? (Color){255,215, 40, 230} :   /* gold  */
                                ft==2 ? (Color){170, 90,255, 230} :   /* purple*/
                                        (Color){255,140,200, 230};    /* pink  */
                    float fp = sinf(GetTime()*2.0f + (float)(tx+ty))*0.15f+0.85f;
                    DrawCircle(px2+(int)S/2,   py2+(int)S/3,   (int)(6*fp), flc);
                    DrawCircle(px2+(int)S/3,   py2+(int)S*2/3, (int)(5*fp), flc);
                    DrawCircle(px2+(int)S*2/3, py2+(int)S/2,   (int)(4*fp),
                               (Color){flc.r,flc.g,flc.b,170});
                    /* White petal centre */
                    DrawCircle(px2+(int)S/2, py2+(int)S/3, 2, (Color){255,255,200,220});
                } else {
                    DrawRectangle(px2+4, py2+4, (int)S-8, (int)S-8, (Color){100,80,50,255});
                    DrawRectangle(px2+6, py2+6, (int)S-12, (int)S-12, (Color){120,95,60,255});
                    DrawLine(px2+4, py2+4, px2+(int)S-4, py2+(int)S-4, (Color){80,60,35,255});
                    DrawLine(px2+(int)S-4, py2+4, px2+4, py2+(int)S-4, (Color){80,60,35,255});
                    DrawRectangle(px2+PREP_TS/2-4, py2+2, 8, 6, (Color){150,130,90,255});
                }
            }
        }
    }
    for (int i = 0; i < activeTeleCount; i++) {
        PrepTeleporter *tp = &activeTeles[i];
        float pulse = sinf(GetTime()*3) * 0.25f + 0.75f;
        float sz = PREP_TS * 0.9f * pulse;
        Color tc = {120, 60, 220, (unsigned char)(180*pulse)};
        DrawCircle((int)tp->posA.x, (int)tp->posA.y, sz/2.0f, tc);
        DrawCircle((int)tp->posB.x, (int)tp->posB.y, sz/2.0f, tc);
        DrawCircleLines((int)tp->posA.x, (int)tp->posA.y, sz/2.0f+4, (Color){180,100,255,120});
        DrawCircleLines((int)tp->posB.x, (int)tp->posB.y, sz/2.0f+4, (Color){180,100,255,120});
        DrawLineEx(tp->posA, tp->posB, 1.5f, (Color){150,80,220,40});
        DrawText("TP", (int)tp->posA.x-10, (int)tp->posA.y-8, 12, (Color){200,150,255,200});
        DrawText("TP", (int)tp->posB.x-10, (int)tp->posB.y-8, 12, (Color){200,150,255,200});
    }
    for (int i = 0; i < activeLaserCount; i++) {
        PrepLaser *la = &activeLasers[i];
        if (la->active) {
            DrawLineEx(la->start, la->end, 3.0f, (Color){255,40,40,255});
            DrawLineEx(la->start, la->end, 8.0f, (Color){255,40,40,60});
            DrawCircle((int)la->start.x, (int)la->start.y, 5, (Color){200,50,50,255});
            DrawCircle((int)la->end.x,   (int)la->end.y,   5, (Color){200,50,50,255});
        } else {
            float blink = sinf(GetTime()*8)*0.5f+0.5f;
            DrawCircle((int)la->start.x, (int)la->start.y, 4, (Color){120,0,0,(unsigned char)(100+80*blink)});
            DrawCircle((int)la->end.x,   (int)la->end.y,   4, (Color){120,0,0,(unsigned char)(100+80*blink)});
        }
    }
    /* Memory-hack terminals — drawn before guards so guards appear on top */
    if (curPrep == &prepB) {
        for (int t = 0; t < 4; t++) {
            int tx2 = (int)MEM_TERM[t].x;
            int ty2 = (int)MEM_TERM[t].y;
            bool alreadyDone = (t == memSeq[0] && memNextHit > 0 && memSeq[0] == t) ||
                               (memNextHit > 1 && memSeq[1] == t) ||
                               (memNextHit > 2 && memSeq[2] == t) ||
                               (memNextHit > 3 && memSeq[3] == t);
            /* Simpler done-check: terminal index t is done if it appears in
               memSeq[0..memNextHit-1] */
            alreadyDone = false;
            for (int d2 = 0; d2 < memNextHit; d2++)
                if (memSeq[d2] == t) { alreadyDone = true; break; }

            /* Flash override */
            Color baseCol;
            if (memFlashTimer[t] > 0) {
                baseCol = memFlashGood[t] ? (Color){40,220,80,255} : (Color){220,40,40,255};
            } else if (alreadyDone) {
                baseCol = (Color){40,180,80,200};   /* confirmed-green */
            } else {
                float p2 = sinf(GetTime()*3.0f)*0.3f+0.7f;
                baseCol = (Color){30,(unsigned char)(130*p2),200,200};  /* blue pulse */
            }

            /* Terminal body */
            DrawRectangle(tx2-18, ty2-18, 36, 36, (Color){20,20,30,255});
            DrawRectangle(tx2-16, ty2-16, 32, 32, baseCol);
            DrawRectangleLinesEx((Rectangle){(float)(tx2-18),(float)(ty2-18),36,36},
                                 2, (Color){180,220,255,200});
            /* Screen glow */
            DrawRectangle(tx2-10, ty2-10, 20, 14, (Color){0,0,0,200});
            DrawRectangle(tx2-8, ty2-8, 16, 10,
                          (Color){(unsigned char)(baseCol.r/2),(unsigned char)(baseCol.g/2+60),
                                  (unsigned char)(baseCol.b/2),200});

            if (memShowPhase) {
                /* Show which step this terminal corresponds to */
                int step = -1;
                for (int d2 = 0; d2 < 4; d2++) if (memSeq[d2] == t) { step = d2+1; break; }
                char numStr[4]; snprintf(numStr, sizeof(numStr), "%d", step);
                int nw = MeasureText(numStr, 24);
                DrawText(numStr, tx2 - nw/2, ty2 - 10, 24, WHITE);
            } else if (!alreadyDone) {
                DrawText("?", tx2-5, ty2-10, 22, (Color){180,220,255,200});
            } else {
                DrawText("OK", tx2-10, ty2-8, 16, WHITE);
            }
            /* Terminal label */
            DrawText(TextFormat("T%d", t+1), tx2-10, ty2+16, 12,
                     (Color){160,200,220,160});
        }
        /* Show-phase countdown bar */
        if (memShowPhase) {
            float frac = memShowTimer / 4.0f;
            int barW = 300;
            int barX = SCREEN_WIDTH/2 - barW/2;
            /* Note: drawn in 2D space; we'll do it after EndMode2D in the HUD section */
        }
    }

    for (int i = 0; i < activeGuardCount; i++) {
        ActivePrepGuard *g = &activeGuards[i];
        /* Vision cone — same style as heist guards (yellow, semi-transparent) */
        float facingAngle;
        switch (g->facing) {
            case DIR_RIGHT: facingAngle =  0.0f;    break;
            case DIR_DOWN:  facingAngle =  PI/2.0f; break;
            case DIR_LEFT:  facingAngle =  PI;       break;
            default:        facingAngle = -PI/2.0f; break;
        }
        float coneRange = PREP_TS * 5.0f;
        for (int s = 0; s < 14; s++) {
            float a1 = facingAngle - 0.6f + (1.2f * s       / 14.0f);
            float a2 = facingAngle - 0.6f + (1.2f * (s + 1) / 14.0f);
            Vector2 v1 = { g->pos.x + cosf(a1)*coneRange, g->pos.y + sinf(a1)*coneRange };
            Vector2 v2 = { g->pos.x + cosf(a2)*coneRange, g->pos.y + sinf(a2)*coneRange };
            DrawTriangle(g->pos, v2, v1, (Color){255, 255, 0, 22});
        }
        /* Guard body — direction-based sprite row (no free rotation, matches heist guards) */
        if (game.tex.playerSheet.id != 0) {
            int frameW = game.tex.playerSheet.width  / 4;
            int frameH = game.tex.playerSheet.height / 4;
            int dirRow = (int)g->facing; /* DIR_DOWN=0 UP=1 LEFT=2 RIGHT=3 */
            Rectangle src = { 0, (float)(dirRow * frameH), (float)frameW, (float)frameH };
            Rectangle dst = { g->pos.x, g->pos.y, 40.0f, 40.0f };
            Vector2   orig = { 20.0f, 20.0f };
            DrawTexturePro(game.tex.playerSheet, src, dst, orig, 0.0f, (Color){255,120,120,255});
        } else if (game.tex.guardTex.id != 0) {
            float tw   = (float)game.tex.guardTex.width;
            float th   = (float)game.tex.guardTex.height;
            float srcW = (g->facing == DIR_LEFT) ? -tw : tw;
            float srcX = (g->facing == DIR_LEFT) ?  tw : 0;
            Rectangle src = { srcX, 0, srcW, th };
            Rectangle dst = { g->pos.x, g->pos.y, 40.0f, 40.0f };
            Vector2   orig = { 20.0f, 20.0f };
            DrawTexturePro(game.tex.guardTex, src, dst, orig, 0.0f, WHITE);
        } else {
            DrawRectangle((int)g->pos.x - 14, (int)g->pos.y - 14, 28, 28, (Color){150,40,40,255});
            DrawCircle((int)g->pos.x, (int)g->pos.y, 6, DARKGRAY);
        }
    }
    if (teleAnimTimer > 0) {
        float r = (0.5f - teleAnimTimer) * 100.0f;
        DrawCircleLines((int)teleAnimPos.x, (int)teleAnimPos.y, r, (Color){200, 100, 255, 150});
        DrawCircleLines((int)teleAnimPos.x, (int)teleAnimPos.y, r * 1.5f, (Color){150, 50, 255, 100});
    }
    if (!pp.hasKey) {
        float glow = sinf(keyPulse) * 0.4f + 0.6f;
        float sz = 18.0f * glow;
        DrawCircle((int)curPrep->keyPos.x, (int)curPrep->keyPos.y, sz, (Color){255,220,30,(unsigned char)(160*glow)});
        DrawCircle((int)curPrep->keyPos.x, (int)curPrep->keyPos.y, sz*0.6f, (Color){255,240,100,255});
        DrawText("KEY", (int)curPrep->keyPos.x-14, (int)curPrep->keyPos.y-28, 14, (Color){255,240,100,255});
    }
    {
        float glow = sinf(exitPulse)*0.4f+0.6f;
        Color ec = pp.hasKey ? (Color){60,255,100,(unsigned char)(160*glow)} : (Color){100,100,100,100};
        DrawRectangle((int)curPrep->exitPos.x-24, (int)curPrep->exitPos.y-24, 48, 48, ec);
        DrawRectangleLinesEx((Rectangle){curPrep->exitPos.x-26, curPrep->exitPos.y-26, 52, 52}, 3, pp.hasKey ? GREEN : DARKGRAY);
        DrawText("EXIT", (int)curPrep->exitPos.x-18, (int)curPrep->exitPos.y-10, 16,
                 pp.hasKey ? WHITE : DARKGRAY);
    }
    {
        float hw = PREP_PSIZE/2.0f;
        DrawEllipse((int)pp.pos.x, (int)(pp.pos.y+hw+2), hw+3, 3, (Color){0,0,0,60});
        float bob = (pp.animFrame%2==1) ? -2.0f : 0.0f;
        Texture2D sheet = game.tex.playerSheet;
        if (sheet.id != 0) {
            int frameW = sheet.width / 4;
            int frameH = sheet.height / 4;
            int dirRow = (int)pp.dir;
            Rectangle src = {pp.animFrame * frameW, dirRow * frameH, frameW, frameH};
            Rectangle dst = {pp.pos.x, pp.pos.y + bob, 36.0f, 36.0f};
            Vector2 orig  = {18.0f, 18.0f};
            DrawTexturePro(sheet, src, dst, orig, 0, WHITE);
        } else {
            Color bc = (Color){50,55,80,255};
            DrawRectangleRounded((Rectangle){pp.pos.x-hw+1, pp.pos.y-hw+1+bob, PREP_PSIZE-2, PREP_PSIZE-2}, 0.3f, 4, bc);
            DrawCircle((int)pp.pos.x, (int)(pp.pos.y+bob), 5, (Color){200,160,100,255});
        }
    }
    EndMode2D();
    DrawRectangle(0, 0, SCREEN_WIDTH, 50, (Color){10,12,20,220});
    DrawRectangleLinesEx((Rectangle){0,0,SCREEN_WIDTH,50}, 2, curPrep->theme);
    DrawText(TextFormat("PREP: %s", curPrep->title), 20, 14, 22, curPrep->theme);
    float timeLeft = prepMaxTime - prepTimer;
    Color timeCol = timeLeft < 20 ? RED : (timeLeft < 40 ? YELLOW : WHITE);
    DrawText(TextFormat("TIME: %.0f", timeLeft), SCREEN_WIDTH - 160, 14, 20, timeCol);
    DrawText("[ESC] Back to prep", 20, SCREEN_HEIGHT-28, 14, (Color){120,120,140,200});

    if (curPrep == &prepB) {
        /* Lives indicator (top-right, below time) */
        for (int lv = 0; lv < 3; lv++) {
            Color lc = lv < memLives ? (Color){80,255,140,255} : (Color){50,60,55,200};
            DrawRectangle(SCREEN_WIDTH - 110 + lv*28, 34, 20, 12, lc);
            DrawRectangleLinesEx((Rectangle){SCREEN_WIDTH-110+lv*28, 34, 20, 12}, 1,
                                 (Color){100,200,140,180});
        }
        DrawText("LIVES", SCREEN_WIDTH-150, 36, 12, (Color){100,180,130,200});
        /* Memory-hack HUD */
        if (memShowPhase) {
            /* Big countdown overlay */
            DrawRectangle(0, SCREEN_HEIGHT/2-55, SCREEN_WIDTH, 110,
                          (Color){0,0,0,180});
            DrawText("MEMORISE THE ORDER!", SCREEN_WIDTH/2 - MeasureText("MEMORISE THE ORDER!",28)/2,
                     SCREEN_HEIGHT/2-48, 28, (Color){80,220,255,255});
            /* Countdown bar */
            int barW = 400;
            int barX = SCREEN_WIDTH/2 - barW/2;
            float frac = memShowTimer / 4.0f;
            DrawRectangle(barX, SCREEN_HEIGHT/2+10, barW, 16, (Color){30,30,40,255});
            DrawRectangle(barX, SCREEN_HEIGHT/2+10, (int)(barW * frac), 16,
                          (Color){80,200,255,220});
            DrawRectangleLinesEx((Rectangle){(float)barX,(float)(SCREEN_HEIGHT/2+10),(float)barW,16},
                                 1, (Color){100,180,255,200});
            DrawText(TextFormat("%.1fs", memShowTimer),
                     SCREEN_WIDTH/2 - 18, SCREEN_HEIGHT/2+30, 18, WHITE);
        } else {
            /* Input-phase progress dots */
            const char *progLabel = TextFormat("TERMINALS: %d / 4", memNextHit);
            Color pc = memNextHit >= 4 ? GREEN : (Color){80,220,255,255};
            DrawText(progLabel, SCREEN_WIDTH/2 - MeasureText(progLabel,20)/2, 14, 20, pc);
            /* Mini dots row */
            for (int d2 = 0; d2 < 4; d2++) {
                int cx = SCREEN_WIDTH/2 - 45 + d2 * 30;
                int cy = SCREEN_HEIGHT - 20;
                Color dc = d2 < memNextHit ? GREEN : (Color){80,120,160,200};
                DrawCircle(cx, cy, 7, dc);
                DrawCircleLines(cx, cy, 7, WHITE);
            }
        }
        DrawText("WASD=Move  SHIFT=Run  Step on terminals in order",
                 SCREEN_WIDTH/2-240, SCREEN_HEIGHT-42, 14, (Color){120,130,150,180});
    } else {
        const char *keyStatus = pp.hasKey ? "KEY: ACQUIRED" : "KEY: NOT YET";
        Color ks = pp.hasKey ? GREEN : (Color){200,200,100,255};
        DrawText(keyStatus, SCREEN_WIDTH/2 - 80, 14, 20, ks);
        DrawText("WASD=Move  SHIFT=Run  Collect KEY then reach EXIT",
                 SCREEN_WIDTH/2-220, SCREEN_HEIGHT-28, 14, (Color){120,130,150,180});
    }
    if (tipTimer > 0) {
        float alpha = tipTimer > 2.5f ? 1.0f : tipTimer/2.5f;
        int tipW = MeasureText(tipText, 20);
        int tipX = (SCREEN_WIDTH - tipW) / 2;
        DrawRectangle(tipX-16, SCREEN_HEIGHT/2-20, tipW+32, 44, (Color){0,0,0,(unsigned char)(180*alpha)});
        DrawRectangleLinesEx((Rectangle){tipX-16, SCREEN_HEIGHT/2-20, tipW+32, 44}, 2,
                             (Color){curPrep->theme.r, curPrep->theme.g, curPrep->theme.b, (unsigned char)(255*alpha)});
        DrawText(tipText, tipX, SCREEN_HEIGHT/2-10, 20,
                 (Color){255,255,255,(unsigned char)(255*alpha)});
    }
    
    if (prepFailed) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){40, 0, 0, 220});
        DrawTextCentered("BUSTED!", SCREEN_HEIGHT/2 - 60, 60, RED);
        DrawTextCentered("Press ENTER to Retry", SCREEN_HEIGHT/2 + 10, 24, WHITE);
        DrawTextCentered("Press ESC to Quit", SCREEN_HEIGHT/2 + 50, 20, GRAY);
    }
}

void DrawMaze(void)     { DrawPrepLevel(); }
void DrawLockpick(void) { DrawPrepLevel(); }
void DrawHack(void)     { DrawPrepLevel(); }
