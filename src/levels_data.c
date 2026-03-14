#include "levels.h"
#include <string.h>

/* ═══ LEVEL 4 — Research Lab (35x25) ═══ */
static const int map4[25][35] = {
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,0},
{0,3,1,1,1,1,1,3,8,8,8,1,1,1,3,1,1,1,1,1,3,1,1,1,1,1,1,1,3,1,1,1,1,3,0},
{0,3,1,1,9,1,1,6,8,8,8,1,9,1,6,1,1,9,1,1,6,1,1,1,1,1,9,1,6,1,1,1,1,3,0},
{0,3,1,1,1,1,1,3,8,8,8,1,1,1,3,1,1,1,1,1,3,1,1,1,1,1,1,1,3,1,1,9,1,3,0},
{0,3,3,3,6,3,3,3,3,3,6,3,3,3,3,3,3,6,3,3,3,3,3,6,3,3,3,3,3,3,6,3,3,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,1,1,1,9,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,9,1,1,1,1,1,3,0},
{0,3,3,3,3,3,6,3,3,3,6,3,3,3,3,3,3,3,6,3,3,3,3,3,6,3,3,3,3,3,3,3,3,3,0},
{0,3,8,8,8,8,8,3,1,1,1,1,1,1,3,1,1,1,1,1,1,1,3,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,8,8,8,8,8,7,1,1,1,1,9,1,7,1,1,1,1,1,9,1,7,1,1,1,1,1,1,1,9,1,1,3,0},
{0,3,8,8,8,8,8,3,1,1,1,1,1,1,3,1,1,1,1,1,1,1,3,1,1,1,1,9,1,1,1,1,1,3,0},
{0,3,8,8,8,8,8,3,1,1,9,1,1,1,3,1,1,9,1,1,1,1,3,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,6,3,3,3,3,3,3,3,3,3,6,3,3,3,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,1,1,1,9,1,1,1,1,1,9,1,1,1,1,1,1,1,1,1,1,1,1,9,1,1,1,1,1,1,1,1,3,0},
{0,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,6,3,3,3,3,3,3,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,10,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void LoadLevel4(LevelData *ld) {
    ld->width=35; ld->height=25;
    for(int y=0;y<25;y++) for(int x=0;x<35;x++) ld->tiles[y][x]=map4[y][x];
    snprintf(ld->levelName,64,"Level 4: Lab Infiltration");
    ld->themeWall=2; ld->themeFloor=3; ld->targetLoot=550;
    ld->playerSpawn=(Vector2){27*64+32,23*64+32};
    ld->exitPos=(Vector2){27*64+32,20*64+32};
    ld->guardCount=4;
    ld->guards[0]=(Guard){.pos={8*64+32,7*64+32},.speed=85,.facingAngle=0,.visionHalfAngle=0.5f,.visionRange=190,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[0].waypoints[0]=(Vector2){3*64+32,7*64+32}; ld->guards[0].waypoints[1]=(Vector2){16*64+32,7*64+32};
    ld->guards[0].waypoints[2]=(Vector2){16*64+32,9*64+32}; ld->guards[0].waypoints[3]=(Vector2){3*64+32,9*64+32};
    ld->guards[1]=(Guard){.pos={26*64+32,7*64+32},.speed=80,.facingAngle=PI,.visionHalfAngle=0.5f,.visionRange=185,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=3};
    ld->guards[1].waypoints[0]=(Vector2){20*64+32,7*64+32}; ld->guards[1].waypoints[1]=(Vector2){32*64+32,7*64+32}; ld->guards[1].waypoints[2]=(Vector2){32*64+32,9*64+32};
    /* G2/G3: use rows 16-17 only — row 18 has furniture at x=5,11,24 */
    ld->guards[2]=(Guard){.pos={10*64+32,16*64+32},.speed=75,.facingAngle=0,.visionHalfAngle=0.5f,.visionRange=180,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[2].waypoints[0]=(Vector2){3*64+32,16*64+32};
    ld->guards[2].waypoints[1]=(Vector2){16*64+32,16*64+32};
    ld->guards[2].waypoints[2]=(Vector2){16*64+32,17*64+32};
    ld->guards[2].waypoints[3]=(Vector2){3*64+32,17*64+32};
    ld->guards[3]=(Guard){.pos={25*64+32,16*64+32},.speed=90,.facingAngle=PI,.visionHalfAngle=0.6f,.visionRange=200,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[3].waypoints[0]=(Vector2){20*64+32,16*64+32};
    ld->guards[3].waypoints[1]=(Vector2){32*64+32,16*64+32};
    ld->guards[3].waypoints[2]=(Vector2){32*64+32,17*64+32};
    ld->guards[3].waypoints[3]=(Vector2){20*64+32,17*64+32};
    ld->lootCount=8;
    ld->loot[0]=(LootItem){.pos={4*64+32,3*64+32},.value=80,.stealTime=2.5f,.type=1};   /* gem */
    ld->loot[1]=(LootItem){.pos={12*64+32,3*64+32},.value=70,.stealTime=2.0f,.type=6};  /* laptop */
    ld->loot[2]=(LootItem){.pos={25*64+32,3*64+32},.value=90,.stealTime=2.5f,.type=3};  /* gold */
    ld->loot[3]=(LootItem){.pos={4*64+32,12*64+32},.value=120,.stealTime=4.0f,.type=2}; /* painting */
    ld->loot[4]=(LootItem){.pos={25*64+32,13*64+32},.value=100,.stealTime=3.0f,.type=8};/* vase */
    ld->loot[5]=(LootItem){.pos={18*64+32,3*64+32},.value=80,.stealTime=2.0f,.type=7};  /* trophy */
    ld->loot[6]=(LootItem){.pos={18*64+32,13*64+32},.value=60,.stealTime=1.5f,.type=5}; /* phone */
    ld->loot[7]=(LootItem){.pos={10*64+32,17*64+32},.value=70,.stealTime=2.0f,.type=9}; /* docs */
    ld->teleporterCount=1;
    ld->teleporters[0]=(Teleporter){.posA={4*64+32,8*64+32},.posB={30*64+32,8*64+32},.active=true};
    /* 2 cameras — justify the HACK_DEVICE prep reward */
    ld->cameraCount=2;
    ld->cameras[0]=(SecurityCamera){.pos={17*64+32,1*64+48},.baseAngle=PI/2,.sweepRange=1.1f,.currentAngle=PI/2,.speed=0.9f,.range=220};
    ld->cameras[1]=(SecurityCamera){.pos={17*64+32,10*64+16},.baseAngle=PI/2,.sweepRange=0.85f,.currentAngle=PI/2,.speed=0.75f,.range=190};
    ld->laserCount=2;
    ld->lasers[0]=(Laser){.start={7*64.0f,11*64.0f},.end={7*64.0f,15*64.0f},.isActive=true,.onTime=2.0f,.offTime=2.5f};
    ld->lasers[1]=(Laser){.start={23*64.0f,11*64.0f},.end={23*64.0f,15*64.0f},.isActive=true,.onTime=2.5f,.offTime=2.0f};
    ld->npcCount=1;
    NPC *sci=&ld->npcs[0]; sci->active=true; sci->pos=(Vector2){17*64+32,3*64+32}; sci->facing=DIR_DOWN;
    snprintf(sci->name,32,"Dr. Volkov"); sci->spriteType=1; sci->dialogCount=3;
    snprintf(sci->dialog[0],128,"Hmm? Another intruder? How tedious.");
    snprintf(sci->dialog[1],128,"My experiments are worth billions...");
    snprintf(sci->dialog[2],128,"The dark rooms hide many secrets.");
    ld->setupCount=2;
    snprintf(ld->setups[0].name,64,"Crack the Lab Lock");
    snprintf(ld->setups[0].description,128,"Pick the lab entrance lock.");
    ld->setups[0].reward=ITEM_LOCKPICK; ld->setups[0].minigameType=1;
    snprintf(ld->setups[1].name,64,"Steal Invisibility Serum");
    snprintf(ld->setups[1].description,128,"Navigate the storage maze for the serum.");
    ld->setups[1].reward=ITEM_INVISIBILITY; ld->setups[1].minigameType=0;
}

/* ═══ LEVEL 5 — Infinity Vault (40x28) ═══ */
static const int map5[28][40] = {
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,3,3,3,3,4,3,3,3,3,3,3,4,3,3,3,3,3,3,3,4,3,3,3,3,3,3,4,3,3,3,3,3,3,3,4,3,3,3,0},
{0,3,1,1,1,1,1,1,3,1,1,1,1,1,1,3,1,1,1,1,1,1,1,3,1,1,1,1,1,1,3,1,1,1,1,1,1,1,3,0},
{0,3,1,1,9,1,1,1,6,1,1,1,9,1,1,6,1,1,1,1,9,1,1,6,1,1,1,1,1,1,6,1,1,9,1,1,1,1,3,0},
{0,4,1,1,1,1,1,1,3,1,1,1,1,1,1,3,1,1,1,1,1,1,1,3,1,1,1,9,1,1,3,1,1,1,1,1,9,1,4,0},
{0,3,3,3,3,6,3,3,3,3,3,6,3,3,3,3,3,3,6,3,3,3,3,3,3,3,6,3,3,3,3,3,3,6,3,3,3,3,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,4,1,1,1,1,1,1,1,1,1,9,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,9,1,1,1,1,1,1,1,1,4,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,3,3,6,3,3,3,3,3,3,3,3,6,3,3,3,3,3,3,3,6,3,3,3,3,3,3,6,3,3,3,3,3,3,3,3,3,3,0},
{0,3,8,8,8,8,8,3,1,1,1,1,1,1,3,8,8,8,8,8,8,8,3,1,1,1,1,1,1,1,3,8,8,8,8,8,8,8,3,0},
{0,3,8,8,8,8,8,7,1,1,1,1,9,1,7,8,8,8,8,8,8,8,7,1,1,1,1,1,9,1,7,8,8,8,8,8,8,8,3,0},
{0,3,8,8,8,8,8,3,1,1,1,1,1,1,3,8,8,8,8,8,8,8,3,1,1,1,1,1,1,1,3,8,8,8,8,8,8,8,3,0},
{0,3,3,3,3,3,3,3,3,3,6,3,3,3,3,3,3,3,6,3,3,3,3,3,3,6,3,3,3,3,3,3,3,6,3,3,3,3,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,0},
{0,4,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4,0},
{0,3,1,1,9,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,9,1,1,3,0},
{0,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,7,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,0},
/* r20 inner vault — pillar clusters at far corners (x=3-6, x=32-35); guard patrols x=10-28 */
{0,3,1,1,3,3,3,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,3,3,3,1,1,1,3,0},
/* r21 inner vault floor — display cases (9) flanking the pillars */
{0,3,1,1,1,9,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,9,1,1,1,1,3,0},
{0,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,10,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void LoadLevel5(LevelData *ld) {
    ld->width=40; ld->height=28;
    for(int y=0;y<28;y++) for(int x=0;x<40;x++) ld->tiles[y][x]=map5[y][x];
    snprintf(ld->levelName,64,"Level 5: The Infinity Vault");
    ld->themeWall=3; ld->themeFloor=4; ld->targetLoot=950;
    ld->playerSpawn=(Vector2){19*64+32,26*64+32};
    ld->exitPos=(Vector2){19*64+32,23*64+32};

    /* ── 7 guards (was 5) ─────────────────────────────────────── */
    ld->guardCount=7;

    /* Guard 0: top-left section, faster + wider cone */
    ld->guards[0]=(Guard){.pos={8*64+32,7*64+32},.speed=105,.facingAngle=0,
        .visionHalfAngle=0.62f,.visionRange=215,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[0].waypoints[0]=(Vector2){3*64+32,7*64+32};
    ld->guards[0].waypoints[1]=(Vector2){18*64+32,7*64+32};
    ld->guards[0].waypoints[2]=(Vector2){18*64+32,9*64+32};
    ld->guards[0].waypoints[3]=(Vector2){3*64+32,9*64+32};

    /* Guard 1: top-right section, faster + wider cone */
    ld->guards[1]=(Guard){.pos={30*64+32,7*64+32},.speed=100,.facingAngle=PI,
        .visionHalfAngle=0.62f,.visionRange=215,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[1].waypoints[0]=(Vector2){22*64+32,7*64+32};
    ld->guards[1].waypoints[1]=(Vector2){37*64+32,7*64+32};
    ld->guards[1].waypoints[2]=(Vector2){37*64+32,9*64+32};
    ld->guards[1].waypoints[3]=(Vector2){22*64+32,9*64+32};

    /* Guard 2: bottom-left — rows 15-17 only (row 18 has furniture at x=4,35) */
    ld->guards[2]=(Guard){.pos={10*64+32,15*64+32},.speed=100,.facingAngle=0,
        .visionHalfAngle=0.60f,.visionRange=210,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[2].waypoints[0]=(Vector2){3*64+32,15*64+32};
    ld->guards[2].waypoints[1]=(Vector2){18*64+32,15*64+32};
    ld->guards[2].waypoints[2]=(Vector2){18*64+32,17*64+32};
    ld->guards[2].waypoints[3]=(Vector2){3*64+32,17*64+32};

    /* Guard 3: bottom-right — rows 15-17 only */
    ld->guards[3]=(Guard){.pos={30*64+32,15*64+32},.speed=100,.facingAngle=PI,
        .visionHalfAngle=0.60f,.visionRange=210,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[3].waypoints[0]=(Vector2){22*64+32,15*64+32};
    ld->guards[3].waypoints[1]=(Vector2){37*64+32,15*64+32};
    ld->guards[3].waypoints[2]=(Vector2){37*64+32,17*64+32};
    ld->guards[3].waypoints[3]=(Vector2){22*64+32,17*64+32};

    /* Guard 4: inner vault guardian — wide slow sweep around the Machine */
    ld->guards[4]=(Guard){.pos={19*64+32,21*64+32},.speed=95,.facingAngle=-PI/2,
        .visionHalfAngle=0.65f,.visionRange=220,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[4].waypoints[0]=(Vector2){10*64+32,21*64+32};
    ld->guards[4].waypoints[1]=(Vector2){28*64+32,21*64+32};
    ld->guards[4].waypoints[2]=(Vector2){28*64+32,20*64+32};
    ld->guards[4].waypoints[3]=(Vector2){10*64+32,20*64+32};

    /* Guard 5: patrols the LEFT open corridor section (rows 11-13, x=8-13).
       The corridor has locked doors at x=7,14,22,30 that prevent a full sweep —
       patrol within the open floor segment between the dark rooms. */
    ld->guards[5]=(Guard){.pos={8*64+32,12*64+32},.speed=72,.facingAngle=0,
        .visionHalfAngle=0.58f,.visionRange=200,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[5].waypoints[0]=(Vector2){8*64+32,11*64+32};
    ld->guards[5].waypoints[1]=(Vector2){13*64+32,11*64+32};
    ld->guards[5].waypoints[2]=(Vector2){13*64+32,13*64+32};
    ld->guards[5].waypoints[3]=(Vector2){8*64+32,13*64+32};

    /* Guard 6 (NEW): The Roamer — diagonal cross-patrol between top and
       bottom floors, covering the open doors between sections. */
    ld->guards[6]=(Guard){.pos={19*64+32,6*64+32},.speed=80,.facingAngle=-PI/2,
        .visionHalfAngle=0.55f,.visionRange=205,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[6].waypoints[0]=(Vector2){19*64+32,3*64+32};   /* top centre */
    ld->guards[6].waypoints[1]=(Vector2){36*64+32,3*64+32};   /* top right */
    ld->guards[6].waypoints[2]=(Vector2){36*64+32,9*64+32};   /* before corridor */
    ld->guards[6].waypoints[3]=(Vector2){19*64+32,9*64+32};   /* back to centre */

    /* ── Loot (9 items, $1000 total — need $950 so skip nothing) ── */
    ld->lootCount=9;
    ld->loot[0]=(LootItem){.pos={4*64+32,3*64+32},.value=100,.stealTime=2.5f,.type=1};
    ld->loot[1]=(LootItem){.pos={12*64+32,3*64+32},.value=80,.stealTime=2.0f,.type=0};
    ld->loot[2]=(LootItem){.pos={25*64+32,3*64+32},.value=90,.stealTime=2.0f,.type=3};
    ld->loot[3]=(LootItem){.pos={35*64+32,3*64+32},.value=80,.stealTime=2.5f,.type=8};
    ld->loot[4]=(LootItem){.pos={10*64+32,12*64+32},.value=120,.stealTime=3.5f,.type=2};/* painting */
    ld->loot[5]=(LootItem){.pos={28*64+32,12*64+32},.value=100,.stealTime=3.5f,.type=7};/* trophy */
    ld->loot[6]=(LootItem){.pos={19*64+32,3*64+32},.value=80,.stealTime=2.0f,.type=6};
    ld->loot[7]=(LootItem){.pos={35*64+32,15*64+32},.value=70,.stealTime=1.5f,.type=5};
    /* Infinity Machine: steal time bumped to 9s — heart-pounding */
    ld->loot[8]=(LootItem){.pos={19*64+32,20*64+32},.value=280,.stealTime=9.0f,.type=4,.isObjective=true};

    /* ── Teleporters ─────────────────────────────────────────── */
    ld->teleporterCount=2;
    ld->teleporters[0]=(Teleporter){.posA={4*64+32,8*64+32},.posB={35*64+32,8*64+32},.active=true};
    ld->teleporters[1]=(Teleporter){.posA={4*64+32,17*64+32},.posB={35*64+32,17*64+32},.active=true};

    /* ── 6 lasers (was 4) — staggered timing, no obvious safe window ─ */
    ld->laserCount=6;
    ld->lasers[0]=(Laser){.start={7*64.0f,11*64.0f},.end={7*64.0f,14*64.0f},.isActive=true,.onTime=2.0f,.offTime=1.8f};
    ld->lasers[1]=(Laser){.start={22*64.0f,11*64.0f},.end={22*64.0f,14*64.0f},.isActive=true,.onTime=2.5f,.offTime=1.2f};
    ld->lasers[2]=(Laser){.start={14*64.0f,11*64.0f},.end={14*64.0f,14*64.0f},.isActive=true,.onTime=1.4f,.offTime=2.0f};
    ld->lasers[3]=(Laser){.start={33*64.0f,11*64.0f},.end={33*64.0f,14*64.0f},.isActive=true,.onTime=2.0f,.offTime=1.6f};
    /* Laser 4 (NEW): blocks centre lane of corridor — short window */
    ld->lasers[4]=(Laser){.start={19*64.0f,11*64.0f},.end={19*64.0f,14*64.0f},.isActive=true,.onTime=1.8f,.offTime=1.2f};
    /* Laser 5 (NEW): near the inner vault entrance — last line of defence */
    ld->lasers[5]=(Laser){.start={10*64.0f,14*64.0f},.end={28*64.0f,14*64.0f},.isActive=false,.horizontal=true,.onTime=2.2f,.offTime=1.8f};

    /* ── 5 cameras (was 3) ───────────────────────────────────── */
    ld->cameraCount=5;
    /* Existing three */
    ld->cameras[0]=(SecurityCamera){.pos={19*64+32,1*64+48},.baseAngle=PI/2,.sweepRange=1.2f,.currentAngle=PI/2,.speed=1.0f,.range=230};
    ld->cameras[1]=(SecurityCamera){.pos={1*64+48,10*64+32},.baseAngle=0,.sweepRange=0.9f,.currentAngle=0,.speed=0.8f,.range=210};
    ld->cameras[2]=(SecurityCamera){.pos={38*64+16,10*64+32},.baseAngle=PI,.sweepRange=0.9f,.currentAngle=PI,.speed=0.8f,.range=210};
    /* Camera 3 (NEW): watches the corridor from the top wall — deadly */
    ld->cameras[3]=(SecurityCamera){.pos={28*64+32,10*64+16},.baseAngle=PI/2,.sweepRange=0.7f,.currentAngle=PI/2,.speed=1.1f,.range=180};
    /* Camera 4 (NEW): watches the Infinity Machine itself */
    ld->cameras[4]=(SecurityCamera){.pos={19*64+32,19*64+16},.baseAngle=PI/2,.sweepRange=0.6f,.currentAngle=PI/2,.speed=0.9f,.range=160};

    /* ── NPC ─────────────────────────────────────────────────── */
    ld->npcCount=1;
    NPC *fence=&ld->npcs[0]; fence->active=true;
    fence->pos=(Vector2){10*64+32,3*64+32}; fence->facing=DIR_DOWN;
    snprintf(fence->name,32,"The Fence"); fence->spriteType=2; fence->dialogCount=4;
    snprintf(fence->dialog[0],128,"Seven guards. Five cameras. Six lasers.");
    snprintf(fence->dialog[1],128,"Guards watching every open corridor between the vaults.");
    snprintf(fence->dialog[2],128,"The Machine takes 9 seconds to pull. Good luck.");
    snprintf(fence->dialog[3],128,"Do ALL the prep. Trust me. ALL of it.");

    /* ── Setup missions ──────────────────────────────────────── */
    ld->setupCount=3;
    snprintf(ld->setups[0].name,64,"Vault Keycard");
    snprintf(ld->setups[0].description,128,"Navigate the security maze for vault access.");
    ld->setups[0].reward=ITEM_KEY; ld->setups[0].minigameType=0;
    snprintf(ld->setups[1].name,64,"Disable Security Grid");
    snprintf(ld->setups[1].description,128,"Hack the terminal to weaken lasers.");
    ld->setups[1].reward=ITEM_HACK_DEVICE; ld->setups[1].minigameType=2;
    snprintf(ld->setups[2].name,64,"Ghost Protocol");
    snprintf(ld->setups[2].description,128,"Pick the armory lock for the invisibility cloak.");
    ld->setups[2].reward=ITEM_INVISIBILITY; ld->setups[2].minigameType=1;
}
