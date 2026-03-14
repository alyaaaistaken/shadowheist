#include "guard.h"
#include "utils.h"
#include <math.h>

/* Guards are slightly narrower than a full tile so they clear doorways */
#define GUARD_HW 11.0f

/* Wall-slide movement — splits X and Y so the guard slides along walls
   instead of teleporting through them. Mirrors the player's collision. */
static void MoveGuard(Guard *g, float dx, float dy) {
    float nx = g->pos.x + dx;
    float ny = g->pos.y + dy;
    if (CanPlayerPass(nx, g->pos.y, GUARD_HW, GUARD_HW)) g->pos.x = nx;
    if (CanPlayerPass(g->pos.x, ny, GUARD_HW, GUARD_HW)) g->pos.y = ny;
}

/* helper: wrap angle to [-PI, PI] */
static float WrapAngle(float a) {
    while (a >  PI) a -= 2*PI;
    while (a < -PI) a += 2*PI;
    return a;
}

/* convert facingAngle to Direction enum */
static void UpdateGuardFacing(Guard *g) {
    float fa = g->facingAngle;
    if      (fa > -PI/4  && fa <= PI/4)   g->facing = DIR_RIGHT;
    else if (fa > PI/4   && fa <= 3*PI/4) g->facing = DIR_DOWN;
    else if (fa > -3*PI/4 && fa <= -PI/4) g->facing = DIR_UP;
    else                                   g->facing = DIR_LEFT;
}

