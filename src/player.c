#include "player.h"
#include "utils.h"
#include "objects.h"
#include "npc.h"
#include "guard.h"

/* ── Init ────────────────────────────────────────────────── */
void InitPlayer(void) {
    Player *p = &game.player;
    p->pos       = game.level.playerSpawn;
    p->speed     = PLAYER_SPEED;
    p->dir       = DIR_DOWN;
    p->animFrame = 0;
    p->animTimer = 0;
    p->isRunning = false;
    p->isInvisible = false;
    p->invisTimer  = 0;
    p->detectionLevel = 0;
    p->stealProgress  = 0;
    p->isStealing     = false;
    p->stealingIndex  = -1;
    p->totalLoot  = 0;
    p->alive      = true;
    p->reachedExit = false;
}

void PlayerAddItem(ItemType item) {
    Player *p = &game.player;
    if (p->inventoryCount >= 6) return;
    p->inventory[p->inventoryCount++] = item;
    if (item == ITEM_KEY)         p->hasKey = true;
    if (item == ITEM_LOCKPICK)    p->hasLockpick = true;
    if (item == ITEM_HACK_DEVICE) p->hasHackDevice = true;
    if (item == ITEM_DISTRACTION) p->distractions += 3;
    if (item == ITEM_INVISIBILITY) { /* just add, used on activate */ }
}

bool PlayerHasItem(ItemType item) {
    Player *p = &game.player;
    for (int i = 0; i < p->inventoryCount; i++)
        if (p->inventory[i] == item) return true;
    return false;
}

void PlayerUseItem(int slot) {
    Player *p = &game.player;
    if (slot < 0 || slot >= p->inventoryCount) return;
    ItemType it = p->inventory[slot];
    bool consume = true;  /* most items are consumed on use */

    if (it == ITEM_INVISIBILITY && !p->isInvisible) {
        p->isInvisible = true;
        p->invisTimer  = INVIS_DURATION;
        if (game.audio.loaded && game.audio.sfxInvis.frameCount > 0)
            PlaySound(game.audio.sfxInvis);
        snprintf(game.popupText, 64, "GHOST MODE — %.0fs", INVIS_DURATION);
        game.popupColor = (Color){150, 150, 255, 255};
        game.popupTimer = 2.5f;
    } else if (it == ITEM_KEY) {
        /* Ready the key — stays in inventory until a locked door is opened */
        p->readyTool = ITEM_KEY;
        consume = false;
        snprintf(game.popupText, 64, "KEY READY — press E at a locked door");
        game.popupColor = (Color){255, 220, 60, 255};
        game.popupTimer = 2.0f;
    } else if (it == ITEM_LOCKPICK) {
        /* Ready the lockpick — reusable, never consumed */
        p->readyTool = ITEM_LOCKPICK;
        consume = false;
        snprintf(game.popupText, 64, "LOCKPICK READY — press E at any locked door");
        game.popupColor = (Color){200, 160, 80, 255};
        game.popupTimer = 2.0f;
    } else if (it == ITEM_HACK_DEVICE) {
        snprintf(game.popupText, 64, "HACK DEVICE — disables cameras");
        game.popupColor = (Color){60, 220, 255, 255};
        game.popupTimer = 2.0f;
    } else if (it == ITEM_DISTRACTION) {
        snprintf(game.popupText, 64, "DISTRACTIONS ACTIVE — use Q to throw");
        game.popupColor = (Color){255, 140, 60, 255};
        game.popupTimer = 2.0f;
    }

    if (consume) {
        for (int i = slot; i < p->inventoryCount - 1; i++)
            p->inventory[i] = p->inventory[i+1];
        p->inventoryCount--;
    }
}

