#include "objects.h"
#include "utils.h"
#include "guard.h"
#include "map.h"
#include "player.h"

/* ── Loot interaction ────────────────────────────────────── */
void CheckPlayerLootInteraction(void) {
    Player *p = &game.player;
    for (int i = 0; i < game.level.lootCount; i++) {
        LootItem *lt = &game.level.loot[i];
        if (lt->stolen) continue;
        float d = DistanceBetween(p->pos, lt->pos);
        if (d < TILE_SIZE * 1.1f) {
            if (p->stealingIndex != i) {
                /* switched to a different item — reset from scratch */
                p->stealProgress = 0;
            }
            p->isStealing = true;
            p->stealingIndex = i;
            p->stealProgress += (100.0f / lt->stealTime) * game.deltaTime;
            if (p->stealProgress >= 100.0f) {
                lt->stolen = true;
                p->totalLoot += lt->value;
                p->isStealing = false;
                p->stealProgress = 0;
                p->stealingIndex = -1;
            }
            return;
        }
    }
}

/* ── Door interaction ────────────────────────────────────── */
void CheckPlayerDoorInteraction(void) {
    Player *p = &game.player;
    /* check tiles in 4 cardinal directions */
    int dirs[4][2] = {{0,-1},{0,1},{-1,0},{1,0}};
    int ptx = (int)(p->pos.x / TILE_SIZE);
    int pty = (int)(p->pos.y / TILE_SIZE);
    for (int i = 0; i < 4; i++) {
        int tx = ptx + dirs[i][0];
        int ty = pty + dirs[i][1];
        int tile = GetTileAt(tx, ty);

        if (tile == TILE_DOOR_CLOSED) {
            /* Open unlocked door */
            OpenDoorAt(tx, ty);
            if (game.audio.loaded) PlaySound(game.audio.sfxDoor);
            return;
        }

        if (tile == TILE_DOOR_OPEN) {
            /* Close the door (push it shut again) */
            SetTileAt(tx, ty, TILE_DOOR_CLOSED);
            if (game.audio.loaded) PlaySound(game.audio.sfxDoor);
            return;
        }

        if (tile == TILE_DOOR_LOCKED) {
            if (p->readyTool == ITEM_KEY) {
                /* Use the readied key — consumes it (one key per door) */
                OpenDoorAt(tx, ty);
                if (game.audio.loaded) PlaySound(game.audio.sfxDoor);
                /* Remove the key from inventory */
                for (int k = 0; k < p->inventoryCount; k++) {
                    if (p->inventory[k] == ITEM_KEY) {
                        for (int j = k; j < p->inventoryCount - 1; j++)
                            p->inventory[j] = p->inventory[j+1];
                        p->inventoryCount--;
                        break;
                    }
                }
                p->hasKey = PlayerHasItem(ITEM_KEY);
                p->readyTool = ITEM_NONE;
                return;
            } else if (p->readyTool == ITEM_LOCKPICK) {
                /* Lockpick is reusable — stays in inventory */
                OpenDoorAt(tx, ty);
                if (game.audio.loaded) PlaySound(game.audio.sfxDoor);
                p->readyTool = ITEM_NONE;  /* must re-ready for the next lock */
                return;
            } else {
                /* No tool readied — tell the player what to do */
                snprintf(game.popupText, 64, "LOCKED! Press 1/2/3 to ready KEY or LOCKPICK");
                game.popupColor = (Color){255, 100, 50, 255};
                game.popupTimer = 2.0f;
                return;
            }
        }
    }
}

/* ── Teleporter ──────────────────────────────────────────── */
void CheckPlayerTeleporter(void) {
    Player *p = &game.player;
    for (int i = 0; i < game.level.teleporterCount; i++) {
        Teleporter *tp = &game.level.teleporters[i];
        if (!tp->active) continue;
        tp->cooldown -= game.deltaTime;
        if (tp->cooldown > 0) continue;
        float dA = DistanceBetween(p->pos, tp->posA);
        float dB = DistanceBetween(p->pos, tp->posB);
        if (dA < TILE_SIZE * 0.5f) {
            p->pos = tp->posB;
            tp->cooldown = 1.0f;
        } else if (dB < TILE_SIZE * 0.5f) {
            p->pos = tp->posA;
            tp->cooldown = 1.0f;
        }
    }
}

