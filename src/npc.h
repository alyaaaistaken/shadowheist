#ifndef NPC_H
#define NPC_H
#include "game.h"

void UpdateNPCs(void);
void DrawNPCs(void);
void CheckNPCInteraction(void);
void DrawNPCDialogScreen(void);   /* call outside BeginMode2D */

#endif
