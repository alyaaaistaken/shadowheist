#include "hud.h"
#include "utils.h"
#include "npc.h"

void UpdateHUD(void) { }

void DrawHUD(void) {
    Player *p = &game.player;
    int margin = 14;

    /* Detection meter (top-left) */
    {
        int bw=200,bh=22,bx=margin,by=margin;
        DrawRectangle(bx+2,by+2,bw+2,bh+2,(Color){0,0,0,100});
        DrawRectangle(bx,by,bw,bh,(Color){10,12,22,210});
        Color mc;
        if (p->detectionLevel < 40)      mc=(Color){50,200,70,255};
        else if (p->detectionLevel < 70) mc=(Color){230,190,40,255};
        else                              mc=(Color){230,55,45,255};
        int fillW=(int)(bw*p->detectionLevel/100.0f);
        DrawRectangle(bx,by,fillW,bh,mc);
        if (fillW>0) DrawLine(bx+fillW-1,by,bx+fillW-1,by+bh,(Color){255,255,255,80});
        DrawRectangleLinesEx((Rectangle){(float)bx,(float)by,(float)bw,(float)bh},1.5f,(Color){80,90,120,180});
        DrawText("DETECTION",bx+8,by+4,13,(Color){255,255,255,200});
        if (p->detectionLevel >= 100) {
            float f=sinf(GetTime()*8)*0.5f+0.5f;
            DrawRectangle(bx,by,bw,bh,(Color){220,30,30,(unsigned char)(80*f)});
            DrawTextCentered("! DETECTED !",by+3,14,(Color){255,200,200,255});
        }
    }

    /* Loot bag fill (top-right) */
    {
        int pct = (p->targetLoot > 0) ? (int)(p->totalLoot * 100 / p->targetLoot) : 0;
        if (pct > 100) pct = 100;
        bool goal = (pct >= 100);

        int bw = 140, bh = 26;
        int bx = SCREEN_WIDTH - bw - margin - 8;
        int by = margin;

        /* Background */
        DrawRectangle(bx-4, by-4, bw+8+56, bh+8, (Color){8,10,22,220});
        DrawRectangleLinesEx((Rectangle){(float)(bx-4),(float)(by-4),(float)(bw+8+56),(float)(bh+8)}, 1.5f,
                             goal?(Color){60,220,80,220}:(Color){80,90,120,180});

        /* Bar fill */
        Color fillC = goal ? (Color){60,220,80,255} : (pct>60?(Color){230,215,55,255}:(Color){220,120,40,255});
        DrawRectangle(bx, by, bw, bh, (Color){15,18,32,255});
        DrawRectangle(bx, by, (int)(bw*(float)pct/100.0f), bh, fillC);
        if (!goal) DrawLine(bx+(int)(bw*(float)pct/100.0f)-1, by,
                            bx+(int)(bw*(float)pct/100.0f)-1, by+bh, (Color){255,255,255,80});
        DrawRectangleLinesEx((Rectangle){(float)bx,(float)by,(float)bw,(float)bh},1,(Color){80,90,120,120});

        /* Percentage text centered in bar */
        char pctBuf[16]; snprintf(pctBuf,sizeof(pctBuf),"%d%%",pct);
        DrawText("LOOT", bx+4, by+6, 13, (Color){180,185,200,200});
        DrawText(pctBuf, bx+bw-MeasureText(pctBuf,14)-4, by+6, 14, WHITE);

        /* Bag icon to the right */
        int bix = bx + bw + 8, biy = by - 1;
        /* bag body */
        DrawRectangleRounded((Rectangle){(float)bix,(float)(biy+6),40,22}, 0.3f, 4, (Color){100,80,50,255});
        /* bag fill */
        float fillH = 22.0f * pct / 100.0f;
        DrawRectangle(bix+2, (int)(biy+6+22-fillH), 36, (int)fillH, fillC);
        DrawRectangleLinesEx((Rectangle){(float)bix,(float)(biy+6),40,22},1.5f,(Color){140,110,70,255});
        /* bag neck */
        DrawRectangle(bix+14, biy+2, 12, 6, (Color){120,95,60,255});
        /* bag knot */
        DrawCircle(bix+20, biy+1, 3, (Color){150,110,60,255});
        if (goal) {
            float f = sinf(GetTime()*6)*0.5f+0.5f;
            DrawText("FULL!", bix+2, biy-14, 12, (Color){60,220,80,(unsigned char)(200+55*f)});
        }
    }

    /* Steal progress */
    if (p->isStealing) {
        int bw=160,bh=14,bx=SCREEN_WIDTH/2-bw/2,by=SCREEN_HEIGHT-120;
        DrawRectangle(bx-2,by-2,bw+4,bh+4,(Color){0,0,0,180});
        DrawRectangle(bx,by,bw,bh,(Color){15,18,30,255});
        DrawRectangle(bx,by,(int)(bw*p->stealProgress/100.0f),bh,(Color){80,210,100,255});
        DrawRectangleLinesEx((Rectangle){(float)bx,(float)by,(float)bw,(float)bh},1.5f,(Color){120,230,140,200});
        DrawTextCentered("STEALING...",by-18,14,(Color){140,240,160,230});
    }

    /* Inventory bar (bottom centre) */
    {
        int slots=6,sz=44,gap=5,totalW=slots*(sz+gap)-gap;
        int startX=SCREEN_WIDTH/2-totalW/2,startY=SCREEN_HEIGHT-sz-margin;
        DrawRectangle(startX-8,startY-6,totalW+16,sz+12,(Color){8,10,22,200});
        DrawRectangleLinesEx((Rectangle){(float)(startX-8),(float)(startY-6),(float)(totalW+16),(float)(sz+12)},1.5f,(Color){50,60,90,180});
        for (int i=0;i<slots;i++) {
            int sx=startX+i*(sz+gap);
            bool has=(i<p->inventoryCount);
            DrawRectangle(sx,startY,sz,sz,has?(Color){18,22,42,255}:(Color){10,12,24,255});
            DrawRectangleLinesEx((Rectangle){(float)sx,(float)startY,(float)sz,(float)sz},1.5f,(Color){55,65,100,200});
            if (i<4) DrawText(TextFormat("%d",i+1),sx+2,startY+2,10,(Color){120,125,150,180});
            if (has) {
                Color ic; const char *lbl="";
                switch(p->inventory[i]) {
                    case ITEM_KEY:          ic=(Color){240,200,40,255};  lbl="KEY";  break;
                    case ITEM_LOCKPICK:     ic=(Color){180,180,195,255}; lbl="PICK"; break;
                    case ITEM_INVISIBILITY: ic=(Color){100,160,255,255}; lbl="INV";  break;
                    case ITEM_HACK_DEVICE:  ic=(Color){80,220,130,255};  lbl="HACK"; break;
                    case ITEM_DISTRACTION:  ic=(Color){220,180,55,255};  lbl="COIN"; break;
                    default:                ic=GRAY; lbl="?"; break;
                }
                DrawRectangle(sx+5,startY+16,sz-10,sz-20,ic);
                DrawRectangleLinesEx((Rectangle){(float)(sx+5),(float)(startY+16),(float)(sz-10),(float)(sz-20)},1,(Color){255,255,255,50});
                DrawText(lbl,sx+sz/2-MeasureText(lbl,9)/2,startY+sz/2+4,9,WHITE);
            }
        }
        if (p->distractions>0) {
            char qb[32]; snprintf(qb,32,"[Q] x%d",p->distractions);
            DrawText(qb,startX,startY-20,13,(Color){220,185,55,200});
        }
    }

    /* Objective nudge */
    if (p->totalLoot>=p->targetLoot && !p->reachedExit) {
        float pulse=sinf(GetTime()*3.0f)*0.25f+0.75f;
        DrawRectangle(SCREEN_WIDTH/2-160,SCREEN_HEIGHT-156,320,28,(Color){0,0,0,(unsigned char)(140*pulse)});
        DrawTextCentered(">> Head to the EXIT! >>",SCREEN_HEIGHT-152,18,(Color){50,220,80,(unsigned char)(200*pulse)});
    }

    /* Level name top centre */
    {
        int tw=MeasureText(game.level.levelName,14);
        DrawRectangle(SCREEN_WIDTH/2-tw/2-8,8,tw+16,24,(Color){0,0,0,130});
        DrawRectangleLinesEx((Rectangle){(float)(SCREEN_WIDTH/2-tw/2-8),8,(float)(tw+16),24},1,(Color){60,70,100,120});
        DrawTextCentered(game.level.levelName,11,14,(Color){180,200,220,200});
    }

    /* Timer */
    { int m=(int)game.gameTimer/60,s=(int)game.gameTimer%60;
      DrawText(TextFormat("%02d:%02d",m,s),margin,40,15,(Color){160,165,185,170}); }

    /* Invisibility bar */
    if (p->isInvisible) {
        int bw=100,bx2=SCREEN_WIDTH/2-50,by2=46;
        DrawRectangle(bx2,by2,bw,8,(Color){10,12,28,200});
        DrawRectangle(bx2,by2,(int)(bw*p->invisTimer/5.0f),8,(Color){80,140,255,200});
        DrawRectangleLinesEx((Rectangle){(float)bx2,(float)by2,(float)bw,8},1,(Color){100,160,255,180});
        DrawTextCentered("INVISIBLE",by2-14,12,(Color){120,180,255,200});
    }

    /* Popup notification (item used, etc.) */
    if (game.popupTimer > 0) {
        float alpha = (game.popupTimer > 0.5f) ? 1.0f : (game.popupTimer / 0.5f);
        float slideY = (game.popupTimer > 2.0f) ? 0.0f : (1.0f - game.popupTimer/2.0f) * -8.0f;
        int tw2 = MeasureText(game.popupText, 22);
        int px3 = (SCREEN_WIDTH - tw2) / 2;
        int py3 = (int)(SCREEN_HEIGHT / 2 - 60 + slideY);
        /* shadow */
        DrawRectangle(px3-20+2, py3-10+2, tw2+40, 44, (Color){0,0,0,(unsigned char)(120*alpha)});
        /* backing */
        DrawRectangleRounded((Rectangle){(float)(px3-20),(float)(py3-10),(float)(tw2+40),44}, 0.4f, 6,
                             (Color){15,18,32,(unsigned char)(220*alpha)});
        /* color accent border */
        DrawRectangleLinesEx((Rectangle){(float)(px3-20),(float)(py3-10),(float)(tw2+40),44}, 2,
                             (Color){game.popupColor.r, game.popupColor.g, game.popupColor.b, (unsigned char)(255*alpha)});
        /* text */
        DrawText(game.popupText, px3, py3+6, 22,
                 (Color){game.popupColor.r, game.popupColor.g, game.popupColor.b, (unsigned char)(255*alpha)});
    }

    /* Debug */
    if (game.debugMode) {
        DrawText(TextFormat("Pos:%.0f,%.0f",game.player.pos.x,game.player.pos.y),margin,60,12,LIME);
        DrawFPS(SCREEN_WIDTH-80,SCREEN_HEIGHT-24);
    }
}

void DrawPauseOverlay(void) {
    DrawRectangle(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,(Color){0,0,0,160});
    int pw=400,ph=200,px2=SCREEN_WIDTH/2-pw/2,py2=SCREEN_HEIGHT/2-ph/2;
    DrawRectangle(px2,py2,pw,ph,(Color){8,12,28,240});
    DrawRectangleLinesEx((Rectangle){(float)px2,(float)py2,(float)pw,(float)ph},2,(Color){80,100,160,220});
    DrawTextCentered("PAUSED",py2+26,44,WHITE);
    DrawLine(px2+20,py2+78,px2+pw-20,py2+78,(Color){60,70,110,200});
    DrawTextCentered("[ESC] Resume",py2+96,18,(Color){200,205,225,220});
    DrawTextCentered("[R]   Restart Level",py2+120,18,(Color){200,205,225,220});
    DrawTextCentered("[M]   Main Menu",py2+144,18,(Color){200,205,225,220});
}