/* ── Laser collision ─────────────────────────────────────── */
void CheckLaserCollision(void) {
    Player *p = &game.player;
    for (int i = 0; i < game.level.laserCount; i++) {
        Laser *la = &game.level.lasers[i];
        if (!la->isActive) continue;
        /* simple AABB check against laser line */
        float lx1 = fminf(la->start.x, la->end.x) - 4;
        float ly1 = fminf(la->start.y, la->end.y) - 4;
        float lx2 = fmaxf(la->start.x, la->end.x) + 4;
        float ly2 = fmaxf(la->start.y, la->end.y) + 4;
        float hw = PLAYER_SIZE/2.0f;
        if (p->pos.x + hw > lx1 && p->pos.x - hw < lx2 &&
            p->pos.y + hw > ly1 && p->pos.y - hw < ly2) {
            /* trigger alert! */
            AlertNearbyGuards(p->pos, 500.0f);
            p->detectionLevel = 100.0f;
        }
    }
}

/* ── Update all objects ──────────────────────────────────── */
void UpdateObjects(void) {
    /* toggle lasers */
    for (int i = 0; i < game.level.laserCount; i++) {
        Laser *la = &game.level.lasers[i];
        la->timer += game.deltaTime;
        if (la->isActive && la->timer >= la->onTime) {
            la->isActive = false;
            la->timer = 0;
        } else if (!la->isActive && la->timer >= la->offTime) {
            la->isActive = true;
            la->timer = 0;
        }
    }
    /* security cameras sweep */
    for (int i = 0; i < game.level.cameraCount; i++) {
        SecurityCamera *sc = &game.level.cameras[i];
        if (sc->sweepRight) sc->currentAngle += sc->speed * game.deltaTime;
        else                sc->currentAngle -= sc->speed * game.deltaTime;
        if (sc->currentAngle > sc->baseAngle + sc->sweepRange) sc->sweepRight = false;
        if (sc->currentAngle < sc->baseAngle - sc->sweepRange) sc->sweepRight = true;

        /* check if player in camera view */
        float dist = DistanceBetween(sc->pos, game.player.pos);
        if (dist < sc->range && !game.player.isInvisible) {
            float ang = AngleBetween(sc->pos, game.player.pos);
            float diff = fabsf(ang - sc->currentAngle);
            while (diff > PI) diff -= 2*PI;
            if (fabsf(diff) < 0.5f && LineOfSight(sc->pos, game.player.pos)) {
                AlertNearbyGuards(sc->pos, 400.0f);
                game.player.detectionLevel += 40.0f * game.deltaTime;
            }
        }
    }
    CheckLaserCollision();
}

