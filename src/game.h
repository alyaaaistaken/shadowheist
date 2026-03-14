#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "raymath.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

/* ── Constants ─────────────────────────────────────────── */
#define SCREEN_WIDTH   1280
#define SCREEN_HEIGHT  720
#define TILE_SIZE      64
#define PLAYER_SIZE    24
#define PLAYER_SPEED   160.0f
#define PLAYER_RUN_SPEED 300.0f
#define INVIS_DURATION 5.0f

#define MAX_MAP_W      60
#define MAX_MAP_H      45
#define MAX_GUARDS     10
#define MAX_NPCS       5
#define MAX_LOOT       20
#define MAX_DOORS      30
#define MAX_LASERS     15
#define MAX_TELEPORTERS 6
#define MAX_CAMERAS    10
#define MAX_WAYPOINTS  16
#define MAX_DISTRACTIONS 5
#define MAX_DIALOG     8
#define NUM_LEVELS     5

/* ── Enums ─────────────────────────────────────────────── */
typedef enum {
    STATE_MENU,
    STATE_LORE,
    STATE_LEVEL_SELECT,
    STATE_SETUP,
    STATE_HEIST,
    STATE_PAUSED,
    STATE_WIN,
    STATE_GAMEOVER,
    STATE_MINIGAME_MAZE,
    STATE_MINIGAME_LOCKPICK,
    STATE_MINIGAME_HACK,
    STATE_TRANSITION
} GameState;

typedef enum { DIR_DOWN=0, DIR_UP, DIR_LEFT, DIR_RIGHT } Direction;

typedef enum {
    TILE_EMPTY=0,
    TILE_FLOOR,
    TILE_WALL,
    TILE_WALL_ALT,
    TILE_WINDOW,
    TILE_DOOR_OPEN,
    TILE_DOOR_CLOSED,
    TILE_DOOR_LOCKED,
    TILE_DARK_ZONE,
    TILE_FURNITURE,
    TILE_SPAWN,  /* treated as floor */
    TILE_EXIT    /* treated as floor */
} TileType;

typedef enum {
    GUARD_PATROL,
    GUARD_SUSPICIOUS,
    GUARD_ALERT,
    GUARD_CHASE,
    GUARD_RETURN
} GuardState;

typedef enum {
    ITEM_NONE=0,
    ITEM_KEY,
    ITEM_LOCKPICK,
    ITEM_INVISIBILITY,
    ITEM_HACK_DEVICE,
    ITEM_DISTRACTION
} ItemType;

/* ── Structs ───────────────────────────────────────────── */
typedef struct {
    Vector2 pos;
    float speed;
    Direction dir;
    int animFrame;
    float animTimer;
    bool isRunning;
    bool isInvisible;
    float invisTimer;
    float detectionLevel;  /* 0‑100 */
    float stealProgress;   /* 0‑100 */
    bool isStealing;
    int stealingIndex;     /* which loot */
    int totalLoot;
    int targetLoot;        /* how much to steal to win */
    ItemType inventory[6];
    int inventoryCount;
    bool hasKey;
    bool hasLockpick;
    bool hasHackDevice;
    int distractions;
    ItemType readyTool;    /* tool readied via 1/2/3 — applied on next locked-door E press */
    bool alive;
    bool reachedExit;
} Player;

typedef struct {
    Vector2 pos;
    Vector2 waypoints[MAX_WAYPOINTS];
    int waypointCount;
    int currentWaypoint;
    bool waypointForward;
    float speed;
    float facingAngle;     /* radians */
    float visionHalfAngle; /* radians */
    float visionRange;     /* pixels */
    GuardState state;
    float stateTimer;
    Vector2 investigatePos;
    Direction facing;
    int animFrame;
    float animTimer;
    bool active;
} Guard;

typedef struct {
    Vector2 pos;
    int value;
    float stealTime;
    bool stolen;
    bool isObjective;
    int type; /* 0=cash 1=jewel 2=painting 3=gold 4=machine */
} LootItem;

typedef struct {
    int tileX, tileY;
    bool isLocked;
    bool isOpen;
} Door;

typedef struct {
    Vector2 start, end;
    bool isActive;
    float timer;
    float onTime, offTime;
    bool horizontal;
} Laser;

typedef struct {
    Vector2 posA, posB;
    bool active;
    float cooldown;
} Teleporter;

typedef struct {
    Vector2 pos;
    float baseAngle, sweepRange;
    float currentAngle, speed, range;
    bool sweepRight;
} SecurityCamera;

typedef struct {
    Vector2 pos;
    Direction facing;
    char name[32];
    char dialog[MAX_DIALOG][128];
    int dialogCount;
    int currentLine;
    bool active;
    bool talking;
    bool talked;
    int spriteType; /* 0=grandma 1=scientist 2=fence */
} NPC;

typedef struct {
    Vector2 pos;
    bool active;
    float timer;
} DistractionObj;

