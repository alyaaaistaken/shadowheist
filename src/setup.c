#include "setup.h"
#include "minigames.h"
#include "player.h"
#include "utils.h"

static int setupCursor = 0;

void InitSetupPhase(void) {
    setupCursor = 0;
    /* reset completion states for setups */
    for (int i = 0; i < game.level.setupCount; i++)
        game.level.setups[i].completed = false;
}

void UpdateSetup(void) {
    int count = game.level.setupCount;
    if (count == 0) { ChangeState(STATE_HEIST); return; }

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) setupCursor--;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) setupCursor++;
    /* extra slot for SKIP and START */
    int maxSlots = count + 2;
    if (setupCursor < 0) setupCursor = maxSlots - 1;
    if (setupCursor >= maxSlots) setupCursor = 0;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        if (setupCursor < count) {
            SetupMission *sm = &game.level.setups[setupCursor];
            if (!sm->completed) {
                game.currentSetupIdx = setupCursor;
                switch (sm->minigameType) {
                    case 0: InitMaze();     ChangeState(STATE_MINIGAME_MAZE); break;
                    case 1: InitLockpick();  ChangeState(STATE_MINIGAME_LOCKPICK); break;
                    case 2: InitHack();      ChangeState(STATE_MINIGAME_HACK); break;
                }
            }
        } else if (setupCursor == count) {
            /* START HEIST */
            /* Apply rewards from completed setups */
            for (int i = 0; i < count; i++) {
                if (game.level.setups[i].completed) {
                    PlayerAddItem(game.level.setups[i].reward);
                }
            }
            ChangeState(STATE_HEIST);
        } else {
            /* SKIP — go straight to heist without any setup rewards */
            ChangeState(STATE_HEIST);
        }
    }

    if (IsKeyPressed(KEY_ESCAPE)) ChangeState(STATE_LEVEL_SELECT);
}

void DrawSetupScreen(void) {
    ClearBackground((Color){10, 14, 25, 255});
    DrawTextCentered("HEIST PREPARATION", 40, 32, (Color){220,200,80,255});
    DrawTextCentered("Complete setups to earn tools for the heist", 80, 14, (Color){140,140,160,200});

    int count = game.level.setupCount;
    int startY = 140;

    for (int i = 0; i < count; i++) {
        SetupMission *sm = &game.level.setups[i];
        int y = startY + i * 80;
        bool selected = (i == setupCursor);

        Color bgC = selected ? (Color){35,40,60,255} : (Color){20,22,35,255};
        DrawRectangle(SCREEN_WIDTH/2-250, y, 500, 65, bgC);
        if (selected)
            DrawRectangleLinesEx((Rectangle){SCREEN_WIDTH/2.0f-250,(float)y,500,65}, 2,
                                (Color){220,200,80,255});

        /* mission name */
        Color nameC = sm->completed ? GREEN : (selected ? WHITE : (Color){180,180,200,200});
        DrawText(sm->name, SCREEN_WIDTH/2-230, y+8, 18, nameC);
        DrawText(sm->description, SCREEN_WIDTH/2-230, y+30, 12, (Color){140,140,160,200});

        /* reward label */
        const char *rewardName = "???";
        switch (sm->reward) {
            case ITEM_KEY: rewardName = "KEY"; break;
            case ITEM_LOCKPICK: rewardName = "LOCKPICK"; break;
            case ITEM_INVISIBILITY: rewardName = "INVISIBILITY"; break;
            case ITEM_HACK_DEVICE: rewardName = "HACK DEVICE"; break;
            case ITEM_DISTRACTION: rewardName = "DISTRACTIONS"; break;
            default: break;
        }
        DrawText(TextFormat("Reward: %s", rewardName), SCREEN_WIDTH/2+100, y+8, 12,
                 (Color){100,200,255,200});

        if (sm->completed) {
            DrawText("COMPLETE", SCREEN_WIDTH/2+100, y+30, 14, GREEN);
        }
    }

    /* START HEIST button */
    int btnY = startY + count * 80 + 30;
    int btnW = 300;
    int btnH = 60;
    bool selStart = (setupCursor == count);
    DrawRectangle(SCREEN_WIDTH/2 - btnW/2, btnY, btnW, btnH,
                  selStart ? (Color){40,80,40,255} : (Color){25,45,25,255});
    if (selStart) DrawRectangleLinesEx((Rectangle){SCREEN_WIDTH/2.0f - btnW/2.0f, (float)btnY, (float)btnW, (float)btnH}, 2, GREEN);
    DrawTextCentered("START HEIST", btnY + 18, 24, selStart ? GREEN : (Color){100,180,100,200});

    /* SKIP button */
    int skipY = btnY + btnH + 15;
    bool selSkip = (setupCursor == count + 1);
    DrawRectangle(SCREEN_WIDTH/2 - btnW/2, skipY, btnW, btnH,
                  selSkip ? (Color){60,40,40,255} : (Color){35,25,25,255});
    if (selSkip) DrawRectangleLinesEx((Rectangle){SCREEN_WIDTH/2.0f - btnW/2.0f, (float)skipY, (float)btnW, (float)btnH}, 2,
                                      (Color){200,100,100,255});
    DrawTextCentered("SKIP (Hard Mode)", skipY + 18, 22,
                     selSkip ? (Color){255,120,120,255} : (Color){150,100,100,200});

    DrawTextCentered("W/S navigate | ENTER select | ESC back", SCREEN_HEIGHT-30, 12,
                     (Color){80,80,100,150});
}