/* ── Draw all objects ────────────────────────────────────── */
void DrawObjects(void) {
    /* Loot items */
    for (int i = 0; i < game.level.lootCount; i++) {
        LootItem *lt = &game.level.loot[i];
        if (lt->stolen) continue;
        
        float bob = sinf(GetTime()*2 + i) * 3;
        int typeIdx = (lt->type >= 0 && lt->type < 10) ? lt->type : 0;
        Texture2D lTex = game.tex.lootTex[typeIdx];

        /* Loot type name labels */
        static const char *lootNames[] = {
            "CASH","GEM","PAINTING","GOLD BAR","MACHINE",
            "PHONE","LAPTOP","TROPHY","VASE","DOCUMENTS"
        };
        static const Color lootColors[] = {
            {60,200,80,255}, {80,210,255,255}, {240,180,60,255}, {255,215,40,255}, {220,80,255,255},
            {180,180,255,255},{140,200,220,255},{240,200,50,255},{180,120,220,255},{200,200,160,255}
        };
        const char *lName = lootNames[typeIdx];
        Color lColor = lootColors[typeIdx];

        if (lTex.id != 0) {
            float destW = 28.0f, destH = 28.0f;
            if (lt->type == 4) { destW = 34.0f; destH = 34.0f; }
            Rectangle source = { 0, 0, (float)lTex.width, (float)lTex.height };
            Rectangle dest   = { lt->pos.x, lt->pos.y + bob, destW, destH };
            Vector2 origin   = { destW/2, destH/2 };
            DrawTexturePro(lTex, source, dest, origin, 0, WHITE);
        } else {
            Color c = lColor;
            float sz = 14;
            /* floating shape fallback */
            DrawCircle((int)lt->pos.x, (int)(lt->pos.y + bob), sz/2, c);
            float sp = sinf(GetTime()*4 + i*1.5f) * 0.5f + 0.5f;
            DrawCircle((int)(lt->pos.x + 5), (int)(lt->pos.y + bob - 5), 2*sp, WHITE);
        }
        /* item name label */
        int lw = MeasureText(lName, 9);
        DrawText(lName, (int)(lt->pos.x - lw/2), (int)(lt->pos.y - 22 + bob), 9, lColor);
    }

    /* Lasers */
    for (int i = 0; i < game.level.laserCount; i++) {
        Laser *la = &game.level.lasers[i];
        if (la->isActive) {
            if (game.tex.laserTex.id != 0) {
                float dist = DistanceBetween(la->start, la->end);
                float angle = atan2f(la->end.y - la->start.y, la->end.x - la->start.x) * RAD2DEG;
                
                Rectangle source = { 0, 0, (float)game.tex.laserTex.width, (float)game.tex.laserTex.height };
                Rectangle dest = { la->start.x, la->start.y, dist, 16.0f };
                Vector2 origin = { 0, 8.0f };
                
                DrawTexturePro(game.tex.laserTex, source, dest, origin, angle, WHITE);
            } else {
                DrawLineEx(la->start, la->end, 3, RED);
                DrawLineEx(la->start, la->end, 6, (Color){255,0,0,80});
            }
            /* emitter dots */
            DrawCircle((int)la->start.x, (int)la->start.y, 4, (Color){200,0,0,255});
            DrawCircle((int)la->end.x, (int)la->end.y, 4, (Color){200,0,0,255});
        } else {
            DrawCircle((int)la->start.x, (int)la->start.y, 3, (Color){100,0,0,150});
            DrawCircle((int)la->end.x, (int)la->end.y, 3, (Color){100,0,0,150});
        }
    }

    /* Teleporters */
    for (int i = 0; i < game.level.teleporterCount; i++) {
        Teleporter *tp = &game.level.teleporters[i];
        if (!tp->active) continue;
        
        float pulse = sinf(GetTime()*3) * 0.3f + 0.7f;
        if (game.tex.teleporterTex.id != 0) {
            Rectangle source = { 0, 0, (float)game.tex.teleporterTex.width, (float)game.tex.teleporterTex.height };
            
            float destSize = TILE_SIZE; /* scale down to tile size */
            float scale = 0.8f + pulse * 0.2f; /* gentle pulsing scale */
            float scaledSize = destSize * scale;
            
            Rectangle destA = { tp->posA.x, tp->posA.y, scaledSize, scaledSize };
            Rectangle destB = { tp->posB.x, tp->posB.y, scaledSize, scaledSize };
            Vector2 origin = { scaledSize/2, scaledSize/2 };
            
            float rot = GetTime() * 100.0f;
            DrawTexturePro(game.tex.teleporterTex, source, destA, origin, rot, WHITE);
            DrawTexturePro(game.tex.teleporterTex, source, destB, origin, rot, WHITE);
        } else {
            Color tc = (Color){140, 60, 220, (unsigned char)(180 * pulse)};
            DrawCircle((int)tp->posA.x, (int)tp->posA.y, 16*pulse, tc);
            DrawCircle((int)tp->posB.x, (int)tp->posB.y, 16*pulse, tc);
            DrawCircleLines((int)tp->posA.x, (int)tp->posA.y, 20, (Color){180,100,255,100});
            DrawCircleLines((int)tp->posB.x, (int)tp->posB.y, 20, (Color){180,100,255,100});
        }
    }

    /* Security cameras */
    for (int i = 0; i < game.level.cameraCount; i++) {
        SecurityCamera *sc = &game.level.cameras[i];
        /* camera body */
        DrawCircle((int)sc->pos.x, (int)sc->pos.y, 6, DARKGRAY);
        /* sweep cone */
        int segs = 12;
        float halfA = 0.5f;
        for (int s = 0; s < segs; s++) {
            float a1 = sc->currentAngle - halfA + (2*halfA*s/segs);
            float a2 = sc->currentAngle - halfA + (2*halfA*(s+1)/segs);
            Vector2 p1 = { sc->pos.x + cosf(a1)*sc->range, sc->pos.y + sinf(a1)*sc->range };
            Vector2 p2 = { sc->pos.x + cosf(a2)*sc->range, sc->pos.y + sinf(a2)*sc->range };
            DrawTriangle(sc->pos, p2, p1, (Color){255,50,50,20});
        }
    }
}