/* ── Update ──────────────────────────────────────────────── */
void UpdatePlayer(void) {
    Player *p = &game.player;
    if (!p->alive) return;

    float dt = game.deltaTime;
    float hw = PLAYER_SIZE / 2.0f;

    /* Invisibility timer */
    if (p->isInvisible) {
        p->invisTimer -= dt;
        if (p->invisTimer <= 0) { p->isInvisible = false; p->invisTimer = 0; }
    }

    /* Running */
    p->isRunning = IsKeyDown(KEY_LEFT_SHIFT);
    float spd = p->isRunning ? PLAYER_RUN_SPEED : PLAYER_SPEED;

    /* Movement input */
    Vector2 move = {0, 0};
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    move.y -= 1;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))   move.y += 1;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))   move.x -= 1;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))  move.x += 1;

    /* Mouse input */
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), game.cam);
        float mx = mouseWorld.x - p->pos.x;
        float my = mouseWorld.y - p->pos.y;
        float dist = sqrtf(mx*mx + my*my);
        if (dist > 10.0f) {
            move.x = mx;
            move.y = my;
        }
    }

    /* Normalize diagonal */
    float len = sqrtf(move.x*move.x + move.y*move.y);
    if (len > 0) {
        move.x /= len;
        move.y /= len;
    }

    /* Direction sprite */
    if (move.x != 0 || move.y != 0) {
        if (fabsf(move.x) > fabsf(move.y))
            p->dir = (move.x < 0) ? DIR_LEFT : DIR_RIGHT;
        else
            p->dir = (move.y < 0) ? DIR_UP : DIR_DOWN;
    }

    /* Try X movement */
    float newX = p->pos.x + move.x * spd * dt;
    if (CanPlayerPass(newX, p->pos.y, hw, hw))
        p->pos.x = newX;

    /* Try Y movement */
    float newY = p->pos.y + move.y * spd * dt;
    if (CanPlayerPass(p->pos.x, newY, hw, hw))
        p->pos.y = newY;

    /* Animation & Sound */
    static float sfxRunTimer = 0.0f;
    if (len > 0) {
        p->animTimer += dt;
        float animSpd = p->isRunning ? 0.12f : 0.2f;
        if (p->animTimer >= animSpd) {
            p->animTimer = 0;
            p->animFrame = (p->animFrame + 1) % 4;
        }
        
        sfxRunTimer -= dt;
        if (sfxRunTimer <= 0.0f) {
            if (game.audio.loaded) PlaySound(game.audio.sfxRun);
            sfxRunTimer = p->isRunning ? 0.3f : 0.45f;
        }

        /* Pause stealing indicator while moving, but DON'T reset progress
           so the player can reposition slightly without losing steal bar */
        if (p->isStealing) { p->isStealing = false; }
    } else {
        p->animFrame = 0;
        p->animTimer = 0;
        sfxRunTimer = 0.0f;
    }

    /* Interaction (E key) */
    if (IsKeyPressed(KEY_E)) {
        CheckPlayerDoorInteraction();
        CheckNPCInteraction();
    }

    /* Stealing (hold E near loot) */
    static float sfxStealTimer = 0.0f;
    if (IsKeyDown(KEY_E)) {
        CheckPlayerLootInteraction();
        if (p->isStealing) {
            sfxStealTimer -= dt;
            if (sfxStealTimer <= 0) {
                if (game.audio.loaded) PlaySound(game.audio.sfxSteal);
                sfxStealTimer = 0.6f;
            }
        }
    } else {
        if (p->isStealing) {
            p->isStealing = false;
            p->stealProgress = 0;
            p->stealingIndex = -1;
        }
        sfxStealTimer = 0.0f;
    }

    /* Throw distraction (Q key) */
    if (IsKeyPressed(KEY_Q) && p->distractions > 0) {
        float throwDist = 150.0f;
        float angle = 0;
        switch (p->dir) {
            case DIR_UP:    angle = -PI/2; break;
            case DIR_DOWN:  angle =  PI/2; break;
            case DIR_LEFT:  angle =  PI;   break;
            case DIR_RIGHT: angle =  0;    break;
        }
        Vector2 throwPos = {
            p->pos.x + cosf(angle) * throwDist,
            p->pos.y + sinf(angle) * throwDist
        };
        if (game.distractionCount < MAX_DISTRACTIONS) {
            game.distractions[game.distractionCount++] = (DistractionObj){
                .pos = throwPos, .active = true, .timer = 3.0f
            };
        }
        p->distractions--;
    }

    /* Use inventory items (keys 1-4) */
    if (IsKeyPressed(KEY_ONE))   PlayerUseItem(0);
    if (IsKeyPressed(KEY_TWO))   PlayerUseItem(1);
    if (IsKeyPressed(KEY_THREE)) PlayerUseItem(2);
    if (IsKeyPressed(KEY_FOUR))  PlayerUseItem(3);

    /* Check teleporters */
    CheckPlayerTeleporter();

    /* Check exit */
    int tx = (int)(p->pos.x / TILE_SIZE);
    int ty = (int)(p->pos.y / TILE_SIZE);
    if (tx >= 0 && ty >= 0 && tx < game.level.width && ty < game.level.height) {
        if (game.level.tiles[ty][tx] == TILE_EXIT && p->totalLoot >= p->targetLoot)
            p->reachedExit = true;
    }

    /* Detection decay */
    if (!IsPlayerDetected()) {
        p->detectionLevel -= 30.0f * dt;
        if (p->detectionLevel < 0) p->detectionLevel = 0;
    }
}

