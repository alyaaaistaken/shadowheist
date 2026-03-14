#include "game.h"
#include "player.h"
#include "guard.h"
#include "map.h"
#include "objects.h"
#include "game_camera.h"
#include "hud.h"
#include "menu.h"
#include "lore.h"
#include "setup.h"
#include "minigames.h"
#include "levels.h"
#include "npc.h"
#include "utils.h"

/* ── Global Game Instance ───────────────────────────────── */
Game game = {0};

void GameInit(void) {
    srand((unsigned)time(NULL));
    memset(&game, 0, sizeof(Game));
    game.state = STATE_MENU;
    game.levelsUnlocked[0] = true;
    game.player.alive = true;
    LoadSavedGame();
}

void ChangeState(GameState s) {
    game.prevState = game.state;
    game.state = s;
    game.stateFirstFrame = true;
}

void LoadLevel(int idx) {
    if (idx < 0 || idx >= NUM_LEVELS) return;
    game.currentLevel = idx;
    memset(&game.level, 0, sizeof(LevelData));
    LoadLevelData(idx, &game.level);
    InitPlayer();
    InitCamera();
    game.player.targetLoot = game.level.targetLoot;
    game.gameTimer = 0;
    game.distractionCount = 0;
    memset(game.distractions, 0, sizeof(game.distractions));

    if (game.audio.loaded) {
        /* Restart BGM from top for a clean heist start */
        StopMusicStream(game.audio.bgmNormal);
        StopMusicStream(game.audio.bgmChase);
        if (game.audio.bgmNormal.frameCount > 0) {
            PlayMusicStream(game.audio.bgmNormal);
            SetMusicVolume(game.audio.bgmNormal, 0.5f);
        }
        if (game.audio.bgmChase.frameCount > 0) {
            PlayMusicStream(game.audio.bgmChase);
            SetMusicVolume(game.audio.bgmChase, 0.0f);
        }
    }

    /* Place EXIT tile at the exit position so player detection works */
    {
        int ex = (int)(game.level.exitPos.x / TILE_SIZE);
        int ey = (int)(game.level.exitPos.y / TILE_SIZE);
        if (ex >= 0 && ey >= 0 && ex < game.level.width && ey < game.level.height)
            game.level.tiles[ey][ex] = TILE_EXIT;
    }

    ResetFOG(); /* clear fog — player starts blind except their spawn tile */
}

void ResetLevel(void) { LoadLevel(game.currentLevel); }

/* ── Update ─────────────────────────────────────────────── */
static void UpdateHeist(void) {
    if (IsKeyPressed(KEY_ESCAPE)) { ChangeState(STATE_PAUSED); return; }
    if (IsKeyPressed(KEY_F1)) game.debugMode = !game.debugMode;

    game.gameTimer += game.deltaTime;
    if (game.popupTimer > 0) game.popupTimer -= game.deltaTime;
    UpdateFOV();   /* recompute player sight every frame before drawing */
    UpdatePlayer();
    UpdateGuards();
    UpdateObjects();
    UpdateNPCs();
    UpdateGameCamera();
    UpdateHUD();

    /* check win */
    if (game.player.totalLoot >= game.player.targetLoot && game.player.reachedExit) {
        int nextLevel = game.currentLevel + 1 < NUM_LEVELS ? game.currentLevel + 1 : game.currentLevel;
        if (!game.levelsUnlocked[nextLevel]) {
            game.levelsUnlocked[nextLevel] = true;
            SaveGame();
        }
        if (game.audio.loaded) PlaySound(game.audio.sfxExit);
        ChangeState(STATE_WIN);
    }
    /* check caught */
    if (!game.player.alive) {
        ChangeState(STATE_GAMEOVER);
    }
}

