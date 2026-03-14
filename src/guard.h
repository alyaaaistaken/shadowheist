#ifndef GUARD_H
#define GUARD_H
#include "game.h"

void UpdateGuards(void);
void DrawGuards(void);
bool IsPlayerDetected(void);
void AlertNearbyGuards(Vector2 pos, float radius);

#endif