/* update a single guard */
static void UpdateGuard(Guard *g) {
    float dt = game.deltaTime;
    Player *p = &game.player;
    if (!g->active) return;

    /* animation */
    g->animTimer += dt;
    if (g->animTimer > 0.25f) { g->animTimer = 0; g->animFrame = (g->animFrame + 1) % 4; }

    Vector2 toPlayer = { p->pos.x - g->pos.x, p->pos.y - g->pos.y };
    float distToPlayer = sqrtf(toPlayer.x*toPlayer.x + toPlayer.y*toPlayer.y);
    float angleToPlayer = atan2f(toPlayer.y, toPlayer.x);
    float angleDiff = fabsf(WrapAngle(angleToPlayer - g->facingAngle));
    bool canSee = (distToPlayer < g->visionRange && angleDiff < g->visionHalfAngle &&
                   !p->isInvisible && LineOfSight(g->pos, p->pos));

    /* check if player is in dark zone (harder to detect) */
    int ptx = (int)(p->pos.x/TILE_SIZE), pty = (int)(p->pos.y/TILE_SIZE);
    bool playerInDark = false;
    if (ptx >= 0 && pty >= 0 && ptx < game.level.width && pty < game.level.height)
        playerInDark = (game.level.tiles[pty][ptx] == TILE_DARK_ZONE);
    if (playerInDark) canSee = canSee && (distToPlayer < g->visionRange * 0.4f);

    /* check distractions */
    Vector2 distractTarget = {0,0};
    bool heardDistraction = false;
    for (int i = 0; i < game.distractionCount; i++) {
        if (game.distractions[i].active) {
            float dd = DistanceBetween(g->pos, game.distractions[i].pos);
            if (dd < 250.0f) {
                distractTarget = game.distractions[i].pos;
                heardDistraction = true;
                break;
            }
        }
    }

    /* state machine */
    switch (g->state) {
    case GUARD_PATROL: {
        if (canSee) {
            if (game.audio.loaded) PlaySound(game.audio.sfxAlert);
            g->state = GUARD_ALERT;
            g->stateTimer = 0;
            g->investigatePos = p->pos;
            break;
        }
        if (heardDistraction) {
            g->state = GUARD_SUSPICIOUS;
            g->stateTimer = 0;
            g->investigatePos = distractTarget;
            break;
        }
        /* noise from running player */
        if (p->isRunning && distToPlayer < 180.0f && !p->isInvisible) {
            g->state = GUARD_SUSPICIOUS;
            g->stateTimer = 0;
            g->investigatePos = p->pos;
            break;
        }
        /* move to waypoint — wall-collision checked */
        if (g->waypointCount > 0) {
            Vector2 wp = g->waypoints[g->currentWaypoint];
            Vector2 dir = { wp.x - g->pos.x, wp.y - g->pos.y };
            float d = sqrtf(dir.x*dir.x + dir.y*dir.y);
            bool advanceWp = false;
            if (d > 4.0f) {
                dir.x /= d; dir.y /= d;
                MoveGuard(g, dir.x * g->speed * dt, dir.y * g->speed * dt);
                g->facingAngle = atan2f(dir.y, dir.x);
                /* stuck detection: if blocked by furniture/wall for 2.5s, skip waypoint */
                g->stateTimer += dt;
                if (g->stateTimer > 2.5f) { g->stateTimer = 0; advanceWp = true; }
            } else {
                g->stateTimer = 0; /* reset stuck timer when waypoint reached normally */
                advanceWp = true;
            }
            if (advanceWp) {
                if (g->waypointForward) {
                    g->currentWaypoint++;
                    if (g->currentWaypoint >= g->waypointCount) {
                        g->currentWaypoint = g->waypointCount - 2;
                        g->waypointForward = false;
                        if (g->currentWaypoint < 0) g->currentWaypoint = 0;
                    }
                } else {
                    g->currentWaypoint--;
                    if (g->currentWaypoint < 0) {
                        g->currentWaypoint = 1;
                        g->waypointForward = true;
                        if (g->currentWaypoint >= g->waypointCount)
                            g->currentWaypoint = 0;
                    }
                }
            }
        }
        break;
    }
    case GUARD_SUSPICIOUS: {
        g->stateTimer += dt;
        if (canSee) {
            if (game.audio.loaded) PlaySound(game.audio.sfxAlert);
            g->state = GUARD_ALERT;
            g->stateTimer = 0;
            break;
        }
        /* move toward investigate pos — wall-collision checked */
        Vector2 dir = { g->investigatePos.x - g->pos.x, g->investigatePos.y - g->pos.y };
        float d = sqrtf(dir.x*dir.x + dir.y*dir.y);
        if (d > 8.0f) {
            dir.x /= d; dir.y /= d;
            MoveGuard(g, dir.x * g->speed * 0.7f * dt, dir.y * g->speed * 0.7f * dt);
            g->facingAngle = atan2f(dir.y, dir.x);
        }
        if (g->stateTimer > 4.0f || d <= 8.0f) {
            g->state = GUARD_RETURN;
            g->stateTimer = 0;
        }
        break;
    }
    case GUARD_ALERT: {
        g->stateTimer += dt;
        /* detection buildup - increased for faster detection */
        p->detectionLevel += 100.0f * dt;
        if (p->detectionLevel >= 100.0f) {
            if (game.audio.loaded) PlaySound(game.audio.sfxAlert);
            g->state = GUARD_CHASE;
            g->stateTimer = 0;
            AlertNearbyGuards(g->pos, 400.0f);
        }
        g->investigatePos = p->pos;
        g->facingAngle = angleToPlayer;
        if (!canSee && g->stateTimer > 2.0f) {
            g->state = GUARD_SUSPICIOUS;
            g->stateTimer = 0;
        }
        break;
    }
    case GUARD_CHASE: {
        /* Update last-known pos ONLY when guard has line of sight */
        if (canSee) {
            g->investigatePos = p->pos;
            g->stateTimer = 0; /* reset time since last seen */
        } else {
            g->stateTimer += dt; /* only increment when NOT seen */
        }
        /* Chase last-known position — wall-collision checked */
        Vector2 dir = { g->investigatePos.x - g->pos.x, g->investigatePos.y - g->pos.y };
        float d = sqrtf(dir.x*dir.x + dir.y*dir.y);
        if (d > 4.0f) {
            dir.x /= d; dir.y /= d;
            MoveGuard(g, dir.x * g->speed * 1.3f * dt, dir.y * g->speed * 1.3f * dt);
            g->facingAngle = atan2f(dir.y, dir.x);
        }
        /* Catch player on physical contact */
        if (distToPlayer < PLAYER_SIZE + 6) {
            p->alive = false;
        }
        /* Give up after 2.5s of not seeing player — drop detection partially */
        if (!canSee && g->stateTimer > 2.5f) {
            g->state = GUARD_RETURN;
            g->stateTimer = 0;
            if (p->detectionLevel > 55.0f) p->detectionLevel = 55.0f;
        }
        break;
    }
    case GUARD_RETURN: {
        g->stateTimer += dt;
        if (canSee) { 
            if (game.audio.loaded) PlaySound(game.audio.sfxAlert);
            g->state = GUARD_ALERT; 
            g->stateTimer = 0; 
            break; 
        }
        if (g->waypointCount > 0) {
            Vector2 wp = g->waypoints[g->currentWaypoint];
            Vector2 dir = { wp.x - g->pos.x, wp.y - g->pos.y };
            float d = sqrtf(dir.x*dir.x + dir.y*dir.y);
            if (d > 8.0f) {
                dir.x /= d; dir.y /= d;
                MoveGuard(g, dir.x * g->speed * dt, dir.y * g->speed * dt);
                g->facingAngle = atan2f(dir.y, dir.x);
            } else {
                g->state = GUARD_PATROL;
                g->stateTimer = 0;
            }
        } else {
            g->state = GUARD_PATROL;
        }
        break;
    }
    }
    /* Always sync Direction enum from angle - needed for sprite direction selection */
    UpdateGuardFacing(g);
}

