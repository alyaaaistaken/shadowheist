#include "levels.h"
#include <string.h>

/*  0=Empty 1=Floor 2=Wall 3=WallAlt 4=Window
    5=DoorOpen 6=DoorClosed 7=DoorLocked 8=DarkZone
    9=Furniture 10=Spawn 11=Exit */

/* ═══ LEVEL 1 — Tutorial House (20x15) ═══
   Room layout (x,y):
     Living Room  x=3-6  y=2-4  — cash loot at (5,3)
     Bedroom      x=9-16 y=2-4  — gem loot at (14,3), behind locked door
     Mid wall     y=5    open door x=5, LOCKED door x=11
     Wide Hallway y=6-7  guard patrol  (hall tables at x=4,14)
     Kitchen      x=3-6  y=8-9  — phone loot at (5,9)
     Back Room    x=9-16 y=8-9  — docs loot at (14,8)
     Front wall   y=10   exit door x=9
   ════════════════════════════════════════════════ */
/*  Key:  0=empty 1=floor 2=wall 4=window 6=door 7=locked 9=furniture 10=spawn
    Living room: x=3-6 y=2-4    Bedroom: x=9-16 y=2-4 (locked door x=11 row5)
    Hallway: x=3-16 y=6-7       Kitchen: x=3-7  y=8-9   Back room: x=9-16 y=8-9 */
