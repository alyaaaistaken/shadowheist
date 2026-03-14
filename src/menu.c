#include "menu.h"
#include "lore.h"
#include "setup.h"
#include "utils.h"

static Texture2D SafeLoad(const char *p) {
    if (FileExists(p)) return LoadTexture(p);
    return (Texture2D){0};
}

/* -- Main Menu -- */
static int menuSel = 0;
static float bgScroll = 0;
static float menuAnim = 0;

void UpdateMenu(void) {
    menuAnim += GetFrameTime();
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) { menuSel--; if (menuSel<0) menuSel=2; }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) { menuSel++; if (menuSel>2) menuSel=0; }
    
    bool clicked = false;
    Vector2 mpos = GetMousePosition();
    for (int i = 0; i < 3; i++) {
        int y = 300 + i * 78;
        Rectangle bounds = {SCREEN_WIDTH/2 - 150, y - 8, 300, 50};
        if (CheckCollisionPointRec(mpos, bounds)) {
            menuSel = i;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) clicked = true;
        }
    }

    if (clicked || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        switch (menuSel) {
            case 0:
                if (!game.showedLore) { InitLore(); ChangeState(STATE_LORE); }
                else ChangeState(STATE_LEVEL_SELECT);
                break;
            case 1: 
                game.showedLore = false;
                for (int i=0; i<NUM_LEVELS; i++) game.levelsUnlocked[i] = (i==0);
                SaveGame();
                InitLore(); 
                ChangeState(STATE_LORE); 
                break;
            case 2: CloseWindow(); exit(0); break;
        }
    }
}

void DrawMenu(void) {
    ClearBackground((Color){4,6,14,255});
    if (game.tex.menuBgTex.id) {
        DrawTexturePro(game.tex.menuBgTex,
            (Rectangle){0,0,(float)game.tex.menuBgTex.width,(float)game.tex.menuBgTex.height},
            (Rectangle){0,0,SCREEN_WIDTH,SCREEN_HEIGHT}, (Vector2){0,0}, 0, WHITE);
        DrawRectangle(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,(Color){0,0,0,130});
    } else {
        bgScroll += GetFrameTime() * 18;
        for (int i=0;i<50;i++) {
            float x=(float)((i*79+(int)bgScroll)%SCREEN_WIDTH);
            float y=(float)((i*113+(int)(bgScroll*0.4f))%SCREEN_HEIGHT);
            DrawCircle((int)x,(int)y,1.5f,(Color){30,45,80,80});
        }
    }

    /* Decorative vertical bars */
    DrawRectangle(80,0,2,SCREEN_HEIGHT,(Color){80,140,220,18});
    DrawRectangle(SCREEN_WIDTH-82,0,2,SCREEN_HEIGHT,(Color){80,140,220,18});

    /* Title */
    {
        int fs=82;
        const char *title="SHADOW HEIST";
        int tw=MeasureText(title,fs), tx=SCREEN_WIDTH/2-tw/2, ty=90;
        DrawRectangle(tx-20,ty-10,tw+40,fs+20,(Color){255,200,40,10});
        DrawText(title, tx+4, ty+4, fs, (Color){0,0,0,180});
        DrawText(title, tx+2, ty+2, fs, (Color){140,80,0,140});
        DrawText(title, tx, ty, fs, (Color){255,215,55,255});
        for (int sy=ty;sy<ty+fs;sy+=4)
            DrawRectangle(tx,sy,tw,1,(Color){0,0,0,22});
    }
    {
        const char *sub="The Art of the Perfect Heist";
        DrawText(sub, SCREEN_WIDTH/2-MeasureText(sub,20)/2, 200, 20, (Color){180,190,210,200});
    }
    {
        int cx=SCREEN_WIDTH/2;
        DrawLine(cx-120,238,cx-10,238,(Color){255,215,55,90});
        DrawLine(cx+10,238,cx+120,238,(Color){255,215,55,90});
        DrawText("*",cx-6,230,18,(Color){255,215,55,110});
    }

    /* Menu items */
    bool hasSave = false;
    for (int i=1; i<NUM_LEVELS; i++) if (game.levelsUnlocked[i]) hasSave=true;
    const char *items[]={hasSave ? "CONTINUE" : "START GAME", "NEW GAME", "QUIT"};
    for (int i=0;i<3;i++) {
        int y=300+i*78;
        bool sel=(i==menuSel);
        int fs=sel?34:28;
        Color base=sel?(Color){255,220,60,255}:(Color){190,195,215,200};
        if (sel) {
            int tw=MeasureText(items[i],fs);
            float pulse=sinf(menuAnim*3)*0.1f+0.9f;
            DrawRectangle(SCREEN_WIDTH/2-tw/2-36,y-8,tw+72,fs+16,(Color){255,220,60,(unsigned char)(35*pulse)});
            DrawRectangleLinesEx((Rectangle){(float)(SCREEN_WIDTH/2-tw/2-36),(float)(y-8),(float)(tw+72),(float)(fs+16)},1.5f,(Color){255,220,60,(unsigned char)(120*pulse)});
            DrawText(">",SCREEN_WIDTH/2-tw/2-28,y,fs,(Color){255,220,60,255});
            DrawText("<",SCREEN_WIDTH/2+tw/2+14,y,fs,(Color){255,220,60,255});
        }
        DrawTextShadow(items[i], SCREEN_WIDTH/2-MeasureText(items[i],fs)/2, y, fs, base);
    }
    DrawTextCentered("W/S  Navigate     ENTER  Select", SCREEN_HEIGHT-38, 14, (Color){90,100,125,150});
    DrawText("v0.2", SCREEN_WIDTH-52, SCREEN_HEIGHT-20, 12, (Color){55,60,70,150});
}