void GameUpdate(void) {
    game.deltaTime = GetFrameTime();
    
    if (game.audio.loaded) {
        UpdateMusicStream(game.audio.bgmNormal);
        UpdateMusicStream(game.audio.bgmChase);

        bool inHeist = (game.state == STATE_HEIST || game.state == STATE_PAUSED);
        bool inEndScreen = (game.state == STATE_WIN || game.state == STATE_GAMEOVER);

        if (inHeist) {
            /* Dynamic music: sneak vs chase */
            if (IsPlayerDetected()) {
                SetMusicVolume(game.audio.bgmNormal, 0.1f);
                SetMusicVolume(game.audio.bgmChase, 0.6f);
            } else {
                SetMusicVolume(game.audio.bgmChase, 0.0f);
                SetMusicVolume(game.audio.bgmNormal, 0.5f);
            }
        } else if (!inEndScreen) {
            /* Menu / lore / level-select / setup / minigames:
               keep soft sneaky BGM playing at all times */
            if (!IsMusicStreamPlaying(game.audio.bgmNormal)) {
                PlayMusicStream(game.audio.bgmNormal);
            }
            SetMusicVolume(game.audio.bgmNormal, 0.35f);
            SetMusicVolume(game.audio.bgmChase, 0.0f);
        }
        /* WIN / GAMEOVER: music was stopped by stateFirstFrame SFX logic — leave it */
    }
    
    switch (game.state) {
        case STATE_MENU:        UpdateMenu(); break;
        case STATE_LORE:        UpdateLore(); break;
        case STATE_LEVEL_SELECT: UpdateLevelSelect(); break;
        case STATE_SETUP:       UpdateSetup(); break;
        case STATE_HEIST:       UpdateHeist(); break;
        case STATE_PAUSED:      UpdatePause(); break;
        case STATE_WIN:
            if (game.stateFirstFrame) {
                game.stateFirstFrame = false;
                if (game.audio.loaded) {
                    StopMusicStream(game.audio.bgmNormal);
                    StopMusicStream(game.audio.bgmChase);
                    PlaySound(game.audio.sfxWin);
                }
            }
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
                ChangeState(STATE_LEVEL_SELECT);
            break;
        case STATE_GAMEOVER:
            if (game.stateFirstFrame) {
                game.stateFirstFrame = false;
                if (game.audio.loaded) {
                    StopMusicStream(game.audio.bgmNormal);
                    StopMusicStream(game.audio.bgmChase);
                    PlaySound(game.audio.sfxCaught);
                }
            }
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
                ChangeState(STATE_LEVEL_SELECT);
            break;
        case STATE_MINIGAME_MAZE:    UpdateMaze(); break;
        case STATE_MINIGAME_LOCKPICK: UpdateLockpick(); break;
        case STATE_MINIGAME_HACK:     UpdateHack(); break;
        case STATE_TRANSITION:
            game.transTimer += game.deltaTime;
            if (game.transTimer < 0.5f) {
                game.transAlpha = game.transTimer / 0.5f;
            } else {
                if (game.transTimer < 0.55f) {
                    ChangeState(game.transTarget);
                }
                game.transAlpha = 1.0f - (game.transTimer - 0.5f) / 0.5f;
                if (game.transAlpha <= 0) game.transAlpha = 0;
            }
            break;
    }
}

/* ── Draw ───────────────────────────────────────────────── */
static void DrawHeistScene(void) {
    /* Draw level background first if not transitioning menu */
    ClearBackground(BLACK);
    if (game.tex.levelBgTex[game.currentLevel].id != 0) {
        Texture2D bg = game.tex.levelBgTex[game.currentLevel];
        Rectangle src = {0, 0, (float)bg.width, (float)bg.height};
        Rectangle dst = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        DrawTexturePro(bg, src, dst, (Vector2){0,0}, 0.0f, WHITE);
        /* Darken the background a bit so the level pops out more */
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){0,0,0,160});
    }

    BeginMode2D(game.cam);
        DrawMap();
        DrawObjects();
        DrawNPCs();
        DrawGuards();
        DrawPlayer();
    EndMode2D();
    DrawHUD();
    DrawNPCDialogScreen();   /* screen-space dialog overlay */
}