static const int map1[15][20] = {
/* r0  empty border */
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
/* r1  exterior top wall — windows at x=4, x=10, x=15 */
{0,0,2,2,4,2,2,2,2,2,4,2,2,2,2,4,2,2,0,0},
/* r2  upper room tops — shelves/chests against the north wall */
{0,0,2,9,1,1,9,2,9,1,1,9,1,9,1,1,9,2,0,0},
/* r3  living-room left (sofa+bookcase) | bedroom right (bed+dresser) */
{0,0,4,1,9,1,1,2,1,1,9,1,1,9,1,1,1,2,0,0},
/* r4  more furniture, connecting door at x=7 */
{0,0,2,9,1,1,1,6,1,9,1,1,1,1,1,1,9,4,0,0},
/* r5  mid wall — open x=5, LOCKED x=11 */
{0,0,2,2,2,6,2,2,2,2,2,7,2,2,2,2,2,2,0,0},
/* r6  wide hallway — guard patrols, no clutter centre */
{0,0,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,0,0},
/* r7  hallway edges: small hall-tables (barrels) each side */
{0,0,4,9,1,1,1,1,1,1,1,1,1,1,1,1,9,4,0,0},
/* r8  lower section — x=14 kept clear for docs loot + guard waypoint */
{0,0,2,1,9,9,1,1,1,1,1,1,1,1,1,9,1,2,0,0},
/* r9  kitchen clutter + back-room loot corner */
{0,0,2,9,1,1,9,1,1,1,1,1,1,9,1,9,9,2,0,0},
/* r10 exterior bottom wall — front door at x=9 */
{0,0,2,2,2,2,2,2,2,6,2,2,2,2,2,2,2,2,0,0},
/* r11 outside path (exit tile placed by game.c at x=9) */
{0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0},
/* r12 outside path */
{0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0},
/* r13 player spawn — outside the front door */
{0,0,0,0,0,0,0,0,0,10,0,0,0,0,0,0,0,0,0,0},
/* r14 empty */
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

static void LoadLevel1(LevelData *ld) {
    ld->width=20; ld->height=15;
    for(int y=0;y<15;y++) for(int x=0;x<20;x++) ld->tiles[y][x]=map1[y][x];
    snprintf(ld->levelName,64,"Level 1: The Tutorial House");
    ld->themeWall=0; ld->themeFloor=0; ld->targetLoot=80;
    ld->playerSpawn=(Vector2){9*64+32,13*64+32};
    ld->exitPos=(Vector2){9*64+32,11*64+32};

    /* Guard patrols the hallway (rows 6-7) and dips into lower floor */
    ld->guardCount=1;
    ld->guards[0]=(Guard){.pos={8*64+32,6*64+32},.speed=60,.facingAngle=0,
        .visionHalfAngle=0.6f,.visionRange=155,.state=GUARD_PATROL,.active=true,
        .waypointForward=true,.waypointCount=4};
    ld->guards[0].waypoints[0]=(Vector2){3*64+32,6*64+32};   /* hallway left  */
    ld->guards[0].waypoints[1]=(Vector2){14*64+32,6*64+32};  /* hallway right */
    ld->guards[0].waypoints[2]=(Vector2){14*64+32,8*64+32};  /* lower right   */
    ld->guards[0].waypoints[3]=(Vector2){6*64+32,8*64+32};   /* lower left (x=6 — avoids furniture at x=4,5) */

    /* Four loot items — distinct positions, no overlap with NPC */
    ld->lootCount=4;
    ld->loot[0]=(LootItem){.pos={14*64+32,3*64+32},.value=40,.stealTime=2.0f,.type=1}; /* gem   — bedroom (locked) */
    ld->loot[1]=(LootItem){.pos={5*64+32, 3*64+32},.value=30,.stealTime=1.5f,.type=0}; /* cash  — living room      */
    ld->loot[2]=(LootItem){.pos={14*64+32,8*64+32},.value=20,.stealTime=1.0f,.type=9}; /* docs  — back room        */
    ld->loot[3]=(LootItem){.pos={5*64+32, 9*64+32},.value=10,.stealTime=1.0f,.type=5}; /* phone — kitchen          */

    /* Grandma Rosie — inside the hallway, clearly distinct from loot */
    ld->npcCount=1;
    NPC *gm=&ld->npcs[0]; gm->active=true;
    gm->pos=(Vector2){9*64+32,7*64+32}; gm->facing=DIR_DOWN;
    snprintf(gm->name,32,"Grandma Rosie"); gm->spriteType=0; gm->dialogCount=4;
    snprintf(gm->dialog[0],128,"Rex! I heard what your old crew did. Shameful.");
    snprintf(gm->dialog[1],128,"Use WASD to sneak around. SHIFT runs — but he'll hear you!");
    snprintf(gm->dialog[2],128,"Stand near valuables and hold E to steal 'em. Don't rush it.");
    snprintf(gm->dialog[3],128,"See that yellow cone? That's his vision. Stay OUT of it, dear.");

    ld->setupCount=1;
    snprintf(ld->setups[0].name,64,"Find the Master Key");
    snprintf(ld->setups[0].description,128,"Navigate the maze to retrieve the bedroom key.");
    ld->setups[0].reward=ITEM_KEY; ld->setups[0].minigameType=0;
}

/* ═══ LEVEL 2 — Suburban Home (25x18) ═══ */
static const int map2[18][25] = {
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,2,2,4,2,2,2,2,2,2,2,4,2,2,2,2,2,2,4,2,2,2,2,2,0},
{0,2,1,1,1,1,2,1,1,1,1,1,1,1,2,1,1,1,1,1,1,1,9,2,0},
{0,4,1,1,1,1,7,1,1,9,1,1,1,1,6,1,1,1,1,1,1,1,1,2,0},
{0,2,1,9,1,1,2,1,1,1,1,1,1,1,2,1,9,1,1,1,1,1,1,4,0},
{0,2,2,2,2,6,2,2,2,2,2,6,2,2,2,2,2,2,6,2,2,2,2,2,0},
{0,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,0},
{0,4,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4,0},
{0,2,1,1,1,9,1,1,1,1,1,1,1,1,1,1,1,9,1,1,1,1,1,2,0},
{0,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,0},
{0,2,2,2,6,2,2,2,2,2,6,2,2,2,2,2,2,2,6,2,2,2,2,2,0},
{0,2,1,1,1,1,1,2,1,1,1,1,1,2,1,1,1,1,1,1,1,9,1,2,0},
{0,4,1,1,9,1,1,2,1,1,1,9,1,2,1,1,1,1,1,1,1,1,1,4,0},
{0,2,1,1,1,1,1,2,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,2,0},
{0,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,6,2,2,2,2,2,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,10,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

static void LoadLevel2(LevelData *ld) {
    ld->width=25; ld->height=18;
    for(int y=0;y<18;y++) for(int x=0;x<25;x++) ld->tiles[y][x]=map2[y][x];
    snprintf(ld->levelName,64,"Level 2: Suburban Job");
    ld->themeWall=0; ld->themeFloor=0; ld->targetLoot=200;
    ld->playerSpawn=(Vector2){18*64+32,16*64+32};
    ld->exitPos=(Vector2){18*64+32,15*64+32};
    ld->guardCount=2;
    ld->guards[0]=(Guard){.pos={6*64+32,7*64+32},.speed=70,.facingAngle=0,
        .visionHalfAngle=0.55f,.visionRange=170,.state=GUARD_PATROL,.active=true,
        .waypointForward=true,.waypointCount=4};
    ld->guards[0].waypoints[0]=(Vector2){3*64+32,7*64+32};
    ld->guards[0].waypoints[1]=(Vector2){10*64+32,7*64+32};
    ld->guards[0].waypoints[2]=(Vector2){10*64+32,9*64+32};
    ld->guards[0].waypoints[3]=(Vector2){3*64+32,9*64+32};
    ld->guards[1]=(Guard){.pos={18*64+32,8*64+32},.speed=65,.facingAngle=PI,
        .visionHalfAngle=0.5f,.visionRange=160,.state=GUARD_PATROL,.active=true,
        .waypointForward=true,.waypointCount=3};
    ld->guards[1].waypoints[0]=(Vector2){14*64+32,7*64+32};
    ld->guards[1].waypoints[1]=(Vector2){22*64+32,7*64+32};
    ld->guards[1].waypoints[2]=(Vector2){22*64+32,12*64+32};
    ld->lootCount=6;
    ld->loot[0]=(LootItem){.pos={3*64+32,3*64+32},.value=60,.stealTime=2.0f,.type=1};   /* gem */
    ld->loot[1]=(LootItem){.pos={9*64+32,3*64+32},.value=40,.stealTime=1.5f,.type=0};   /* cash */
    ld->loot[2]=(LootItem){.pos={21*64+32,2*64+32},.value=50,.stealTime=2.0f,.type=7};  /* trophy */
    ld->loot[3]=(LootItem){.pos={3*64+32,12*64+32},.value=70,.stealTime=3.0f,.type=2};  /* painting */
    ld->loot[4]=(LootItem){.pos={20*64+32,12*64+32},.value=30,.stealTime=1.2f,.type=5}; /* phone */
    ld->loot[5]=(LootItem){.pos={10*64+32,12*64+32},.value=30,.stealTime=1.5f,.type=6}; /* laptop */
    ld->setupCount=1;
    snprintf(ld->setups[0].name,64,"Lockpick Training");
    snprintf(ld->setups[0].description,128,"Master the lockpick to open the safe room.");
    ld->setups[0].reward=ITEM_LOCKPICK; ld->setups[0].minigameType=1;
}

/* ═══ LEVEL 3 — Corporate Office (30x22) ═══ */
static const int map3[22][30] = {
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,2,2,2,4,2,2,2,2,2,2,2,2,2,2,4,2,2,2,2,2,2,4,2,2,2,2,2,2,0},
{0,2,1,1,1,1,1,2,1,1,9,1,1,1,2,1,1,1,1,1,2,1,1,1,1,1,9,1,2,0},
{0,2,1,1,1,1,1,6,1,1,1,1,1,1,6,1,1,9,1,1,6,1,1,1,1,1,1,1,2,0},
{0,4,1,1,9,1,1,2,1,1,1,1,1,1,2,1,1,1,1,1,2,1,1,9,1,1,1,1,4,0},
{0,2,1,1,1,1,1,2,1,1,1,1,9,1,2,1,1,1,1,1,2,1,1,1,1,1,1,1,2,0},
{0,2,2,2,2,6,2,2,2,2,6,2,2,2,2,2,2,6,2,2,2,2,2,6,2,2,2,2,2,0},
/* r7  cubicle top walls (3=WALL_ALT); aisles at x=5,9,13,17,21,25 */
{0,2,3,3,3,1,3,3,3,1,3,3,3,1,3,3,3,1,3,3,3,1,3,3,3,1,1,1,2,0},
/* r8  cubicle interiors — desk (9) mid each bay, floor in aisles */
{0,2,1,9,1,1,1,9,1,1,1,9,1,1,1,9,1,1,1,9,1,1,1,9,1,1,1,1,2,0},
/* r9  clear east-west patrol corridor */
{0,4,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4,0},
/* r10 clear second patrol corridor */
{0,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,0},
{0,2,2,2,2,2,6,2,2,2,2,2,2,6,2,2,2,2,2,6,2,2,2,2,2,2,2,2,2,0},
{0,2,1,1,1,1,1,1,2,1,1,1,1,1,2,1,1,1,1,1,2,1,1,9,1,1,1,1,2,0},
{0,2,1,9,1,1,1,1,7,1,1,1,9,1,7,1,1,1,1,1,7,1,1,1,1,1,1,1,2,0},
{0,4,1,1,1,1,1,1,2,1,1,1,1,1,2,1,1,1,1,1,2,1,1,1,1,1,1,1,4,0},
{0,2,1,1,1,1,1,1,2,1,1,1,1,1,2,1,1,9,1,1,2,1,1,1,1,9,1,1,2,0},
{0,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,6,2,2,2,2,2,2,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,10,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

static void LoadLevel3(LevelData *ld) {
    ld->width=30; ld->height=22;
    for(int y=0;y<22;y++) for(int x=0;x<30;x++) ld->tiles[y][x]=map3[y][x];
    snprintf(ld->levelName,64,"Level 3: Corporate Raid");
    ld->themeWall=1; ld->themeFloor=1; ld->targetLoot=300;
    ld->playerSpawn=(Vector2){22*64+32,20*64+32};
    ld->exitPos=(Vector2){22*64+32,17*64+32};
    ld->guardCount=3;
    /* G0: left patrol corridor (rows 9-10) — speed reduced for level 3 */
    ld->guards[0]=(Guard){.pos={6*64+32,9*64+32},.speed=58,.facingAngle=0,.visionHalfAngle=0.48f,.visionRange=160,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[0].waypoints[0]=(Vector2){3*64+32, 9*64+32};
    ld->guards[0].waypoints[1]=(Vector2){13*64+32, 9*64+32};
    ld->guards[0].waypoints[2]=(Vector2){13*64+32,10*64+32};
    ld->guards[0].waypoints[3]=(Vector2){3*64+32,10*64+32};
    /* G1: right patrol corridor (rows 9-10) */
    ld->guards[1]=(Guard){.pos={22*64+32,9*64+32},.speed=54,.facingAngle=PI,.visionHalfAngle=0.48f,.visionRange=160,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[1].waypoints[0]=(Vector2){15*64+32, 9*64+32};
    ld->guards[1].waypoints[1]=(Vector2){27*64+32, 9*64+32};
    ld->guards[1].waypoints[2]=(Vector2){27*64+32,10*64+32};
    ld->guards[1].waypoints[3]=(Vector2){15*64+32,10*64+32};
    /* G2: lower-left locked room only — confined patrol, no cross-door routing */
    ld->guards[2]=(Guard){.pos={4*64+32,13*64+32},.speed=50,.facingAngle=0,.visionHalfAngle=0.5f,.visionRange=150,.state=GUARD_PATROL,.active=true,.waypointForward=true,.waypointCount=4};
    ld->guards[2].waypoints[0]=(Vector2){4*64+32,12*64+32};
    ld->guards[2].waypoints[1]=(Vector2){6*64+32,12*64+32};
    ld->guards[2].waypoints[2]=(Vector2){6*64+32,15*64+32};
    ld->guards[2].waypoints[3]=(Vector2){4*64+32,15*64+32};
    ld->lootCount=7;
    ld->loot[0]=(LootItem){.pos={3*64+32,3*64+32},.value=60,.stealTime=2.0f,.type=0};    /* cash */
    ld->loot[1]=(LootItem){.pos={10*64+32,3*64+32},.value=50,.stealTime=1.8f,.type=6};   /* laptop */
    ld->loot[2]=(LootItem){.pos={25*64+32,3*64+32},.value=80,.stealTime=2.0f,.type=1};   /* gem */
    ld->loot[3]=(LootItem){.pos={10*64+32,14*64+32},.value=100,.stealTime=3.0f,.type=2}; /* painting */
    ld->loot[4]=(LootItem){.pos={17*64+32,14*64+32},.value=80,.stealTime=2.5f,.type=3};  /* gold */
    ld->loot[5]=(LootItem){.pos={5*64+32,14*64+32},.value=60,.stealTime=2.0f,.type=7};   /* trophy */
    ld->loot[6]=(LootItem){.pos={22*64+32,14*64+32},.value=50,.stealTime=1.5f,.type=5};  /* phone */
    ld->laserCount=2;
    ld->lasers[0]=(Laser){.start={8*64.0f,12*64+32.0f},.end={8*64.0f,16*64.0f},.isActive=true,.onTime=3.0f,.offTime=2.0f};
    ld->lasers[1]=(Laser){.start={14*64.0f,12*64+32.0f},.end={14*64.0f,16*64.0f},.isActive=true,.onTime=2.5f,.offTime=2.5f};
    ld->cameraCount=3;
    ld->cameras[0]=(SecurityCamera){.pos={15*64+32,2*64+32},.baseAngle=PI/2,.sweepRange=1.0f,.currentAngle=PI/2,.speed=0.8f,.range=200};
    ld->cameras[1]=(SecurityCamera){.pos={20*64+32,12*64+10},.baseAngle=PI/2,.sweepRange=0.8f,.currentAngle=PI/2,.speed=0.7f,.range=180};
    /* Camera 2: left wall of patrol corridor, watches east across cubicle floor */
    ld->cameras[2]=(SecurityCamera){.pos={1*64+48,9*64+32},.baseAngle=0,.sweepRange=0.9f,.currentAngle=0,.speed=0.65f,.range=220};
    /* NPC: overworked corporate lawyer in upper-left office */
    ld->npcCount=1;
    NPC *al=&ld->npcs[0]; al->active=true;
    al->pos=(Vector2){5*64+32,3*64+32}; al->facing=DIR_DOWN;
    snprintf(al->name,32,"Mr. Alderman"); al->spriteType=0; al->dialogCount=3;
    snprintf(al->dialog[0],128,"Hm? Who are you? I'm billing by the hour here.");
    snprintf(al->dialog[1],128,"Three guards, two laser tripwires, cameras everywhere.");
    snprintf(al->dialog[2],128,"The IT room's behind the locked doors. Keycards only.");
    ld->setupCount=3;
    snprintf(ld->setups[0].name,64,"Retrieve Keycard");
    snprintf(ld->setups[0].description,128,"Navigate the maze to find the access keycard.");
    ld->setups[0].reward=ITEM_KEY; ld->setups[0].minigameType=0;
    snprintf(ld->setups[1].name,64,"Hack Security System");
    snprintf(ld->setups[1].description,128,"Hack the terminal to disable cameras.");
    ld->setups[1].reward=ITEM_HACK_DEVICE; ld->setups[1].minigameType=2;
    snprintf(ld->setups[2].name,64,"Ghost Spray");
    snprintf(ld->setups[2].description,128,"Pick the janitor lock for the invisibility spray.");
    ld->setups[2].reward=ITEM_INVISIBILITY; ld->setups[2].minigameType=1;
}

/* Levels 4 and 5 defined in levels_data.c */
extern void LoadLevel4(LevelData *ld);
extern void LoadLevel5(LevelData *ld);

void LoadLevelData(int idx, LevelData *ld) {
    memset(ld, 0, sizeof(LevelData));
    switch (idx) {
        case 0: LoadLevel1(ld); break;
        case 1: LoadLevel2(ld); break;
        case 2: LoadLevel3(ld); break;
        case 3: LoadLevel4(ld); break;
        case 4: LoadLevel5(ld); break;
    }
}