/* -- Level Select -- */
static int lvlSel = 0;
static float lvlAnim = 0;

static const Color lvlColors[] = {
    {160,100,50,255},{80,130,70,255},{60,100,180,255},{50,180,180,255},{180,60,200,255}
};

static void DrawLevelIcon(int lvl, int cx, int cy, int sz, float alpha) {
    Color col=lvlColors[lvl]; col.a=(unsigned char)(255*alpha);
    Color dark={(unsigned char)(col.r/3),(unsigned char)(col.g/3),(unsigned char)(col.b/3),col.a};
    switch(lvl) {
        case 0:
            DrawRectangle(cx-sz/3,cy,sz*2/3,sz/2,dark);
            { Vector2 pts[3]={{(float)(cx-sz/2-2),(float)cy},{(float)(cx+sz/2+2),(float)cy},{(float)cx,(float)(cy-sz/2)}};
              DrawTriangle(pts[2],pts[1],pts[0],col); }
            DrawRectangle(cx-sz/8,cy+sz/4,sz/4,sz/4,dark);
            break;
        case 1:
            for (int h=0;h<2;h++){
                int ox=(h==0)?-sz/4:sz/4;
                DrawRectangle(cx+ox-sz/6,cy+sz/8,sz/3,sz/3,dark);
                Vector2 rp[3]={{(float)(cx+ox-sz/4),(float)(cy+sz/8)},{(float)(cx+ox+sz/4),(float)(cy+sz/8)},{(float)(cx+ox),(float)(cy-sz/4)}};
                DrawTriangle(rp[2],rp[1],rp[0],col);
            }
            break;
        case 2:
            DrawRectangle(cx-sz/4,cy-sz/2,sz/2,sz,col);
            DrawRectangle(cx-sz/4+3,cy-sz/2+3,sz/2-6,sz-6,dark);
            for (int wy=cy-sz/2+6;wy<cy+sz/2-10;wy+=8)
                for (int wx=cx-sz/4+5;wx<cx+sz/4-6;wx+=8)
                    DrawRectangle(wx,wy,4,5,(Color){255,240,160,130});
            break;
        case 3:
            DrawRectangle(cx-sz/8,cy-sz/2,sz/4,sz/3,col);
            DrawRectangle(cx-sz/8-2,cy-sz/2,sz/4+4,4,col);
            { Vector2 fp[4]={{(float)(cx-sz/3),(float)(cy+sz/2)},{(float)(cx+sz/3),(float)(cy+sz/2)},{(float)(cx+sz/8),(float)(cy-sz/6)},{(float)(cx-sz/8),(float)(cy-sz/6)}};
              DrawTriangleStrip(fp,4,col); }
            DrawEllipse(cx,cy+sz/4,sz/5,sz/8,(Color){255,255,100,(unsigned char)(150*alpha)});
            break;
        case 4:
            DrawRectangle(cx-sz/3,cy-sz/2,sz*2/3,sz,col);
            DrawRectangle(cx-sz/3+3,cy-sz/2+3,sz*2/3-6,sz-6,dark);
            DrawCircle(cx,cy,sz/3,col);
            DrawCircle(cx,cy,sz/3-4,dark);
            for (int sp=0;sp<8;sp++){
                float a=(float)sp*3.14159f/4.0f;
                DrawLine(cx+(int)(cosf(a)*6),cy+(int)(sinf(a)*6),cx+(int)(cosf(a)*(sz/3-5)),cy+(int)(sinf(a)*(sz/3-5)),col);
            }
            break;
    }
}

