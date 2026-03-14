#ifndef UTILS_H
#define UTILS_H

#include "game.h"

/* Tile collision helpers */
bool IsTileSolid(int tileType);
bool IsPositionBlocked(float x, float y);
bool CanPlayerPass(float x, float y, float hw, float hh);

/* Geometry */
float AngleBetween(Vector2 a, Vector2 b);
float DistanceBetween(Vector2 a, Vector2 b);
bool PointInTriangle(Vector2 p, Vector2 a, Vector2 b, Vector2 c);

/* Raycasting – returns true if line of sight is clear */
bool LineOfSight(Vector2 from, Vector2 to);

/* Drawing helpers */
void DrawTextCentered(const char *text, int y, int fontSize, Color color);
void DrawTextShadow(const char *text, int x, int y, int fontSize, Color color);
Color ColorLerp(Color a, Color b, float t);

/* Random helpers */
int RandRange(int lo, int hi);

#endif