void GameDraw(void) {
    switch (game.state) {
        case STATE_MENU:         DrawMenu(); break;
        case STATE_LORE:         DrawLore(); break;
        case STATE_LEVEL_SELECT: DrawLevelSelect(); break;
        case STATE_SETUP:        DrawSetupScreen(); break;
        case STATE_HEIST:        DrawHeistScene(); break;
        case STATE_PAUSED:       DrawHeistScene(); DrawPauseOverlay(); break;
        case STATE_WIN: {
            static const char *winQuotes[] = {
                "Slippery as a greased cat!",
                "Nobody saw a thing. Probably.",
                "Crime pays. This time.",
                "Smooth like butter on a hot safe.",
                "Rex Shade — 1, Security — 0",
                "Ghost. Phantom. Legend.",
            };
            float t2 = GetTime();
            float pulse = sinf(t2*3)*0.5f+0.5f;
            ClearBackground((Color){5,20,8,255});
            /* Animated star burst */
            for (int i=0;i<12;i++) {
                float a=(float)i*3.14159f/6.0f+t2*0.8f;
                float r=80.0f+sinf(t2*2+i)*20.0f;
                DrawLine(SCREEN_WIDTH/2,SCREEN_HEIGHT/2-60,
                         (int)(SCREEN_WIDTH/2+cosf(a)*r),(int)(SCREEN_HEIGHT/2-60+sinf(a)*r),
                         (Color){80,220,100,(unsigned char)(60+40*pulse)});
            }
            DrawRectangle(0,SCREEN_HEIGHT/2-130,SCREEN_WIDTH,90,(Color){0,0,0,120});
            DrawTextCentered("CLEAN ESCAPE!", SCREEN_HEIGHT/2 - 118, 64,
                             (Color){60,255,90,(unsigned char)(200+55*pulse)});
            DrawRectangle(SCREEN_WIDTH/2-220,SCREEN_HEIGHT/2-28,440,36,(Color){0,0,0,100});
            DrawTextCentered(winQuotes[game.currentLevel % 6], SCREEN_HEIGHT/2 - 20, 22,
                             (Color){200,240,200,255});
            DrawTextCentered(TextFormat("Haul: $%d  |  Target: $%d  OK",
                                        game.player.totalLoot, game.player.targetLoot),
                             SCREEN_HEIGHT/2 + 26, 20, (Color){130,220,130,220});
            DrawTextCentered(TextFormat("Time: %02d:%02d", (int)game.gameTimer/60, (int)game.gameTimer%60),
                             SCREEN_HEIGHT/2 + 52, 18, (Color){100,180,100,200});
            DrawTextCentered("ENTER to continue", SCREEN_HEIGHT/2 + 90, 18, (Color){100,140,100,180});
            break;
        }
        case STATE_GAMEOVER: {
            static const char *bustQuotes[] = {
                "Subtlety is not your strong suit.",
                "The guard has a blog post about this now.",
                "Rex tripped on absolutely nothing.",
                "Plot twist: YOU were the distraction.",
                "Wrong neighbourhood, pal.",
                "The guard is legally required to say GOTCHA.",
            };
            float t2 = GetTime();
            float pulse = sinf(t2*6)*0.5f+0.5f;
            ClearBackground((Color){20,3,3,255});
            /* Flashing red vignette */
            DrawRectangle(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,(Color){150,10,10,(unsigned char)(30*pulse)});
            /* Stars shaking - using timer */
            for (int i=0;i<8;i++) {
                float ox = sinf(t2*12+i*1.3f)*4;
                float oy = cosf(t2*10+i*2.1f)*4;
                DrawCircle((int)(SCREEN_WIDTH/2+cosf((float)i)*200+ox),
                           (int)(SCREEN_HEIGHT/2-80+sinf((float)i)*80+oy), 3,
                           (Color){255,80,80,(unsigned char)(120+100*pulse)});
            }
            DrawRectangle(0,SCREEN_HEIGHT/2-100,SCREEN_WIDTH,80,(Color){0,0,0,130});
            DrawTextCentered("BUSTED!", SCREEN_HEIGHT/2 - 88, 72,
                             (Color){255,60,60,(unsigned char)(200+55*pulse)});
            DrawRectangle(SCREEN_WIDTH/2-260,SCREEN_HEIGHT/2-4,520,36,(Color){0,0,0,100});
            DrawTextCentered(bustQuotes[game.currentLevel % 6], SCREEN_HEIGHT/2 + 4, 20,
                             (Color){255,180,180,255});
            DrawTextCentered("ENTER to try again", SCREEN_HEIGHT/2 + 60, 18, (Color){180,80,80,200});
            break;
        }
        case STATE_MINIGAME_MAZE:     DrawMaze(); break;
        case STATE_MINIGAME_LOCKPICK: DrawLockpick(); break;
        case STATE_MINIGAME_HACK:     DrawHack(); break;
        case STATE_TRANSITION:
            /* draw underlying state, then fade overlay */
            if (game.prevState == STATE_HEIST || game.prevState == STATE_PAUSED)
                DrawHeistScene();
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
                          (Color){0, 0, 0, (unsigned char)(game.transAlpha * 255)});
            break;
    }
}

