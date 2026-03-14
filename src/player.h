#ifndef PLAYER_H
#define PLAYER_H
#include "game.h"

void InitPlayer(void);
void UpdatePlayer(void);
void DrawPlayer(void);
void PlayerAddItem(ItemType item);
bool PlayerHasItem(ItemType item);
void PlayerUseItem(int slot);

#endif
