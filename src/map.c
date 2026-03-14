#include "map.h"
#include "utils.h"

/* colour palettes per theme (fallback when textures not loaded) */
static const Color wallColors[]  = {
    {82,58,44,255}, {92,96,104,255}, {38,54,80,255}, {52,48,44,255}
};
static const Color wallAltColors[] = {
    {70,48,36,255}, {78,82,90,255}, {32,46,72,255}, {44,40,36,255}
};
/* Cleaner, more modern floor base colors */
static const Color floorColors[] = {
    {155,118,72,255},  /* wood   - warm oak */
    {172,168,158,255}, /* tile   - cool cement */
    {88,55,75,255},    /* carpet - rich burgundy */
    {55,70,95,255},    /* lab    - dark slate blue */
    {205,200,190,255}  /* marble - warm white */
};

/* helper: clamp a component */
static int Clamp8(int v) { return v<0?0:v>255?255:v; }

/* draw a texture scaled to tile size, or a patterned procedural fallback */
static void DrawTileTex(Texture2D tex, int px, int py, Color fallback) {
    if (tex.id != 0) {
        /* Very subtle brightness variation per tile - keep it clean */
        int hash = ((px/TILE_SIZE)*73 + (py/TILE_SIZE)*137) & 0x0F;
        int sh = (hash - 8) / 4; /* small range: -2 to +1 */
        Color tint = {
            (unsigned char)Clamp8(255 + sh),
            (unsigned char)Clamp8(255 + sh),
            (unsigned char)Clamp8(255 + sh),
            255
        };
        DrawTexturePro(tex,
            (Rectangle){0, 0, (float)tex.width, (float)tex.height},
            (Rectangle){(float)px, (float)py, (float)TILE_SIZE, (float)TILE_SIZE},
            (Vector2){0,0}, 0, tint);
    } else {
        /* Procedural floor pattern based on which theme we're using */
        /* Determine which floor type this color corresponds to */
        bool isWood   = (fallback.r > 130 && fallback.g > 90 && fallback.b < 100);
        bool isTile   = (fallback.r > 150 && fallback.g > 145 && fallback.b > 135 && fallback.r < 200);
        bool isMarble = (fallback.r > 195);
        bool isLab    = (fallback.b > 80 && fallback.r < 100);

        int hash = ((px/TILE_SIZE)*73 + (py/TILE_SIZE)*137) & 0x0F;
        int v = (hash - 8) / 2; /* subtle variation */
        Color col = {
            (unsigned char)Clamp8(fallback.r + v),
            (unsigned char)Clamp8(fallback.g + v),
            (unsigned char)Clamp8(fallback.b + v),
            255
        };
        DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, col);

        if (isWood) {
            /* Wood grain - horizontal lines of slightly different shade */
            for (int g2 = 0; g2 < TILE_SIZE; g2 += 6) {
                int gv = ((px/TILE_SIZE + g2) * 31) & 0x07;
                Color gc = {(unsigned char)Clamp8(col.r-8+gv),(unsigned char)Clamp8(col.g-6+gv/2),(unsigned char)Clamp8(col.b-4),180};
                DrawRectangle(px, py+g2, TILE_SIZE, 2, gc);
            }
            /* Subtle knot */
            if (hash == 5) {
                DrawCircleLines(px+TILE_SIZE/3, py+TILE_SIZE/2, 5, (Color){Clamp8(col.r-20),Clamp8(col.g-15),Clamp8(col.b-10),60});
            }
        } else if (isTile) {
            /* Grid tile pattern - thin grout lines */
            DrawRectangle(px, py, TILE_SIZE, 1, (Color){120,115,108,180});
            DrawRectangle(px, py, 1, TILE_SIZE, (Color){120,115,108,180});
            /* Slight center highlight */
            DrawRectangle(px+2, py+2, TILE_SIZE-4, TILE_SIZE-4, (Color){255,255,255,8});
        } else if (isMarble) {
            /* Marble - thin vein lines */
            DrawRectangle(px, py, TILE_SIZE, 1, (Color){170,165,155,60});
            DrawRectangle(px, py, 1, TILE_SIZE, (Color){170,165,155,60});
            if (hash > 10) {
                /* vein */
                int vx1=px+hash*3%40+4, vy1=py+4, vx2=px+hash*5%50+8, vy2=py+TILE_SIZE-6;
                DrawLine(vx1,vy1,vx2,vy2,(Color){140,135,125,80});
            }
            /* Gloss highlight */
            DrawRectangle(px+2, py+2, TILE_SIZE/3, TILE_SIZE/3, (Color){255,255,255,12});
        } else if (isLab) {
            /* Lab floor - clean industrial grid */
            DrawRectangle(px, py, TILE_SIZE, 1, (Color){40,55,80,180});
            DrawRectangle(px, py, 1, TILE_SIZE, (Color){40,55,80,180});
            /* Corner bolts */
            DrawRectangle(px+2, py+2, 4, 4, (Color){60,80,110,180});
            DrawRectangle(px+TILE_SIZE-6, py+2, 4, 4, (Color){60,80,110,180});
            DrawRectangle(px+2, py+TILE_SIZE-6, 4, 4, (Color){60,80,110,180});
            DrawRectangle(px+TILE_SIZE-6, py+TILE_SIZE-6, 4, 4, (Color){60,80,110,180});
        } else {
            /* Carpet - subtle crosshatch */
            if (hash % 3 == 0)
                DrawRectangle(px+2, py+2, TILE_SIZE-4, TILE_SIZE-4, (Color){255,255,255,8});
        }
    }
}

