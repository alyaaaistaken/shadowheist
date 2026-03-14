#include "game.h"

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Shadow Heist");
    InitAudioDevice();
    SetTargetFPS(60);
    SetExitKey(0); /* disable ESC auto-close so we can use it for pause */

    GameInit();
    LoadGameTextures();
    LoadGameAudio();

    while (!WindowShouldClose()) {
        GameUpdate();

        BeginDrawing();
        ClearBackground(BLACK);
        GameDraw();
        EndDrawing();
    }

    GameUnload();
    UnloadGameAudio();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
