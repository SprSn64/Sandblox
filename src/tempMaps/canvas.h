#ifndef MAP_CANVAS_H
#define MAP_CANVAS_H

#include "structs.h"
#include <SDL3/SDL.h>

typedef struct CANVAS_LinePoint{
	Vector2 pos, vel;

	struct CANVAS_LinePoint* prev;
	struct CANVAS_LinePoint* next; 
} CANVAS_LinePoint;

typedef struct CANVAS_Line{
	int layer;
	SDL_FColor colour;
	float thickness;

	CANVAS_LinePoint* headPoint;

	struct CANVAS_Line* prev;
	struct CANVAS_Line* next;
} CANVAS_Line;

void CANVAS_mainLoop(DataObj* object);

#endif