void DrawMap(void) {
    LevelData *l = &game.level;
    GameTextures *t = &game.tex;
    int wt = l->themeWall  % 4;
    int ft = l->themeFloor % 5;

    /* only draw visible tiles */
    int camTX = (int)((game.cam.target.x - SCREEN_WIDTH/2.0f/game.cam.zoom) / TILE_SIZE) - 1;
    int camTY = (int)((game.cam.target.y - SCREEN_HEIGHT/2.0f/game.cam.zoom) / TILE_SIZE) - 1;
    int camBX = camTX + (int)(SCREEN_WIDTH/game.cam.zoom/TILE_SIZE) + 3;
    int camBY = camTY + (int)(SCREEN_HEIGHT/game.cam.zoom/TILE_SIZE) + 3;
    if (camTX < 0) camTX = 0;
    if (camTY < 0) camTY = 0;
    if (camBX > l->width)  camBX = l->width;
    if (camBY > l->height) camBY = l->height;

    for (int y = camTY; y < camBY; y++) {
        for (int x = camTX; x < camBX; x++) {
            int tile = l->tiles[y][x];
            int px = x * TILE_SIZE;
            int py = y * TILE_SIZE;

            switch (tile) {
            case TILE_EMPTY: {
                /* Outside the building — draw garden (brick levels) or road (other themes)
                   instead of leaving the black window background visible. */
                int ehash = ((x * 73) + (y * 137)) & 0x1F;
                if (wt == 0) {
                    /* Brick exterior (suburban levels 1-2) → garden / grass */
                    Color grass = {
                        (unsigned char)(30  + (ehash & 0x0F)),
                        (unsigned char)(82  + (ehash & 0x1F)),
                        (unsigned char)(24  + (ehash & 0x07)),
                        255
                    };
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, grass);
                    /* subtle grass tufts */
                    if (ehash % 5 == 0)
                        DrawRectangle(px + (ehash & 0x0F)*3, py + (ehash & 0x07)*6, 3, 8,
                                      (Color){18, 60, 16, 180});
                    if (ehash % 7 == 0)
                        DrawRectangle(px + ehash*2%48, py + ehash*3%48, 2, 6,
                                      (Color){18, 60, 16, 160});
                    /* garden path (stone slabs) — every 3rd column */
                    if (x % 3 == 0) {
                        DrawRectangle(px+14, py+14, TILE_SIZE-28, TILE_SIZE-28,
                                      (Color){160, 148, 130, 90});
                        DrawRectangleLinesEx(
                            (Rectangle){(float)(px+14),(float)(py+14),(float)(TILE_SIZE-28),(float)(TILE_SIZE-28)},
                            1, (Color){120,110,95,80});
                    }
                    /* flower patches — hash-scattered */
                    if (ehash % 9 == 1) {
                        int fx = px + 8 + (ehash & 0x07)*4;
                        int fy = py + 10 + (ehash & 0x03)*8;
                        DrawCircle(fx, fy, 4, (Color){220,40,80,220});    /* red */
                        DrawCircle(fx, fy, 2, (Color){255,230,50,255});   /* yellow centre */
                    }
                    if (ehash % 11 == 3) {
                        int fx = px + 32 + (ehash & 0x05)*3;
                        int fy = py + 18 + (ehash & 0x05)*4;
                        DrawCircle(fx, fy, 4, (Color){180,80,220,210});   /* purple */
                        DrawCircle(fx, fy, 2, (Color){255,240,80,255});
                    }
                    if (ehash % 13 == 7) {
                        int fx = px + 20 + (ehash & 0x09)*2;
                        int fy = py + 32 + (ehash & 0x03)*5;
                        DrawCircle(fx, fy, 4, (Color){255,180,30,220});   /* orange */
                        DrawCircle(fx, fy, 2, (Color){255,255,120,255});
                    }
                    /* garden hose — winding dark-green line on hose tiles */
                    if (ehash % 17 == 5) {
                        DrawLineEx(
                            (Vector2){(float)(px+4), (float)(py+TILE_SIZE/2)},
                            (Vector2){(float)(px+TILE_SIZE-4), (float)(py+TILE_SIZE/2+8)},
                            3.0f, (Color){30, 90, 30, 200});
                        DrawLineEx(
                            (Vector2){(float)(px+TILE_SIZE-4), (float)(py+TILE_SIZE/2+8)},
                            (Vector2){(float)(px+TILE_SIZE/2), (float)(py+TILE_SIZE-6)},
                            3.0f, (Color){30, 90, 30, 200});
                        /* nozzle */
                        DrawCircle(px + TILE_SIZE/2, py + TILE_SIZE - 6, 4,
                                   (Color){60, 130, 50, 255});
                    }
                } else {
                    /* Other themes (concrete/lab/mansion) → road / asphalt */
                    Color road = {
                        (unsigned char)(48 + (ehash & 0x07)),
                        (unsigned char)(48 + (ehash & 0x07)),
                        (unsigned char)(50 + (ehash & 0x07)),
                        255
                    };
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, road);
                    /* subtle crack */
                    if (ehash % 6 == 0)
                        DrawLine(px + ehash % 32, py,
                                 px + ehash % 48, py + TILE_SIZE,
                                 (Color){28, 28, 28, 90});
                }
                break;
            }
            case TILE_FLOOR: case TILE_SPAWN: case TILE_EXIT:
                DrawTileTex(t->floorTex[ft], px, py, floorColors[ft]);
                if (tile == TILE_EXIT) {
                    float glow = sinf(GetTime()*2.5f)*0.5f+0.5f;
                    unsigned char ga = (unsigned char)(30 + 50*glow);
                    DrawRectangle(px+2,py+2,TILE_SIZE-4,TILE_SIZE-4,(Color){0,210,40,ga});
                    DrawRectangleLinesEx((Rectangle){(float)(px+2),(float)(py+2),
                        TILE_SIZE-4.0f,TILE_SIZE-4.0f},2.5f,(Color){60,255,80,(unsigned char)(160+80*glow)});
                    DrawText("EXIT",px+6,py+TILE_SIZE/2-7,13,(Color){100,255,110,(unsigned char)(180*glow)});
                }
                break;
            case TILE_WALL:
                DrawTileTex(t->wallTex[wt], px, py, wallColors[wt]);
                /* top highlight + bottom shadow for depth */
                DrawRectangle(px, py, TILE_SIZE, 3, (Color){255,255,255,20});
                DrawRectangle(px, py+TILE_SIZE-3, TILE_SIZE, 3, (Color){0,0,0,30});
                break;
            case TILE_WALL_ALT:
                DrawTileTex(t->wallTex[wt], px, py, wallAltColors[wt]);
                DrawRectangle(px, py, TILE_SIZE, 2, (Color){255,255,255,15});
                break;
            case TILE_WINDOW: {
                DrawTileTex(t->wallTex[wt], px, py, wallColors[wt]);
                /* animated pane — subtle shimmer */
                float wt2 = GetTime();
                unsigned char wglow = (unsigned char)(185 + sinf(wt2*0.7f + x*0.5f)*18);
                DrawRectangle(px+10, py+8, TILE_SIZE-20, TILE_SIZE-16, (Color){120,170,wglow,200});
                /* cross frame */
                DrawRectangleLinesEx((Rectangle){(float)(px+10),(float)(py+8),
                    (float)(TILE_SIZE-20),(float)(TILE_SIZE-16)}, 3, (Color){55,45,35,255});
                DrawLine(px+TILE_SIZE/2, py+8, px+TILE_SIZE/2, py+TILE_SIZE-8, (Color){55,45,35,220});
                DrawLine(px+10, py+TILE_SIZE/2, px+TILE_SIZE-10, py+TILE_SIZE/2, (Color){55,45,35,180});
                /* glint */
                DrawRectangle(px+13, py+11, 6, 3, (Color){255,255,255,60});
                break;
            }
            case TILE_DOOR_OPEN:
                DrawTileTex(t->floorTex[ft], px, py, floorColors[ft]);
                /* open door panel swung to the side */
                DrawRectangle(px, py, 5, TILE_SIZE, (Color){100,65,30,255});
                DrawRectangle(px+1, py+2, 3, TILE_SIZE-4, (Color){130,88,45,255});
                /* door-frame shadow */
                DrawRectangle(px+5, py, 4, TILE_SIZE, (Color){0,0,0,40});
                /* door knob */
                DrawCircle(px+4, py+TILE_SIZE/2, 3, (Color){200,170,60,255});
                break;
            case TILE_DOOR_CLOSED:
                if (t->doorClosedTex.id != 0) {
                    DrawTexturePro(t->doorClosedTex,
                        (Rectangle){0,0,(float)t->doorClosedTex.width,(float)t->doorClosedTex.height},
                        (Rectangle){(float)px,(float)py,(float)TILE_SIZE,(float)TILE_SIZE},
                        (Vector2){0,0}, 0, WHITE);
                } else {
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, (Color){140,95,50,255});
                    DrawCircle(px+TILE_SIZE-14, py+TILE_SIZE/2, 3, (Color){200,180,60,255});
                }
                break;
            case TILE_DOOR_LOCKED:
                if (t->doorClosedTex.id != 0) {
                    DrawTexturePro(t->doorClosedTex,
                        (Rectangle){0,0,(float)t->doorClosedTex.width,(float)t->doorClosedTex.height},
                        (Rectangle){(float)px,(float)py,(float)TILE_SIZE,(float)TILE_SIZE},
                        (Vector2){0,0}, 0, (Color){200,180,150,255}); /* tinted darker */
                } else {
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, (Color){100,65,35,255});
                }
                /* lock icon overlay */
                DrawCircle(px+TILE_SIZE-14, py+TILE_SIZE/2, 4, (Color){180,160,40,255});
                DrawRectangle(px+TILE_SIZE-18, py+TILE_SIZE/2, 8, 8, (Color){180,160,40,255});
                break;
            case TILE_DARK_ZONE:
                DrawTileTex(t->floorTex[ft], px, py, floorColors[ft]);
                DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, (Color){0,0,22,148});
                DrawRectangle(px, py, 8, TILE_SIZE, (Color){0,0,50,40});
                DrawRectangle(px+TILE_SIZE-8, py, 8, TILE_SIZE, (Color){0,0,50,40});
                break;
            case TILE_FURNITURE: {
                /* ── Minecraft-style blocky furniture ─────────────────────
                   Hash on tile position gives 6 visually distinct objects.
                   Rules: rectangles ONLY, strong 2px black outline, flat colours. */
                DrawTileTex(t->floorTex[ft], px, py, floorColors[ft]);
                int fhash = ((x * 31) + (y * 17)) % 6;
                switch (fhash) {

                case 0: { /* BOOKSHELF — 3 rows of coloured book blocks */
                    int S = TILE_SIZE;
                    DrawRectangle(px+4, py+4, S-8, S-8, (Color){74,50,28,255});   /* frame */
                    /* Row 1 books */
                    DrawRectangle(px+6,  py+6,  9, S/3-3, (Color){180, 60, 60,255});
                    DrawRectangle(px+15, py+6,  9, S/3-3, (Color){ 60,120,180,255});
                    DrawRectangle(px+24, py+6,  9, S/3-3, (Color){200,180, 40,255});
                    DrawRectangle(px+33, py+6,  8, S/3-3, (Color){ 80,180, 80,255});
                    DrawRectangle(px+41, py+6, 14, S/3-3, (Color){180, 90,200,255});
                    /* Row 2 */
                    DrawRectangle(px+6,  py+6+S/3,  12, S/3-3, (Color){ 60,160,160,255});
                    DrawRectangle(px+18, py+6+S/3,   8, S/3-3, (Color){200,100, 50,255});
                    DrawRectangle(px+26, py+6+S/3,  10, S/3-3, (Color){140, 60, 60,255});
                    DrawRectangle(px+36, py+6+S/3,  19, S/3-3, (Color){100,160, 80,255});
                    /* Row 3 */
                    DrawRectangle(px+6,  py+6+2*S/3, 16, S/3-4, (Color){160,160, 60,255});
                    DrawRectangle(px+22, py+6+2*S/3, 12, S/3-4, (Color){ 60, 80,200,255});
                    DrawRectangle(px+34, py+6+2*S/3, 21, S/3-4, (Color){200, 60,100,255});
                    DrawRectangleLinesEx((Rectangle){(float)(px+4),(float)(py+4),(float)(S-8),(float)(S-8)},2,(Color){20,12,4,255});
                    break;
                }
                case 1: { /* CHEST — oak lid + iron latch */
                    int S = TILE_SIZE;
                    DrawRectangle(px+5, py+20, S-10, S-24, (Color){160,110, 55,255}); /* base */
                    DrawRectangle(px+5, py+10, S-10,    12, (Color){180,130, 65,255}); /* lid  */
                    DrawRectangle(px+5, py+10, S-10,     2, (Color){200,150, 75,255}); /* lid highlight */
                    /* latch */
                    DrawRectangle(px+S/2-5, py+19, 10,  5, (Color){ 90, 90, 90,255});
                    DrawRectangle(px+S/2-3, py+21,  6,  2, (Color){200,200,200,255});
                    /* side bands */
                    DrawRectangle(px+5,   py+10, 4, S-14, (Color){100, 68, 30,255});
                    DrawRectangle(px+S-9, py+10, 4, S-14, (Color){100, 68, 30,255});
                    DrawRectangleLinesEx((Rectangle){(float)(px+5),(float)(py+10),(float)(S-10),(float)(S-14)},2,(Color){30,18, 6,255});
                    break;
                }
                case 2: { /* CRAFTING TABLE — oak with cross-pattern face */
                    int S = TILE_SIZE;
                    DrawRectangle(px+4, py+4, S-8, S-8, (Color){168,120, 60,255});  /* body */
                    DrawRectangle(px+4, py+4, S-8,    5, (Color){195,145, 75,255}); /* top face */
                    /* 2x2 crafting grid on face */
                    DrawRectangle(px+ 8, py+12, 20, 20, (Color){140, 95, 45,255});
                    DrawRectangle(px+32, py+12, 20, 20, (Color){140, 95, 45,255});
                    DrawRectangle(px+ 8, py+36, 20, 20, (Color){140, 95, 45,255});
                    DrawRectangle(px+32, py+36, 20, 20, (Color){140, 95, 45,255});
                    /* grid lines */
                    DrawRectangle(px+28, py+12,  4, 44, (Color){ 90, 55, 22,255});
                    DrawRectangle(px+ 8, py+32, 44,  4, (Color){ 90, 55, 22,255});
                    DrawRectangleLinesEx((Rectangle){(float)(px+4),(float)(py+4),(float)(S-8),(float)(S-8)},2,(Color){50,28, 8,255});
                    break;
                }
                case 3: { /* BED — pillow + blanket blocks */
                    int S = TILE_SIZE;
                    DrawRectangle(px+4, py+4, S-8, S-8, (Color){130, 80, 38,255}); /* frame */
                    DrawRectangle(px+6, py+6, S-12, 16, (Color){230,220,200,255}); /* pillow */
                    DrawRectangle(px+6, py+22, S-12, S-28, (Color){70,100,200,255}); /* blanket */
                    /* blanket fold */
                    DrawRectangle(px+6, py+22, S-12, 4, (Color){90,120,220,255});
                    /* pillow seam */
                    DrawRectangle(px+S/2-1, py+6, 2, 16, (Color){200,190,170,200});
                    DrawRectangleLinesEx((Rectangle){(float)(px+4),(float)(py+4),(float)(S-8),(float)(S-8)},2,(Color){50,28, 8,255});
                    break;
                }
                case 4: { /* BARREL — stave plank + iron hoop */
                    int S = TILE_SIZE;
                    DrawRectangle(px+8, py+4, S-16, S-8, (Color){140, 95, 48,255}); /* body */
                    /* stave dividers */
                    DrawRectangle(px+16, py+4, 3, S-8, (Color){105, 68, 28,255});
                    DrawRectangle(px+29, py+4, 3, S-8, (Color){105, 68, 28,255});
                    DrawRectangle(px+42, py+4, 3, S-8, (Color){105, 68, 28,255});
                    /* iron hoops */
                    DrawRectangle(px+8, py+12, S-16, 5, (Color){ 70, 70, 70,255});
                    DrawRectangle(px+8, py+S-16,S-16, 5, (Color){ 70, 70, 70,255});
                    DrawRectangleLinesEx((Rectangle){(float)(px+8),(float)(py+4),(float)(S-16),(float)(S-8)},2,(Color){40,24, 8,255});
                    break;
                }
                default: { /* WOODEN CABINET — two-door cupboard */
                    int S = TILE_SIZE;
                    DrawRectangle(px+4, py+4, S-8, S-8, (Color){115, 78, 42,255});
                    DrawRectangle(px+4, py+4,  S-8,  5, (Color){140, 96, 52,255}); /* top */
                    /* left door */
                    DrawRectangle(px+6,      py+10, S/2-9, S-16, (Color){130, 88, 48,255});
                    DrawRectangleLinesEx((Rectangle){(float)(px+6),(float)(py+10),(float)(S/2-9),(float)(S-16)},2,(Color){60,36,14,255});
                    /* right door */
                    DrawRectangle(px+S/2+2,  py+10, S/2-9, S-16, (Color){130, 88, 48,255});
                    DrawRectangleLinesEx((Rectangle){(float)(px+S/2+2),(float)(py+10),(float)(S/2-9),(float)(S-16)},2,(Color){60,36,14,255});
                    /* knobs */
                    DrawRectangle(px+S/2-7,  py+S/2-3, 4, 6, (Color){190,158, 70,255});
                    DrawRectangle(px+S/2+3,  py+S/2-3, 4, 6, (Color){190,158, 70,255});
                    DrawRectangleLinesEx((Rectangle){(float)(px+4),(float)(py+4),(float)(S-8),(float)(S-8)},2,(Color){40,22, 6,255});
                    break;
                }
                }
                break;
            }
            }
        }
    }

    /* ── Fog of War overlay ─────────────────────────────────
       Only active during the heist / pause screen.
       Unexplored  → pitch black.
       Explored    → 40% dim (you remember the layout, but details are dark). */
    if (game.state == STATE_HEIST || game.state == STATE_PAUSED) {
        for (int y = camTY; y < camBY; y++) {
            for (int x = camTX; x < camBX; x++) {
                if (!game.fovVisible[y][x]) {
                    int px2 = x * TILE_SIZE;
                    int py2 = y * TILE_SIZE;
                    if (!game.fog[y][x]) {
                        DrawRectangle(px2, py2, TILE_SIZE, TILE_SIZE, (Color){0, 0, 0, 128});
                    } else {
                        DrawRectangle(px2, py2, TILE_SIZE, TILE_SIZE, (Color){0, 0, 10, 105});
                    }
                }
            }
        }
    }
}