void GameUnload(void) {
    UnloadGameTextures();
}

/* ── Safe texture loader ────────────────────────────────── */
static Texture2D SafeLoad(const char *path) {
    if (FileExists(path)) return LoadTexture(path);
    return (Texture2D){0};
}

static void ImageColorReplaceTolerance(Image *image, Color target, int tolerance, Color replace) {
    Color *pixels = LoadImageColors(*image);
    int numPixels = image->width * image->height;
    for (int i = 0; i < numPixels; i++) {
        int rDiff = abs(pixels[i].r - target.r);
        int gDiff = abs(pixels[i].g - target.g);
        int bDiff = abs(pixels[i].b - target.b);
        if (rDiff <= tolerance && gDiff <= tolerance && bDiff <= tolerance) {
            pixels[i] = replace;
        }
    }
    // Update image with modified pixels
    for (int y = 0; y < image->height; y++) {
        for (int x = 0; x < image->width; x++) {
            ImageDrawPixel(image, x, y, pixels[y*image->width + x]);
        }
    }
    UnloadImageColors(pixels);
}

static Texture2D SafeLoadTransparent(const char *path) {
    if (FileExists(path)) {
        Image img = LoadImage(path);
        ImageColorReplaceTolerance(&img, WHITE, 20, BLANK);
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        return tex;
    }
    return (Texture2D){0};
}

