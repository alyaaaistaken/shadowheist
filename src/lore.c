#include "lore.h"
#include "utils.h"

static int loreSlide = 0;
static float loreTimer = 0;
static float loreFade = 0;

#define LORE_SLIDES 5

static const char *loreTitles[LORE_SLIDES] = {
    "THE BETRAYAL",
    "THE LEGEND",
    "THE PLAN",
    "THE FIVE HEISTS",
    "THE INFINITY VAULT"
};

static const char *loreTexts[LORE_SLIDES] = {
    "Rex Shade was the best in the business.\nA phantom. A ghost. No vault was safe.\nUntil his own crew stabbed him in the back.",
    "Left with nothing but his skills and a burning grudge,\nRex swore an oath: He would become the greatest\nthief the world had ever seen.",
    "Five targets. Each more dangerous than the last.\nFrom suburban homes to high-security labs.\nEach job brings him closer to the ultimate prize.",
    "Armed with cunning, stealth, and whatever tools\nhe can scrounge, Rex must navigate guards,\nlasers, cameras, and traps.",
    "At the end of the road lies the Infinity Vault:\na mythical machine that generates limitless wealth.\nSteal it, and Rex becomes... unstoppable."
};

void InitLore(void) {
    loreSlide = 0;
    loreTimer = 0;
    loreFade = 0;
}

void UpdateLore(void) {
    float dt = game.deltaTime;
    loreTimer += dt;
    loreFade += dt * 1.5f;
    if (loreFade > 1.0f) loreFade = 1.0f;

    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_E)) {
        loreSlide++;
        loreFade = 0;
        loreTimer = 0;
        if (loreSlide >= LORE_SLIDES) {
            game.showedLore = true;
            ChangeState(STATE_LEVEL_SELECT);
        }
    }
    /* skip all */
    if (IsKeyPressed(KEY_ESCAPE)) {
        game.showedLore = true;
        ChangeState(STATE_LEVEL_SELECT);
    }
}

void DrawLore(void) {
    ClearBackground((Color){5, 8, 18, 255});

    if (loreSlide >= LORE_SLIDES) return;

    unsigned char alpha = (unsigned char)(loreFade * 255);

    /* Lore background */
    if (game.tex.loreBgTex.id != 0) {
        DrawTexturePro(game.tex.loreBgTex,
            (Rectangle){0,0,(float)game.tex.loreBgTex.width,(float)game.tex.loreBgTex.height},
            (Rectangle){0,0,SCREEN_WIDTH,SCREEN_HEIGHT}, (Vector2){0,0}, 0,
            (Color){255,255,255,160});
        /* dark gradient at bottom so dialog box reads clearly */
        for (int i = 0; i < 280; i++) {
            unsigned char a = (unsigned char)(i * 0.9f);
            DrawRectangle(0, SCREEN_HEIGHT - 280 + i, SCREEN_WIDTH, 1, (Color){0,0,0,a});
        }
    } else {
        /* Procedural noir cityscape fallback */
        float t = GetTime();
        /* city skyline silhouette */
        int heights[] = {180,220,150,260,200,140,300,190,240,170,230,160,280,210,150};
        for (int i = 0; i < 15; i++) {
            int bx = i * 90;
            int bh = heights[i];
            int by = SCREEN_HEIGHT - bh - 120;
            DrawRectangle(bx, by, 82, bh, (Color){12,15,25,255});
            /* windows */
            for (int wy = by+10; wy < SCREEN_HEIGHT-130; wy += 18)
                for (int wx = bx+8; wx < bx+74; wx += 14) {
                    int on = ((wx*73+wy*37+i*11) % 100) > 35;
                    if (on) DrawRectangle(wx, wy, 8, 10, (Color){240,200,80,(unsigned char)(100+sinf(t*0.3f+wx)*30)});
                }
        }
        /* stars */
        for (int i = 0; i < 60; i++) {
            int sx = (i*137)%SCREEN_WIDTH, sy = (i*89)%300;
            float twinkle = sinf(t*2+i*0.7f)*0.5f+0.5f;
            DrawCircle(sx, sy, 1, (Color){200,210,255,(unsigned char)(100*twinkle)});
        }
        /* moon */
        DrawCircle(1100, 70, 38, (Color){230,225,200,220});
        DrawCircle(1114, 60, 34, (Color){5,8,18,255}); /* crescent cutout */
        /* gradient overlay top */
        for (int i=0;i<120;i++)
            DrawRectangle(0,i,SCREEN_WIDTH,1,(Color){5,8,18,(unsigned char)(120-i)});
    }

    /* Draw Bandit Portrait on the left */
    if (game.tex.banditPortraitTex.id) {
        float scale = 0.9f;
        float pw = game.tex.banditPortraitTex.width * scale;
        float ph = game.tex.banditPortraitTex.height * scale;
        DrawTextureEx(game.tex.banditPortraitTex, (Vector2){120, SCREEN_HEIGHT - ph - 20}, 0.0f, scale, (Color){255,255,255,alpha});
    }

    /* Dialogue box */
    int boxX = 400;
    int boxY = SCREEN_HEIGHT - 280;
    int boxW = 800;
    int boxH = 200;
    
    DrawRectangle(boxX, boxY, boxW, boxH, (Color){20, 22, 30, (int)(alpha*0.95f)});
    DrawRectangleLinesEx((Rectangle){(float)boxX, (float)boxY, (float)boxW, (float)boxH}, 3, (Color){100, 180, 255, alpha});

    /* Title of dialogue */
    DrawText(loreTitles[loreSlide], boxX + 30, boxY + 25, 30, (Color){255,210,80,alpha});

    /* Text — line by line */
    const char *text = loreTexts[loreSlide];
    int lineY = boxY + 80;
    char line[256];
    int li = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] == '\n' || text[i+1] == '\0') {
            if (text[i+1] == '\0') line[li++] = text[i];
            line[li] = '\0';
            DrawText(line, boxX + 40, lineY, 22, (Color){220,220,230,alpha});
            lineY += 32;
            li = 0;
        } else {
            line[li++] = text[i];
        }
    }

    /* progress dots */
    for (int i = 0; i < LORE_SLIDES; i++) {
        Color dc = (i == loreSlide) ? (Color){220,200,80,alpha} : (Color){80,80,100,(unsigned char)(alpha*0.5f)};
        DrawCircle(boxX + boxW/2 - (LORE_SLIDES*16)/2 + i*16 + 8, boxY + boxH - 25, 5, dc);
    }

    DrawTextCentered("SPACE to continue  |  ESC to skip", SCREEN_HEIGHT-40, 14,
                     (Color){100,100,120,150});
}