int GetTileAt(int tx, int ty) {
    if (tx < 0||ty < 0||tx >= game.level.width||ty >= game.level.height) return TILE_WALL;
    return game.level.tiles[ty][tx];
}

void SetTileAt(int tx, int ty, int val) {
    if (tx < 0||ty < 0||tx >= game.level.width||ty >= game.level.height) return;
    game.level.tiles[ty][tx] = val;
}

void OpenDoorAt(int tx, int ty) {
    if (GetTileAt(tx, ty) == TILE_DOOR_CLOSED || GetTileAt(tx, ty) == TILE_DOOR_LOCKED)
        SetTileAt(tx, ty, TILE_DOOR_OPEN);
}

/* ── Fog of War ──────────────────────────────────────────── */

void ResetFOG(void) {
    memset(game.fog,        0, sizeof(game.fog));
    memset(game.fovVisible, 0, sizeof(game.fovVisible));
}

/* BFS flood-fill from the player tile.
   Expands through passable tiles (floor, open doors, etc.),
   stops AT walls/closed-doors so their faces are still revealed.
   Range is capped so rooms behind long corridors aren't spoiled. */
void UpdateFOV(void) {
    memset(game.fovVisible, 0, sizeof(game.fovVisible));

    int sx = (int)(game.player.pos.x / TILE_SIZE);
    int sy = (int)(game.player.pos.y / TILE_SIZE);
    if (sx < 0 || sy < 0 || sx >= game.level.width || sy >= game.level.height) return;

    /* Static BFS queue — avoids VLA / alloca on every frame */
    static short qx[MAX_MAP_H * MAX_MAP_W];
    static short qy[MAX_MAP_H * MAX_MAP_W];
    int head = 0, tail = 0;

    game.fovVisible[sy][sx] = true;
    game.fog[sy][sx]        = true;
    qx[tail] = (short)sx;
    qy[tail] = (short)sy;
    tail++;

    const int FOV_RANGE = 15; /* manhattan-distance cap */
    const int DX[4] = {1,-1,0,0};
    const int DY[4] = {0,0,1,-1};

    while (head < tail) {
        int x = qx[head], y = qy[head]; head++;

        /* Don't expand beyond vision radius */
        if ((x-sx)*(x-sx) + (y-sy)*(y-sy) > FOV_RANGE*FOV_RANGE) continue;

        /* Solid tiles are visible (their face) but block expansion */
        int tile = game.level.tiles[y][x];
        bool solid = (tile == TILE_EMPTY    || tile == TILE_WALL      ||
                      tile == TILE_WALL_ALT || tile == TILE_WINDOW    ||
                      tile == TILE_DOOR_CLOSED || tile == TILE_DOOR_LOCKED ||
                      tile == TILE_FURNITURE);
        if (solid) continue;   /* reveal the tile but don't look through it */

        for (int d = 0; d < 4; d++) {
            int nx = x + DX[d], ny = y + DY[d];
            if (nx < 0 || ny < 0 || nx >= game.level.width || ny >= game.level.height) continue;
            if (game.fovVisible[ny][nx]) continue;
            game.fovVisible[ny][nx] = true;
            game.fog[ny][nx]        = true;
            qx[tail] = (short)nx;
            qy[tail] = (short)ny;
            tail++;
        }
    }
}
