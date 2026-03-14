#include "game_camera.h"
#include "guard.h"

void InitCamera(void) {
    game.cam.target = game.player.pos;
    game.cam.offset = (Vector2){ SCREEN_WIDTH/2.0f, SCREEN_HEIGHT/2.0f };
    game.cam.rotation = 0;
    game.cam.zoom = 1.0f;
}

void UpdateGameCamera(void) {
    /* smooth follow */
    float lerpSpeed = 5.0f * game.deltaTime;
    game.cam.target.x += (game.player.pos.x - game.cam.target.x) * lerpSpeed;
    game.cam.target.y += (game.player.pos.y - game.cam.target.y) * lerpSpeed;

    /* clamp to map bounds */
    float halfW = SCREEN_WIDTH / (2.0f * game.cam.zoom);
    float halfH = SCREEN_HEIGHT / (2.0f * game.cam.zoom);
    float mapW = (float)(game.level.width * TILE_SIZE);
    float mapH = (float)(game.level.height * TILE_SIZE);

    if (game.cam.target.x < halfW) game.cam.target.x = halfW;
    if (game.cam.target.y < halfH) game.cam.target.y = halfH;
    if (game.cam.target.x > mapW - halfW) game.cam.target.x = mapW - halfW;
    if (game.cam.target.y > mapH - halfH) game.cam.target.y = mapH - halfH;

    /* camera shake when detected */
    if (IsPlayerDetected()) {
        float shake = 2.0f;
        game.cam.target.x += (float)(rand()%5 - 2) * shake * 0.3f;
        game.cam.target.y += (float)(rand()%5 - 2) * shake * 0.3f;
    }

    /* Floor coordinate to prevent fractional tearing on tile boundaries */
    game.cam.target.x = floorf(game.cam.target.x);
    game.cam.target.y = floorf(game.cam.target.y);
}