/* ── Draw ────────────────────────────────────────────────── */
void DrawPlayer(void) {
    Player *p = &game.player;
    if (!p->alive) return;
    float sz = PLAYER_SIZE;
    float x = p->pos.x - sz/2;
    float y = p->pos.y - sz/2;

    /* Shadow */
    DrawEllipse((int)p->pos.x, (int)(p->pos.y + sz/2 + 2), sz/2 + 4, 4, (Color){0,0,0,60});

    Color tint = p->isInvisible ? (Color){255, 255, 255, 120} : WHITE;

    if (game.tex.playerSheet.id != 0) {
        /* Sprite sheet: 4 columns (walk frames) x 4 rows (directions)
           Row 0=DOWN, 1=UP, 2=LEFT, 3=RIGHT  — each frame 48x48 */
        int frameW = game.tex.playerSheet.width / 4;
        int frameH = game.tex.playerSheet.height / 4;
        int dirRow = (int)p->dir;  /* DIR_DOWN=0, DIR_UP=1, DIR_LEFT=2, DIR_RIGHT=3 */

        float bounce = (p->animFrame % 2 == 1) ? -2.0f : 0.0f;
        Rectangle source = { p->animFrame * frameW, dirRow * frameH, frameW, frameH };
        Rectangle dest   = { p->pos.x, p->pos.y + bounce, 42.0f, 42.0f };
        Vector2   origin = { 21.0f, 21.0f };
        DrawTexturePro(game.tex.playerSheet, source, dest, origin, 0.0f, tint);
    } else {
        /* Fallback shapes */
        Color bodyColor = p->isInvisible ? (Color){100, 100, 255, 100} : (Color){50, 50, 60, 255};
        DrawRectangleRounded((Rectangle){x+2, y+2, sz-4, sz-4}, 0.3f, 4, bodyColor);
        float eyeOff = 4.0f;
        Vector2 eyeCenter = p->pos;
        switch (p->dir) {
            case DIR_UP:    eyeCenter.y -= eyeOff; break;
            case DIR_DOWN:  eyeCenter.y += eyeOff; break;
            case DIR_LEFT:  eyeCenter.x -= eyeOff; break;
            case DIR_RIGHT: eyeCenter.x += eyeOff; break;
        }
        DrawRectangle((int)(x+4), (int)(eyeCenter.y-3), (int)(sz-8), 6, (Color){30, 30, 40, 255});
        DrawCircle((int)(eyeCenter.x - 4), (int)eyeCenter.y, 2, WHITE);
        DrawCircle((int)(eyeCenter.x + 4), (int)eyeCenter.y, 2, WHITE);
    }

    /* Invisibility sparkle */
    if (p->isInvisible) {
        for (int i = 0; i < 4; i++) {
            float sparkX = p->pos.x + (float)(rand()%30 - 15);
            float sparkY = p->pos.y + (float)(rand()%30 - 15);
            DrawCircle((int)sparkX, (int)sparkY, 1.5f, (Color){150,150,255,180});
        }
    }
}