void LoadGameTextures(void) {
    GameTextures *t = &game.tex;
    t->wallTex[0]   = SafeLoad("assets/tiles/wall_brick.png");
    t->wallTex[1]   = SafeLoad("assets/tiles/wall_concrete.png");
    t->wallTex[2]   = SafeLoad("assets/tiles/wall_lab.png");
    t->wallTex[3]   = SafeLoad("assets/tiles/wall_mansion.png");
    t->floorTex[0]  = SafeLoad("assets/tiles/floor_wood.png");
    t->floorTex[1]  = SafeLoad("assets/tiles/floor_tile.png");
    t->floorTex[2]  = SafeLoad("assets/tiles/floor_carpet.png");
    t->floorTex[3]  = SafeLoad("assets/tiles/floor_lab.png");    /* lab dark slate */
    t->floorTex[4]  = SafeLoad("assets/tiles/floor_marble.png");
    t->doorClosedTex = SafeLoad("assets/tiles/door_closed.png");
    t->playerSheet   = SafeLoad("assets/sprites/player_sheet.png");
    t->guardTex      = SafeLoad("assets/sprites/guard.png");
    t->guardPoliceTex = SafeLoad("assets/sprites/guard_police.png");
    t->npcTex[0]     = SafeLoad("assets/sprites/npc_grandma.png");
    t->npcTex[1]     = SafeLoad("assets/sprites/npc_scientist.png");
    t->npcTex[2]     = SafeLoad("assets/sprites/npc_fence.png");
    t->lootTex[0]    = SafeLoad("assets/objects/loot_cash.png");
    t->lootTex[1]    = SafeLoad("assets/objects/loot_jewel.png");
    t->lootTex[2]    = SafeLoad("assets/objects/loot_painting.png");
    t->lootTex[3]    = SafeLoad("assets/objects/loot_gold.png");
    t->lootTex[4]    = SafeLoad("assets/objects/loot_machine.png");
    t->lootTex[5]    = SafeLoad("assets/objects/loot_phone.png");
    t->lootTex[6]    = SafeLoad("assets/objects/loot_laptop.png");
    t->lootTex[7]    = SafeLoad("assets/objects/loot_trophy.png");
    t->lootTex[8]    = SafeLoad("assets/objects/loot_vase.png");
    t->lootTex[9]    = SafeLoad("assets/objects/loot_docs.png");
    t->teleporterTex = SafeLoad("assets/objects/teleporter.png");
    t->laserTex      = SafeLoad("assets/objects/laser.png");
    t->menuBgTex     = SafeLoad("assets/ui/menu_bg.png");
    t->levelSelectBgTex  = SafeLoad("assets/ui/level_select_bg.png");
    for (int i=0; i<5; i++) {
        char buf[64];
        snprintf(buf, sizeof(buf), "assets/ui/level_%d_bg.png", i+1);
        t->levelBgTex[i] = SafeLoad(buf);
    }
    t->banditPortraitTex = SafeLoad("assets/ui/bandit_portrait.png");
    t->loreBgTex         = SafeLoad("assets/ui/lore_bg.png");
    for (int i = 0; i < 5; i++) {
        char buf[64];
        snprintf(buf, sizeof(buf), "assets/ui/lore_slide_%d.png", i + 1);
        t->loreSlideTex[i] = SafeLoad(buf);
    }
    t->loaded = true;
}

void UnloadGameTextures(void) {
    GameTextures *t = &game.tex;
    if (!t->loaded) return;
    for (int i = 0; i < 4; i++) if (t->wallTex[i].id) UnloadTexture(t->wallTex[i]);
    for (int i = 0; i < 5; i++) if (t->floorTex[i].id) UnloadTexture(t->floorTex[i]);
    if (t->doorClosedTex.id) UnloadTexture(t->doorClosedTex);
    if (t->playerSheet.id)   UnloadTexture(t->playerSheet);
    if (t->guardTex.id)      UnloadTexture(t->guardTex);
    if (t->guardPoliceTex.id) UnloadTexture(t->guardPoliceTex);
    for (int i = 0; i < 3; i++)  if (t->npcTex[i].id)  UnloadTexture(t->npcTex[i]);
    for (int i = 0; i < 10; i++) if (t->lootTex[i].id) UnloadTexture(t->lootTex[i]);
    if (t->teleporterTex.id) UnloadTexture(t->teleporterTex);
    if (t->laserTex.id)      UnloadTexture(t->laserTex);
    if (t->menuBgTex.id)     UnloadTexture(t->menuBgTex);
    if (t->levelSelectBgTex.id) UnloadTexture(t->levelSelectBgTex);
    for (int i=0; i<5; i++) if (t->levelBgTex[i].id) UnloadTexture(t->levelBgTex[i]);
    if (t->banditPortraitTex.id) UnloadTexture(t->banditPortraitTex);
    if (t->loreBgTex.id)         UnloadTexture(t->loreBgTex);
    for (int i = 0; i < 5; i++) if (t->loreSlideTex[i].id) UnloadTexture(t->loreSlideTex[i]);
    t->loaded = false;
}

/* helper: load sound only if file exists */
static Sound SafeLoadSound(const char *path) {
    if (FileExists(path)) return LoadSound(path);
    return (Sound){0};
}
static Music SafeLoadMusic(const char *path) {
    if (FileExists(path)) return LoadMusicStream(path);
    return (Music){0};
}