void UpdateLevelSelect(void) {
    lvlAnim += GetFrameTime();
    if (IsKeyPressed(KEY_LEFT)||IsKeyPressed(KEY_A)){lvlSel--;if(lvlSel<0)lvlSel=NUM_LEVELS-1;}
    if (IsKeyPressed(KEY_RIGHT)||IsKeyPressed(KEY_D)){lvlSel++;if(lvlSel>=NUM_LEVELS)lvlSel=0;}
    
    bool clickedStart = false;
    Vector2 mpos = GetMousePosition();
    
    /* Thumbnail row bounds */
    int tw=100,th=68,gap=16,totalW=NUM_LEVELS*(tw+gap)-gap;
    int startX=SCREEN_WIDTH/2-totalW/2,rowY=SCREEN_HEIGHT-th-44;
    for (int i=0;i<NUM_LEVELS;i++) {
        int bx=startX+i*(tw+gap);
        Rectangle bounds = {bx, rowY, tw, th};
        if (CheckCollisionPointRec(mpos, bounds)) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) lvlSel = i;
        }
    }

    /* Start Button bounds */
    if (game.levelsUnlocked[lvlSel]) {
        int cw=560,ch=360,cx=SCREEN_WIDTH/2-cw/2,cy=86;
        int bw=160,bh=40,bbx=cx+260+(cw-260)/2-80,bby=cy+ch-58;
        Rectangle btn = {bbx, bby, bw, bh};
        if (CheckCollisionPointRec(mpos, btn)) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) clickedStart = true;
        }
    }

    if (IsKeyPressed(KEY_ESCAPE)){ChangeState(STATE_MENU);return;}
    if ((clickedStart || IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE))&&game.levelsUnlocked[lvlSel]) {
        LoadLevel(lvlSel); InitSetupPhase();
        ChangeState(game.level.setupCount>0?STATE_SETUP:STATE_HEIST);
    }
}

