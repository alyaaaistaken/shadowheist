#ifndef OBJECTS_H
#define OBJECTS_H
#include "game.h"

void UpdateObjects(void);
void DrawObjects(void);
void CheckPlayerLootInteraction(void);
void CheckPlayerDoorInteraction(void);
void CheckPlayerTeleporter(void);
void CheckLaserCollision(void);

#endif