void LoadGameAudio(void) {
    GameAudio *a = &game.audio;
    a->bgmNormal  = SafeLoadMusic("assets/audio/bgm_normal.wav");
    a->bgmChase   = SafeLoadMusic("assets/audio/bgm_chase.wav");
    a->sfxRun     = SafeLoadSound("assets/audio/sfx_footstep.wav");
    if (a->sfxRun.frameCount == 0)
        a->sfxRun = SafeLoadSound("assets/audio/sfx_run.wav"); /* old fallback */
    a->sfxSteal   = SafeLoadSound("assets/audio/sfx_steal.wav");
    a->sfxAlert   = SafeLoadSound("assets/audio/sfx_alert.wav");
    a->sfxExit    = SafeLoadSound("assets/audio/sfx_exit.wav");
    a->sfxDoor    = SafeLoadSound("assets/audio/sfx_door.wav");
    a->sfxCaught  = SafeLoadSound("assets/audio/sfx_caught.wav");
    a->sfxWin     = SafeLoadSound("assets/audio/sfx_win.wav");
    a->sfxInvis   = SafeLoadSound("assets/audio/sfx_invis.wav");
    /* loaded as long as at least bgm_normal exists */
    a->loaded = (a->bgmNormal.frameCount > 0) ||
                (a->sfxRun.frameCount > 0) ||
                (a->sfxAlert.frameCount > 0);

    /* Start menu BGM immediately so there is sound from frame 1 */
    if (a->loaded) {
        if (a->bgmNormal.frameCount > 0) {
            PlayMusicStream(a->bgmNormal);
            SetMusicVolume(a->bgmNormal, 0.35f);
        }
        if (a->bgmChase.frameCount > 0) {
            PlayMusicStream(a->bgmChase);
            SetMusicVolume(a->bgmChase, 0.0f);  /* muted until chase */
        }
    }
}

void UnloadGameAudio(void) {
    GameAudio *a = &game.audio;
    if (!a->loaded) return;
    if (a->bgmNormal.frameCount > 0) UnloadMusicStream(a->bgmNormal);
    if (a->bgmChase.frameCount  > 0) UnloadMusicStream(a->bgmChase);
    if (a->sfxRun.frameCount    > 0) UnloadSound(a->sfxRun);
    if (a->sfxSteal.frameCount  > 0) UnloadSound(a->sfxSteal);
    if (a->sfxAlert.frameCount  > 0) UnloadSound(a->sfxAlert);
    if (a->sfxExit.frameCount   > 0) UnloadSound(a->sfxExit);
    if (a->sfxDoor.frameCount   > 0) UnloadSound(a->sfxDoor);
    if (a->sfxCaught.frameCount > 0) UnloadSound(a->sfxCaught);
    if (a->sfxWin.frameCount    > 0) UnloadSound(a->sfxWin);
    if (a->sfxInvis.frameCount  > 0) UnloadSound(a->sfxInvis);
    a->loaded = false;
}

void SaveGame(void) {
    FILE *f = fopen("savegame.txt", "w");
    if (f) {
        fprintf(f, "%d\n", game.showedLore ? 1 : 0);
        for (int i = 0; i < NUM_LEVELS; i++) {
            fprintf(f, "%d\n", game.levelsUnlocked[i] ? 1 : 0);
        }
        fclose(f);
    }
}

void LoadSavedGame(void) {
    FILE *f = fopen("savegame.txt", "r");
    if (f) {
        int lore = 0;
        if (fscanf(f, "%d", &lore) == 1) game.showedLore = (lore != 0);
        for (int i = 0; i < NUM_LEVELS; i++) {
            int unlocked = 0;
            if (fscanf(f, "%d", &unlocked) == 1) game.levelsUnlocked[i] = (unlocked != 0);
        }
        fclose(f);
    }
}
