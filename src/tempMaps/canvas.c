#include <SDL3/SDL.h>

#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#include "structs.h"
#include "../entities.h"
#include "../instances.h"
#include "../renderer.h"
#include "../math.h"
#include "../physics.h"
#include "../mesh.h"

#include "canvas.h"

extern double deltaTime;
extern GameWorld game;

extern ButtonMap mouseButtons[3];

DataObj* baseplate = NULL;

CANVAS_Line testLine = {
	1,
	(SDL_FColor){0, 0, 0, 1},
	0.2,
	NULL, NULL, NULL
};

Mesh* testLineMesh = NULL;

CANVAS_LinePoint* CANVAS_addLinePoint(CANVAS_Line* line, Vector2 pos, Vector2 vel){
	if(!line) return NULL;

	CANVAS_LinePoint* newPoint = malloc(sizeof(CANVAS_LinePoint));
	if(!newPoint) return NULL;

	newPoint->pos = pos; newPoint->vel = vel;
	newPoint->prev = NULL; newPoint->next = NULL;

	if(!line->headPoint){
		line->headPoint = newPoint;
		return newPoint;
	}

	CANVAS_LinePoint* currPoint = line->headPoint;
	while(currPoint->next){
		currPoint = currPoint->next;
	}
	currPoint->next = newPoint;
	newPoint->prev = currPoint;

	return newPoint;
}

Mesh* CANVAS_generateLineMesh(CANVAS_Line* line){
	if(!line) return NULL;
	if(!line->headPoint) return NULL;

	Uint16 pointCount = 0;
	CANVAS_LinePoint* currPoint = line->headPoint;
	while(currPoint){
		pointCount++;
		currPoint = currPoint->next;
	}

	if(pointCount <= 1) return NULL;

	Uint32 vertCount = pointCount * 3;
	Uint32 faceCount = (pointCount - 1) * 3;

	MeshVert* newVerts = calloc(1, sizeof(MeshVert) * vertCount);
	MeshFace* newFaces = calloc(1, sizeof(MeshFace) * faceCount);

	currPoint = line->headPoint;
	for(int i=0; i<pointCount; i++){
		Uint16 currPair = i * 2;
		newVerts[currPair].pos = vec3Add(
			(Vector3){currPoint->pos.x, 0.05, currPoint->pos.y},
			(Vector3){-line->thickness * 0.5, 0, 0}
		);
		newVerts[currPair + 1].pos = vec3Add(
			(Vector3){currPoint->pos.x, 0.05, currPoint->pos.y},
			(Vector3){line->thickness * 0.5, 0, 0}
		);

		newVerts[currPair].norm = (Vector3){0, 1, 0};
		newVerts[currPair + 1].norm = (Vector3){0, 1, 0};

		currPoint = currPoint->next;
	}

	for(Uint32 i=0; i<pointCount; i++){
		Uint32 currPair = i * 2;
		
		newFaces[currPair] = (MeshFace){i + 1, i + 2, i, 0};
		newFaces[currPair + 1] = (MeshFace){i + 2, i + 1, i + 3, 0};
	}

	Mesh* newMesh = calloc(1, sizeof(Mesh)); newMesh->persistent = false;
	newMesh->vertCount = vertCount; newMesh->verts = newVerts; newMesh->faceCount = faceCount; newMesh->faces = newFaces; 
	newMesh->meshType = MESHTYPE_PLANE;
	return addMeshToList(newMesh);
}

bool canvasInit = false;
DataObj* meshObj = NULL;
MeshData* meshHandler = NULL;
void CANVAS_mainLoop(DataObj* object){
	(void)object;

	if(!baseplate){
		baseplate = firstChildWithName(game.headObj, "Baseplate");
		return;
	}

	if(canvasInit) goto canvasInitSkip;
	canvasInit = true;

	CANVAS_addLinePoint(&testLine, (Vector2){0, 0}, (Vector2){0, 0});
	CANVAS_addLinePoint(&testLine, (Vector2){1, 1}, (Vector2){1, 1});
	CANVAS_addLinePoint(&testLine, (Vector2){0, 2}, (Vector2){0, 1});
	CANVAS_addLinePoint(&testLine, (Vector2){1, 3}, (Vector2){1, 1});

	DataObj* blockObj = newObject(&blockClass);
	meshObj = newObject(&meshClass);
	meshHandler = meshObj->objOther;

	blockObj->pos = (Vector3){0, 0, 0};
	blockObj->scale = (Vector3){1, 1, 1};
	blockObj->rot = (Vector3){0, 0, 0};
	blockObj->colour = (CharColour){
		testLine.colour.r * 255, testLine.colour.g * 255, testLine.colour.b * 255, 255, 0, COLOURMODE_RGB
	};

	meshObj->pos = (Vector3){0, 0, 0};
	meshObj->scale = (Vector3){1, 1, 1};
	meshObj->rot = (Vector3){0, 0, 0};

	testLineMesh = CANVAS_generateLineMesh(&testLine);

	meshHandler->mesh = testLineMesh;


	parentObject(meshObj, blockObj);
	parentObject(blockObj, game.headObj);

canvasInitSkip:

	if(!game.currPlayer) return;

	baseplate->pos = (Vector3){
		game.currPlayer->pos.x - baseplate->scale.x / 2,
		0,
		game.currPlayer->pos.z - baseplate->scale.z / 2
	};

	if(!mouseButtons[0].down) return;

	RayCast* drawRay = castRay(game.currCamera->pos, game.currCamera->rot);
	RayReturn* drawRayHit = rayCubeCheck(drawRay, baseplate->objColl);

	if(!drawRayHit || drawRayHit->dist >= 64) return;
	CANVAS_addLinePoint(&testLine, (Vector2){drawRayHit->hitPos.x, drawRayHit->hitPos.z}, (Vector2){0, 0});
	free(drawRayHit);

	freeMesh(testLineMesh);
	testLineMesh = CANVAS_generateLineMesh(&testLine);
	meshHandler->mesh = testLineMesh;
}