#include "utils.h"

/* ── Tile collision ──────────────────────────────────────── */
bool IsTileSolid(int t) {
    return (t == TILE_EMPTY || t == TILE_WALL || t == TILE_WALL_ALT || t == TILE_WINDOW ||
            t == TILE_DOOR_CLOSED || t == TILE_DOOR_LOCKED || t == TILE_FURNITURE);
}

bool IsPositionBlocked(float x, float y) {
    int tx = (int)(x / TILE_SIZE);
    int ty = (int)(y / TILE_SIZE);
    if (tx < 0 || ty < 0 || tx >= game.level.width || ty >= game.level.height)
        return true;
    return IsTileSolid(game.level.tiles[ty][tx]);
}

bool CanPlayerPass(float cx, float cy, float hw, float hh) {
    return !IsPositionBlocked(cx - hw, cy - hh) &&
           !IsPositionBlocked(cx + hw, cy - hh) &&
           !IsPositionBlocked(cx - hw, cy + hh) &&
           !IsPositionBlocked(cx + hw, cy + hh);
}

/* ── Geometry ────────────────────────────────────────────── */
float AngleBetween(Vector2 a, Vector2 b) {
    return atan2f(b.y - a.y, b.x - a.x);
}

float DistanceBetween(Vector2 a, Vector2 b) {
    float dx = b.x - a.x, dy = b.y - a.y;
    return sqrtf(dx*dx + dy*dy);
}

bool LineOfSight(Vector2 from, Vector2 to) {
    float dist = DistanceBetween(from, to);
    int steps = (int)(dist / 8.0f);
    if (steps < 1) steps = 1;
    for (int i = 0; i <= steps; i++) {
        float t = (float)i / (float)steps;
        float x = from.x + (to.x - from.x) * t;
        float y = from.y + (to.y - from.y) * t;
        int tx = (int)(x / TILE_SIZE);
        int ty = (int)(y / TILE_SIZE);
        if (tx < 0||ty < 0||tx >= game.level.width||ty >= game.level.height) return false;
        int tile = game.level.tiles[ty][tx];
        if (tile == TILE_WALL || tile == TILE_WALL_ALT || tile == TILE_WINDOW ||
            tile == TILE_DOOR_CLOSED || tile == TILE_DOOR_LOCKED)
            return false;
    }
    return true;
}

/* ── Drawing helpers ─────────────────────────────────────── */
void DrawTextCentered(const char *text, int y, int fontSize, Color color) {
    int w = MeasureText(text, fontSize);
    DrawText(text, SCREEN_WIDTH/2 - w/2, y, fontSize, color);
}

void DrawTextShadow(const char *t, int x, int y, int sz, Color c) {
    DrawText(t, x+2, y+2, sz, (Color){0,0,0,160});
    DrawText(t, x, y, sz, c);
}

Color ColorLerp(Color a, Color b, float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    return (Color){
        (unsigned char)(a.r + (b.r - a.r)*t),
        (unsigned char)(a.g + (b.g - a.g)*t),
        (unsigned char)(a.b + (b.b - a.b)*t),
        (unsigned char)(a.a + (b.a - a.a)*t)
    };
}

int RandRange(int lo, int hi) {
    if (lo >= hi) return lo;
    return lo + (rand() % (hi - lo + 1));
}