typedef struct {
    char name[64];
    char description[128];
    ItemType reward;
    int minigameType; /* 0=maze 1=lockpick 2=hack */
    bool completed;
} SetupMission;

typedef struct {
    int width, height;
    int tiles[MAX_MAP_H][MAX_MAP_W];
    Guard guards[MAX_GUARDS];  int guardCount;
    LootItem loot[MAX_LOOT];   int lootCount;
    Door doors[MAX_DOORS];     int doorCount;
    Laser lasers[MAX_LASERS];  int laserCount;
    Teleporter teleporters[MAX_TELEPORTERS]; int teleporterCount;
    SecurityCamera cameras[MAX_CAMERAS];     int cameraCount;
    NPC npcs[MAX_NPCS];        int npcCount;
    Vector2 playerSpawn;
    Vector2 exitPos;
    char levelName[64];
    int targetLoot;
    SetupMission setups[3];
    int setupCount;
    int themeWall;   /* texture set index */
    int themeFloor;
} LevelData;

/* Maze mini‑game */
typedef struct {
    int grid[31][31];
    int w, h;
    Vector2 playerPos;
    Vector2 exitPos;
    float timer, maxTime;
    bool completed, failed;
} MazeState;

/* Lock‑pick mini‑game */
typedef struct {
    float angle;
    float sweetSpot;
    float sweetSize;
    float tension;
    int attempts, maxAttempts;
    bool picking, completed, failed;
} LockpickState;

/* Hack (memory match) mini‑game */
typedef struct {
    int cards[16];
    bool revealed[16], matched[16];
    int first, second;
    float revealTimer;
    int pairsFound, totalPairs;
    int moves, maxMoves;
    bool completed, failed;
    bool waitingForFlip;
} HackState;

/* ── Textures ───────────────────────────────────────────── */
typedef struct {
    Texture2D wallTex[4];    /* brick, concrete, lab, mansion */
    Texture2D floorTex[5];   /* wood, tile, carpet, lab, marble */
    Texture2D doorClosedTex;
    Texture2D playerSheet;   /* 192x192 sprite sheet: 4 dirs x 4 frames (48x48 each) */
    Texture2D guardTex;
    Texture2D guardPoliceTex;
    Texture2D npcTex[3];     /* grandma, scientist, fence */
    Texture2D lootTex[10];   /* cash, jewel, painting, gold, machine, phone, laptop, trophy, vase, docs */
    Texture2D teleporterTex;
    Texture2D laserTex;
    Texture2D menuBgTex;
    Texture2D levelSelectBgTex;
    Texture2D levelBgTex[5];
    Texture2D banditPortraitTex;
    Texture2D loreBgTex;
    Texture2D loreSlideTex[5];   /* per-slide illustrated backgrounds */
    bool loaded;
} GameTextures;

/* ── Audio ──────────────────────────────────────────────── */
typedef struct {
    Music bgmNormal;
    Music bgmChase;
    Sound sfxRun;
    Sound sfxSteal;
    Sound sfxAlert;
    Sound sfxExit;
    Sound sfxDoor;
    Sound sfxCaught;   /* sad horn — player caught */
    Sound sfxWin;      /* victory jingle */
    Sound sfxInvis;    /* invisibility whoosh */
    bool loaded;
} GameAudio;

/* ── Master Game State ──────────────────────────────────── */
typedef struct {
    GameState state, prevState;
    int currentLevel;
    bool levelsUnlocked[NUM_LEVELS];
    bool showedLore;

    Player player;
    LevelData level;
    Camera2D cam;

    DistractionObj distractions[MAX_DISTRACTIONS];
    int distractionCount;

    MazeState maze;
    LockpickState lockpick;
    HackState hack;
    int currentSetupIdx;

    /* transition */
    float transTimer;
    GameState transTarget;
    float transAlpha;

    GameTextures tex;
    GameAudio audio;

    float deltaTime;
    float gameTimer;
    bool debugMode;
    bool stateFirstFrame;  /* true for exactly one frame after state change */

    /* Popup notification (e.g. item used) */
    char popupText[64];
    float popupTimer;
    Color popupColor;

    /* Fog of War -------------------------------------------------- */
    bool fog[MAX_MAP_H][MAX_MAP_W];        /* tiles the player has EVER seen  */
    bool fovVisible[MAX_MAP_H][MAX_MAP_W]; /* tiles visible THIS frame (BFS)  */
} Game;

extern Game game;

/* ── Core API ───────────────────────────────────────────── */
void GameInit(void);
void GameUpdate(void);
void GameDraw(void);
void GameUnload(void);
void ChangeState(GameState s);
void TransitionTo(GameState s);
void LoadLevel(int idx);
void ResetLevel(void);
void LoadGameTextures(void);
void UnloadGameTextures(void);
void LoadGameAudio(void);
void UnloadGameAudio(void);
void SaveGame(void);
void LoadSavedGame(void);

#endif /* GAME_H */