void DrawLevelSelect(void) {
    ClearBackground((Color){6,10,22,255});
    if (game.tex.levelSelectBgTex.id) {
        DrawTexturePro(game.tex.levelSelectBgTex,
            (Rectangle){0,0,(float)game.tex.levelSelectBgTex.width,(float)game.tex.levelSelectBgTex.height},
            (Rectangle){0,0,SCREEN_WIDTH,SCREEN_HEIGHT},(Vector2){0,0},0,WHITE);
        DrawRectangle(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,(Color){0,0,0,160});
    }

    /* Header */
    {
        const char *ttl="CHOOSE YOUR HEIST";
        int tw=MeasureText(ttl,36);
        DrawRectangle(0,0,SCREEN_WIDTH,68,(Color){0,0,0,100});
        DrawText(ttl,SCREEN_WIDTH/2-tw/2+2,20,36,(Color){0,0,0,150});
        DrawText(ttl,SCREEN_WIDTH/2-tw/2,18,36,(Color){255,215,55,255});
        DrawLine(0,68,SCREEN_WIDTH,68,(Color){255,215,55,50});
    }

    /* Main card */
    {
        int cw=560,ch=360,cx=SCREEN_WIDTH/2-cw/2,cy=86;
        Color col=lvlColors[lvlSel];
        float pulse=sinf(lvlAnim*2.5f)*0.15f+0.85f;
        DrawRectangle(cx-4,cy-4,cw+8,ch+8,(Color){col.r,col.g,col.b,(unsigned char)(50*pulse)});
        DrawRectangle(cx,cy,cw,ch,(Color){10,14,30,240});
        DrawRectangleLinesEx((Rectangle){(float)cx,(float)cy,(float)cw,(float)ch},2.5f,(Color){col.r,col.g,col.b,200});
        DrawRectangle(cx,cy,260,ch,(Color){col.r/7,col.g/7,col.b/7,255});
        DrawLine(cx+260,cy,cx+260,cy+ch,(Color){col.r,col.g,col.b,100});
        DrawLevelIcon(lvlSel,cx+130,cy+ch/2,100,1.0f);
        char numBuf[4]; snprintf(numBuf,4,"%d",lvlSel+1);
        DrawText(numBuf,cx+130-MeasureText(numBuf,64)/2,cy+10,64,(Color){col.r,col.g,col.b,55});

        if (!game.levelsUnlocked[lvlSel]) {
            DrawRectangle(cx,cy,cw,ch,(Color){0,0,0,160});
            DrawRectangle(SCREEN_WIDTH/2-14,cy+ch/2-30,28,22,(Color){150,140,120,255});
            DrawRectangleLinesEx((Rectangle){(float)(SCREEN_WIDTH/2-16),(float)(cy+ch/2-35),32,18},3,(Color){150,140,120,255});
            const char *lk="LOCKED";
            DrawText(lk,SCREEN_WIDTH/2-MeasureText(lk,28)/2,cy+ch/2+10,28,(Color){150,140,120,255});
            const char *prev="Complete previous level to unlock";
            DrawText(prev,SCREEN_WIDTH/2-MeasureText(prev,13)/2,cy+ch/2+50,13,(Color){100,100,110,200});
        } else {
            const char *names[]={"LEVEL 1 - THE TUTORIAL","LEVEL 2 - SUBURBAN JOB","LEVEL 3 - CORPORATE RAID","LEVEL 4 - LAB INFILTRATION","LEVEL 5 - INFINITY VAULT"};
            DrawText(names[lvlSel],cx+270+(cw-270)/2-MeasureText(names[lvlSel],20)/2,cy+22,20,WHITE);
            int starY=cy+54;
            for (int s=0;s<5;s++)
                DrawText("*",cx+278+s*22,starY,20,(s<=lvlSel)?(Color){255,210,40,255}:(Color){50,55,70,255});
            DrawLine(cx+270+8,cy+82,cx+cw-12,cy+82,(Color){col.r,col.g,col.b,70});
            const char *descs[]={"Learn the ropes: steal and stay hidden.","Suburban home with locked rooms.","Office building: cameras and laser grids.","Research lab: teleporters and dark zones.","7 guards, 5 cams, 6 lasers. No mercy."};
            DrawTextEx(GetFontDefault(),descs[lvlSel],(Vector2){(float)(cx+276),(float)(cy+94)},15,1,(Color){185,195,215,255});
            int guards[]={1,2,3,4,7};
            char gbuf[32]; snprintf(gbuf,32,"Guards:  %d",guards[lvlSel]);
            DrawText(gbuf,cx+278,cy+136,15,(Color){240,100,80,255});
            int targets[]={80,200,380,550,950}; /* match actual level targetLoot values */
            char tbuf[32]; snprintf(tbuf,32,"Target:  $%d",targets[lvlSel]);
            DrawText(tbuf,cx+278,cy+158,15,(Color){80,220,100,255});
            const char *feat[]={"Doors  |  Tutorial NPC","Locked Doors  |  Lockpick","Cameras  |  Laser Grids","Teleporters  |  Dark Zones","All Mechanics  |  Final Vault"};
            char fbuf[64]; snprintf(fbuf,64,"Special: %s",feat[lvlSel]);
            DrawTextEx(GetFontDefault(),fbuf,(Vector2){(float)(cx+278),(float)(cy+182)},14,1,(Color){180,210,255,200});
            DrawText("Complete Setup missions for tools!",cx+278,cy+214,13,(Color){220,200,100,180});
            float p2=sinf(lvlAnim*3)*0.2f+0.8f;
            int bw=160,bh=40,bbx=cx+260+(cw-260)/2-80,bby=cy+ch-58;
            DrawRectangle(bbx,bby,bw,bh,(Color){col.r,col.g,col.b,(unsigned char)(220*p2)});
            DrawRectangleLinesEx((Rectangle){(float)bbx,(float)bby,(float)bw,(float)bh},2,(Color){255,255,255,(unsigned char)(100*p2)});
            const char *go="ENTER to HEIST";
            DrawText(go,bbx+bw/2-MeasureText(go,16)/2,bby+12,16,(Color){255,255,255,(unsigned char)(240*p2)});
        }
    }

    /* Thumbnail row */
    {
        int tw=100,th=68,gap=16,totalW=NUM_LEVELS*(tw+gap)-gap;
        int startX=SCREEN_WIDTH/2-totalW/2,rowY=SCREEN_HEIGHT-th-44;
        for (int i=0;i<NUM_LEVELS;i++) {
            int bx=startX+i*(tw+gap);
            bool sel=(i==lvlSel),unlk=game.levelsUnlocked[i];
            Color col=lvlColors[i];
            DrawRectangle(bx,rowY,tw,th,sel?(Color){col.r/4,col.g/4,col.b/4,230}:(Color){8,10,20,200});
            DrawRectangleLinesEx((Rectangle){(float)bx,(float)rowY,(float)tw,(float)th},sel?2.5f:1.5f,sel?(Color){col.r,col.g,col.b,255}:(Color){40,48,75,255});
            if (!unlk) DrawText("LOCK",bx+tw/2-MeasureText("LOCK",11)/2,rowY+th/2-8,11,(Color){100,100,110,200});
            else DrawLevelIcon(i,bx+tw/2,rowY+th/2-4,36,1.0f);
            char nb[4]; snprintf(nb,4,"%d",i+1);
            DrawText(nb,bx+4,rowY+th-16,12,sel?(Color){col.r,col.g,col.b,255}:(Color){100,105,120,200});
            if (sel) DrawRectangle(bx,rowY+th+2,tw,3,(Color){col.r,col.g,col.b,255});
        }
    }
    DrawTextCentered("A/D to browse  |  ENTER to start  |  ESC to back",SCREEN_HEIGHT-18,13,(Color){90,100,120,150});
}

/* -- Pause -- */
void UpdatePause(void) {
    if (IsKeyPressed(KEY_ESCAPE)) ChangeState(STATE_HEIST);
    if (IsKeyPressed(KEY_R)) { ResetLevel(); ChangeState(STATE_HEIST); }
    if (IsKeyPressed(KEY_M)) ChangeState(STATE_MENU);
}
