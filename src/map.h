#ifndef MAP_H
#define MAP_H
#include "game.h"

void DrawMap(void);
int  GetTileAt(int tx, int ty);
void SetTileAt(int tx, int ty, int val);
void OpenDoorAt(int tx, int ty);
void UpdateFOV(void);   /* BFS flood-fill from player — call every heist frame */
void ResetFOG(void);    /* clear fog + fovVisible on level load                */

#endif