void UpdateGuards(void) {
    for (int i = 0; i < game.level.guardCount; i++)
        UpdateGuard(&game.level.guards[i]);

    /* update distractions */
    for (int i = 0; i < game.distractionCount; i++) {
        if (game.distractions[i].active) {
            game.distractions[i].timer -= game.deltaTime;
            if (game.distractions[i].timer <= 0) game.distractions[i].active = false;
        }
    }
}

void DrawGuards(void) {
    for (int i = 0; i < game.level.guardCount; i++) {
        Guard *g = &game.level.guards[i];
        if (!g->active) continue;
        float sz = 28;

        /* Vision cone */
        int segments = 20;
        float halfAngle = g->visionHalfAngle;
        float range = g->visionRange;
        Color coneColor;
        switch (g->state) {
            case GUARD_PATROL:     coneColor = (Color){255,255,0,25}; break;
            case GUARD_SUSPICIOUS: coneColor = (Color){255,180,0,35}; break;
            case GUARD_ALERT:      coneColor = (Color){255,80,0,45}; break;
            case GUARD_CHASE:      coneColor = (Color){255,0,0,50}; break;
            default:               coneColor = (Color){255,255,0,20}; break;
        }
        for (int s = 0; s < segments; s++) {
            float a1 = g->facingAngle - halfAngle + (2*halfAngle*s/segments);
            float a2 = g->facingAngle - halfAngle + (2*halfAngle*(s+1)/segments);
            Vector2 p1 = { g->pos.x + cosf(a1)*range, g->pos.y + sinf(a1)*range };
            Vector2 p2 = { g->pos.x + cosf(a2)*range, g->pos.y + sinf(a2)*range };
            DrawTriangle(g->pos, p2, p1, coneColor);
        }

        /* Shadow */
        DrawEllipse((int)g->pos.x, (int)(g->pos.y+sz/2+2), sz/2 + 4, 4, (Color){0,0,0,50});

        /* Guard tint color by state */
        Color guardTint;
        if      (g->state == GUARD_CHASE)       guardTint = (Color){255, 100, 100, 255};
        else if (g->state == GUARD_ALERT)       guardTint = (Color){255, 180, 80,  255};
        else if (g->state == GUARD_SUSPICIOUS)  guardTint = (Color){220, 220, 80,  255};
        else if (game.currentLevel >= 3)        guardTint = (Color){100, 130, 255, 255}; /* lab/vault blue */
        else if (game.currentLevel >= 1)        guardTint = (Color){130, 155, 255, 255}; /* cop blue */
        else                                    guardTint = (Color){160, 180, 255, 255}; /* house guard light */

        float bounce = (g->animFrame % 2 == 1) ? -2.0f : 0.0f;

        /* Use player sprite sheet (same walk cycle as player, just tinted blue) */
        if (game.tex.playerSheet.id != 0) {
            int frameW = game.tex.playerSheet.width  / 4;
            int frameH = game.tex.playerSheet.height / 4;
            int dirRow  = (int)g->facing; /* DIR_DOWN=0, UP=1, LEFT=2, RIGHT=3 */
            Rectangle source = { g->animFrame * frameW, dirRow * frameH, (float)frameW, (float)frameH };
            Rectangle dest   = { g->pos.x, g->pos.y + bounce, 42.0f, 42.0f };
            Vector2   origin = { 21.0f, 21.0f };
            DrawTexturePro(game.tex.playerSheet, source, dest, origin, 0.0f, guardTint);
        } else {
            /* Fallback: guard texture with direction-based flip (no free rotation) */
            Texture2D activeTex = game.tex.guardTex;
            if (game.currentLevel == 1 || game.currentLevel == 3)
                if (game.tex.guardPoliceTex.id != 0) activeTex = game.tex.guardPoliceTex;

            if (activeTex.id != 0) {
                float tw = (float)activeTex.width, th = (float)activeTex.height;
                /* flip horizontally for LEFT, no rotation ever */
                float srcW = (g->facing == DIR_LEFT) ? -tw : tw;
                float srcH = (g->facing == DIR_UP)   ? -th : th;
                float srcX = (g->facing == DIR_LEFT) ? tw  : 0;
                float srcY = (g->facing == DIR_UP)   ? th  : 0;
                Rectangle source = { srcX, srcY, srcW, srcH };
                Rectangle dest   = { g->pos.x, g->pos.y + bounce, 40.0f, 40.0f };
                Vector2   origin = { 20.0f, 20.0f };
                DrawTexturePro(activeTex, source, dest, origin, 0.0f, guardTint);
            } else {
                /* Shapes fallback */
                Color bodyC = (Color){40,60,120,255};
                if (g->state == GUARD_CHASE)      bodyC = (Color){150,40,40,255};
                else if (g->state == GUARD_ALERT) bodyC = (Color){180,120,30,255};
                DrawRectangleRounded((Rectangle){g->pos.x-sz/2+2, g->pos.y-sz/2+2, sz-4, sz-4},
                                     0.3f, 4, bodyC);
                DrawRectangle((int)(g->pos.x-8), (int)(g->pos.y-sz/2-2), 16, 6, (Color){30,40,80,255});
                float eyeOff = 4.0f;
                Vector2 ec = g->pos;
                switch (g->facing) {
                    case DIR_UP:    ec.y -= eyeOff; break;
                    case DIR_DOWN:  ec.y += eyeOff; break;
                    case DIR_LEFT:  ec.x -= eyeOff; break;
                    case DIR_RIGHT: ec.x += eyeOff; break;
                }
                DrawCircle((int)(ec.x-3), (int)ec.y, 2, WHITE);
                DrawCircle((int)(ec.x+3), (int)ec.y, 2, WHITE);
            }
        }

        /* Alert indicators */
        if (g->state == GUARD_ALERT || g->state == GUARD_CHASE) {
            DrawText("!", (int)(g->pos.x-4), (int)(g->pos.y-sz/2-18), 20, RED);
        } else if (g->state == GUARD_SUSPICIOUS) {
            DrawText("?", (int)(g->pos.x-4), (int)(g->pos.y-sz/2-18), 20, YELLOW);
        }
    }

    /* Draw distractions */
    for (int i = 0; i < game.distractionCount; i++) {
        if (game.distractions[i].active) {
            float pulse = sinf(GetTime()*8) * 0.3f + 0.7f;
            float r = 12 * pulse;
            DrawCircleLines((int)game.distractions[i].pos.x,
                           (int)game.distractions[i].pos.y, r, (Color){255,200,50,150});
        }
    }
}

bool IsPlayerDetected(void) {
    for (int i = 0; i < game.level.guardCount; i++) {
        Guard *g = &game.level.guards[i];
        if (!g->active) continue;
        if (g->state == GUARD_ALERT || g->state == GUARD_CHASE) return true;
    }
    return false;
}

void AlertNearbyGuards(Vector2 pos, float radius) {
    for (int i = 0; i < game.level.guardCount; i++) {
        Guard *g = &game.level.guards[i];
        if (!g->active) continue;
        if (g->state == GUARD_PATROL || g->state == GUARD_SUSPICIOUS) {
            if (DistanceBetween(g->pos, pos) < radius) {
                g->state = GUARD_SUSPICIOUS;
                g->investigatePos = game.player.pos;
                g->stateTimer = 0;
            }
        }
    }
}
