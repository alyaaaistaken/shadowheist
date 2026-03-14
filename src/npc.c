#include "npc.h"
#include "utils.h"

void UpdateNPCs(void) { }

void CheckNPCInteraction(void) {
    Player *p = &game.player;
    for (int i = 0; i < game.level.npcCount; i++) {
        NPC *n = &game.level.npcs[i];
        if (!n->active) continue;
        float d = DistanceBetween(p->pos, n->pos);
        if (d < TILE_SIZE * 2.5f) {
            if (n->talking) {
                n->currentLine++;
                if (n->currentLine >= n->dialogCount) {
                    n->talking = false;
                    n->talked  = true;
                    n->currentLine = 0;
                }
            } else {
                n->talking = true;
                n->currentLine = 0;
                n->talked = false;
            }
        }
    }
}

void DrawNPCs(void) {
    for (int i = 0; i < game.level.npcCount; i++) {
        NPC *n = &game.level.npcs[i];
        if (!n->active) continue;
        float sz = 30.0f;
        DrawEllipse((int)n->pos.x,(int)(n->pos.y+sz/2+3),(int)(sz/2+5),4,(Color){0,0,0,55});
        Texture2D tex = game.tex.npcTex[n->spriteType < 3 ? n->spriteType : 0];
        if (tex.id != 0) {
            Rectangle src  = {0,0,(float)tex.width,(float)tex.height};
            Rectangle dest = {n->pos.x, n->pos.y, 44.0f, 44.0f};
            Vector2   orig = {22.0f, 22.0f};
            float rot = (n->facing==DIR_LEFT)?180.0f:(n->facing==DIR_UP)?270.0f:0.0f;
            DrawTexturePro(tex, src, dest, orig, rot, WHITE);
        } else {
            Color bc = (n->spriteType==0)?(Color){175,148,198,255}:
                       (n->spriteType==1)?(Color){200,200,220,255}:(Color){100,120,80,255};
            float x=n->pos.x-sz/2, y=n->pos.y-sz/2;
            DrawRectangleRounded((Rectangle){x+2,y+2,sz-4,sz-4},0.3f,6,bc);
            DrawCircle((int)(n->pos.x-5),(int)(n->pos.y-4),2,(Color){40,30,20,220});
            DrawCircle((int)(n->pos.x+5),(int)(n->pos.y-4),2,(Color){40,30,20,220});
            if (n->spriteType==0) DrawCircle((int)n->pos.x,(int)(y+4),9,(Color){225,220,215,255});
        }
        int nw = MeasureText(n->name, 10);
        DrawText(n->name,(int)(n->pos.x-nw/2),(int)(n->pos.y-sz/2-16),10,(Color){220,220,220,220});
        float dist = DistanceBetween(game.player.pos, n->pos);
        if (dist < TILE_SIZE * 2.0f && !n->talking) {
            float pulse = sinf(GetTime()*4)*0.15f+0.85f;
            int bw=62,bh=18,bx=(int)(n->pos.x-31),by=(int)(n->pos.y-sz/2-36);
            DrawRectangleRounded((Rectangle){(float)bx,(float)by,(float)bw,(float)bh},0.5f,6,(Color){0,0,0,(unsigned char)(180*pulse)});
            DrawRectangleRoundedLines((Rectangle){(float)bx,(float)by,(float)bw,(float)bh},0.5f,6,1.5f,(Color){100,200,255,(unsigned char)(220*pulse)});
            int hw=MeasureText("[E] Talk",11);
            DrawText("[E] Talk",(int)(n->pos.x-hw/2),by+3,11,(Color){200,230,255,(unsigned char)(230*pulse)});
        }
    }
}

void DrawNPCDialogScreen(void) {
    for (int i = 0; i < game.level.npcCount; i++) {
        NPC *n = &game.level.npcs[i];
        if (!n->active || !n->talking || n->currentLine >= n->dialogCount) continue;
        int bw=720,bh=110,bx=SCREEN_WIDTH/2-360,by=SCREEN_HEIGHT-bh-16;
        DrawRectangle(bx+4,by+4,bw,bh,(Color){0,0,0,120});
        DrawRectangle(bx,by,bw,bh,(Color){8,12,28,242});
        DrawRectangleLinesEx((Rectangle){(float)bx,(float)by,(float)bw,(float)bh},2.0f,(Color){80,140,220,220});
        DrawRectangleLinesEx((Rectangle){(float)(bx+3),(float)(by+3),(float)(bw-6),(float)(bh-6)},1.0f,(Color){40,70,140,100});
        int pw=82;
        DrawRectangle(bx,by,pw,bh,(Color){5,8,20,255});
        DrawLine(bx+pw,by,bx+pw,by+bh,(Color){80,140,220,220});
        Texture2D tex = game.tex.npcTex[n->spriteType < 3 ? n->spriteType : 0];
        if (tex.id != 0) {
            DrawTexturePro(tex,(Rectangle){0,0,(float)tex.width,(float)tex.height},
                           (Rectangle){(float)(bx+7),(float)(by+7),68.0f,94.0f},(Vector2){0,0},0,WHITE);
        } else {
            Color nc=(n->spriteType==0)?(Color){175,148,198,255}:(n->spriteType==1)?(Color){200,200,220,255}:(Color){100,120,80,255};
            DrawRectangle(bx+12,by+16,58,76,nc);
        }
        DrawText(n->name, bx+pw+14, by+10, 18, (Color){100,195,255,255});
        DrawLine(bx+pw+10, by+32, bx+bw-10, by+32, (Color){50,90,160,200});
        DrawTextEx(GetFontDefault(),n->dialog[n->currentLine],
                   (Vector2){(float)(bx+pw+14),(float)(by+40)},16,1,(Color){232,238,250,255});
        DrawText(TextFormat("%d/%d",n->currentLine+1,n->dialogCount),bx+pw+14,by+bh-20,12,(Color){90,115,155,200});
        float pulse2=sinf(GetTime()*3)*0.2f+0.8f;
        int hw2=MeasureText("[E] Continue",12);
        DrawText("[E] Continue",bx+bw-hw2-14,by+bh-20,12,(Color){150,185,225,(unsigned char)(200*pulse2)});
    }
}
