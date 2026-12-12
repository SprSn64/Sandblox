#include <SDL3/SDL.h>
#include <GL/glew.h>

#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include "cjosn/cJSON.h"

#include "utils.h"
#include "entities.h"
#include "instances.h"
#include "renderer.h"
#include "mesh.h"
#include "math.h"
#include "physics.h"
#include "opengl.h"
#include "bones.h"
#include "network/server.h"

#include "gamefile.h"

extern char* basePath;
extern char currPath[1024];

extern ClientData client;
extern GameWorld game;
extern double deltaTime;
extern ButtonMap keyList[KEYBIND_MAX];

extern Uint32 glLocs[GLVAL_MAX];
extern float flatLight[4];
extern float flatAmb[4];
extern SDL_FColor lightColour;
extern SDL_FColor lightAmbient;

extern Mesh *cubePrim;
extern Mesh *planePrim;
extern TextureRef *homerTex;

extern TextureRef *textBufferTex;
extern Font defaultFont;

extern float* defaultMatrix;
extern float timer;

void killPlayer(){
	if(!client.gameWorld->currPlayer) return;

	char* printLog = malloc(256);
	sprintf(printLog, "%s has died!\n", client.gameWorld->currPlayer->name);
	logToConsole(printLog, CONSOLELOG_DEFAULT);

	DataObj *loopItem = client.gameWorld->currPlayer->child;
	while(loopItem){
		DataObj *nextItem = loopItem->next;
		removeObject(loopItem);
		loopItem = nextItem;
	}

	removeObject(client.gameWorld->currPlayer);
	client.gameWorld->currPlayer = NULL;
	client.gameWorld->playerRespawn = 0;
}

/*
	DataObj* parent;
	Uint32 shape;
	Vector3 pos, rot, scale;

	bool active; //no physics
	float mass; //either this or density
	
	void (*funkyCollision)(void); //custom collision function for COLLHULL_FUNCTION
*/

void playerInit(DataObj* object){
	//object->pos.y = 0;
	object->objVel = calloc(1, sizeof(Vector3));

	object->objColl = calloc(1, sizeof(CollisionHull));
	CollisionHull* collision = object->objColl;
	collision->parent = object; collision->shape = COLLHULL_CUBE;
	collision->offset = (Vector3){-0.5, 4.5, -0.5}; collision->scale = (Vector3){1, 4.5, 1};
	collision->active = true;

	PlayerData* plrData = calloc(1, sizeof(PlayerData));
	plrData->vel = (Vector3){0, 0, 0};
	plrData->femBody = false;
	plrData->moveSpeed = 1.2; plrData->jumpStrength = 20; 
	plrData->coyote = 10; plrData->coyoteMax = 0.15;
	object->objOther = plrData;
}
void playerUpdate(DataObj* object){
	if(!game.currPlayer || object != game.currPlayer) return;
	
	PlayerData *plrData = object->objOther;
	//Vector3 gravity = {-object->pos.x, object->pos.y, -object->pos.z};
	
	SDL_FPoint playerMove = {0, 0};
	bool plrMoving = abs(keyList[KEYBIND_D].down - keyList[KEYBIND_A].down) + abs(keyList[KEYBIND_S].down - keyList[KEYBIND_W].down);
	
	if(plrMoving){
		playerMove = normalize2((SDL_FPoint){
			(SDL_cos(game.currCamera->rot.y) * (keyList[KEYBIND_D].down - keyList[KEYBIND_A].down)) + (SDL_sin(game.currCamera->rot.y) * (keyList[KEYBIND_S].down - keyList[KEYBIND_W].down)),
			(-SDL_sin(game.currCamera->rot.y) * (keyList[KEYBIND_D].down - keyList[KEYBIND_A].down)) + (SDL_cos(game.currCamera->rot.y) * (keyList[KEYBIND_S].down - keyList[KEYBIND_W].down)),
		});
		object->rot.y = atan2(playerMove.x, playerMove.y) + PI;
	}
	
	if(game.currCamera->focusDist == 0){
		object->rot.y = game.currCamera->rot.y;
	}
	
	//float floorY = findFloorY(object->pos, object->pos.y, game.headObj);

	Vector3 collOut = lazyCollisionLoop(object, game.headObj);
	if(fabs(collOut.x) + fabs(collOut.y) + fabs(collOut.z) == 0) goto collisionSkip;

	Vector3 collNorm = normalize3(collOut);
	if(between(fabs(dotProd3(collNorm, (Vector3){0, 1, 0})), 0.5, 1)){
		plrData->vel.y = 0;
		if(between(dotProd3(collNorm, (Vector3){0, 1, 0}), 0.5, 1))
			plrData->coyote = 0;
	}
	if(between(fabs(dotProd3(collNorm, (Vector3){1, 0, 0})), 0.5, 1)){
		plrData->vel.x = 0;
	}
	if(between(fabs(dotProd3(collNorm, (Vector3){0, 0, 1})), 0.5, 1)){
		plrData->vel.z = 0;
	}

collisionSkip:

	if(plrData->coyote < plrData->coyoteMax && keyList[KEYBIND_SPACE].pressed)
		plrData->vel.y = plrData->jumpStrength;

	float friction = 6 + .3 * (plrData->coyote >= plrData->coyoteMax);
	float fricMult = max(1.f - friction * deltaTime, 0);

	plrData->vel.y += (-60 + 30 * (keyList[KEYBIND_SPACE].down && plrData->vel.y > 0)) * deltaTime;
	
	plrData->vel.x = (plrData->vel.x + playerMove.x * plrData->moveSpeed) * fricMult;
	plrData->vel.z = (plrData->vel.z + playerMove.y * plrData->moveSpeed) * fricMult;
	
	if(fabs(plrData->vel.x) + fabs(plrData->vel.y) + fabs(plrData->vel.z) > 0.008)
		object->pos = (Vector3){object->pos.x + plrData->vel.x * deltaTime, object->pos.y + plrData->vel.y * deltaTime, object->pos.z + plrData->vel.z * deltaTime};

	/*CollisionHull* hullSave = object->objColl;
	object->objColl = NULL;

	RayCast* camDistRay = castRay(object->pos, client.gameWorld->currCamera->rot); camDistRay->norm = vec3Mult(camDistRay->norm, (Vector3){-1, -1, -1});
	RayReturn* camRayHit = getRayIntersect(camDistRay, NULL, client.gameWorld->headObj);
	float camDist = camRayHit && camRayHit->dist == camRayHit->dist ? min(game.currCamera->focusDist, max(fabs(camRayHit->dist) - 1, 0)) : game.currCamera->focusDist;
	free(camDistRay); free(camRayHit);

	object->objColl = hullSave;*/

	float camDist = game.currCamera->focusDist;

	game.currCamera->pos = (Vector3){
		object->pos.x + (SDL_cos(game.currCamera->rot.x) * SDL_sin(game.currCamera->rot.y)) * camDist, 
		object->pos.y + pow(1 - min(game.currCamera->focusDist / 8, 1), 2) + 2.8 * object->scale.y - SDL_sin(game.currCamera->rot.x) * camDist, 
		object->pos.z + (SDL_cos(game.currCamera->rot.x) * SDL_cos(game.currCamera->rot.y)) * camDist
	};

	plrData->coyote += deltaTime;

	if(object->pos.y < -128){
		/*object->pos = (Vector3){0, 5, 0};
		plrData->vel = (Vector3){0, 0, 0};*/
		killPlayer();
	}
	if (object == game.currPlayer) {
		netSendPlayer(object);
	}
}

extern Mesh *playerMesh;
extern Mesh *playerFemMesh;
void playerDraw(DataObj* object){
	PlayerData *plrData = object->objOther;
	//if (!object->networkExists && object != client.gameWorld->currPlayer) return;
	SDL_FColor plrColour = ConvertSDLColour(object->colour);
	plrColour.a *= object == client.gameWorld->currPlayer ? min(game.currCamera->focusDist / 2, 1) : 1;

	drawMeshOpenGL(plrData->femBody ? playerFemMesh : playerMesh, object->transform, plrColour, NULL);
	
	DataObj *hatItem = object->child;
	while(hatItem){
		if(hatItem->classData->id == accessoryClass.id){
			SDL_FColor hatCol = ConvertSDLColour(hatItem->colour); hatCol.a *= plrColour.a;

			AccessoryData* hatHandler = hatItem->objOther;
			drawMeshOpenGL(hatHandler->mesh, object->transform, hatCol, hatHandler->diffuse);
		}
		hatItem = hatItem->next;
	}

	if(object == game.currPlayer && !client.pause) return;
	/*Vector3 textPos = vec3Add(object->pos, (Vector3){0, 5, 0});
	Vector3 textProj = projToScreen(viewProj(worldToCamera(textPos)));
	if(textProj.z >= 0) return;
	float nameScale = 2;
	drawText(renderer, &defaultFont, object->name, textProj.x - strlen(object->name) / 2 * defaultFont.kerning.x * nameScale, textProj.y - defaultFont.renderSize.y * nameScale, nameScale, (SDL_FColor){1, 1, 1, 1});
	*/
	glUniform4fv(glLocs[GLVAL_LIGHTCOLOUR], 1, (float*)&flatLight);
	glUniform4fv(glLocs[GLVAL_AMBCOLOUR], 1, (float*)&flatAmb);
	float textRatio = bufferGLText(textBufferTex, &defaultFont, object->name, 8);
	float* textMatrix = genMatrix(vec3Add(object->pos, (Vector3){0, 6, 0}), (Vector3){1 / textRatio, 1, 1}, 
		(Vector3){
			client.gameWorld->currCamera->rot.x + HALFPI,
			client.gameWorld->currCamera->rot.y,
			client.gameWorld->currCamera->rot.z
		}
	);
	drawMeshOpenGL(planePrim, textMatrix, (SDL_FColor){1, 1, 1, 1}, textBufferTex);
	free(textMatrix);
	glUniform4fv(glLocs[GLVAL_LIGHTCOLOUR], 1, (float*)&lightColour);
	glUniform4fv(glLocs[GLVAL_AMBCOLOUR], 1, (float*)&lightAmbient);
}
void playerDestroy(DataObj* object){
	free(object->objVel); free(object->objColl);
	if(object->objOther)free(object->objOther);
}
void playerLoad(DataObj* object, void* json){
	if(!json) return;
	cJSON* obj = (cJSON*)json;

	PlayerData *plrData = object->objOther;

	cJSON* femBody = cJSON_GetObjectItem(obj, "femBody");
	plrData->femBody = femBody && cJSON_IsBool(femBody) && cJSON_IsTrue(femBody);
}
DataType playerClass = {"Player\0", 2, 0, playerInit, playerUpdate, playerDraw, playerDestroy, NULL, playerLoad};

void accessoryInit(DataObj* object){
	AccessoryData* handler = malloc(sizeof(AccessoryData));
	handler->mesh = NULL;
	handler->diffuse = NULL;

	object->objOther = handler;
}
void accessoryUpdate(DataObj* object){
	if(object->parent->classData == &playerClass){
		object->pos = object->parent->pos;
		object->scale = object->parent->scale;
		object->rot = object->parent->rot;
		return;
	}

	//do the physics thing and fall
}
void accessoryDraw(DataObj* object){
	if(object->parent->classData == &playerClass)
		return;

	AccessoryData* handler = object->objOther;
	drawMeshOpenGL(handler->mesh, object->transform, ConvertSDLColour(object->colour), handler->diffuse);
}
void accessoryDestroy(DataObj* object){
	if(object->objOther) free(object->objOther);
}
void accessoryLoad(DataObj* object, void* json){
	if(!json) return;
	cJSON* obj = (cJSON*)json;

	AccessoryData* handler = object->objOther;

	cJSON* meshFile = cJSON_GetObjectItem(obj, "mesh");
	cJSON* meshType = cJSON_GetObjectItem(obj, "meshType");
	cJSON* meshParams = cJSON_GetObjectItem(obj, "meshParams");

	Mesh* mesh = NULL;
	if(meshFile && cJSON_IsString(meshFile)) {
		if(meshFile->valuestring[0] == '.' && meshFile->valuestring[1] == '/'){
			char* meshString = joinDirectories(currPath, meshFile->valuestring);
			mesh = loadMeshFromObj(meshString, false);
			free(meshString);
			sprintf(mesh->filePath, "%s", meshFile->valuestring);
		}else
			mesh = loadMeshFromObj(meshFile->valuestring, false);
		if(!mesh){
			char* warningLog = malloc(512);
			sprintf(warningLog, "Failed to load mesh from %s\n", meshFile->valuestring);
			logToConsole(warningLog, CONSOLELOG_WARNING);
		}
	} else if(meshType && meshParams && cJSON_IsString(meshType)) {
		mesh = createMeshByType(meshType->valuestring, meshParams);
		if(!mesh)
		printf("Failed to generate procedural mesh: %s\n", meshType->valuestring);
	}
	if(mesh)
		handler->mesh = mesh;
    
	loadTextureJSON(obj, &handler->diffuse);
}
DataType accessoryClass = {"Accessory\0", 10, 0, accessoryInit, accessoryUpdate, accessoryDraw, accessoryDestroy, NULL, accessoryLoad};

void meshInit(DataObj* object){
	MeshData* meshData = malloc(sizeof(MeshData));
	meshData->mesh = NULL;
	meshData->diffuse = NULL;
	meshData->normal = NULL;

	object->objOther = meshData;
}
void meshDestroy(DataObj* object){
	MeshData* meshData = object->objOther;
	if(meshData)
		free(meshData);
}
void meshLoad(DataObj* object, void* json){
	if(!json) return;
	cJSON* obj = (cJSON*)json;

	MeshData* meshData = object->objOther;

	cJSON* meshFile = cJSON_GetObjectItem(obj, "mesh");
	cJSON* meshType = cJSON_GetObjectItem(obj, "meshType");
	cJSON* meshParams = cJSON_GetObjectItem(obj, "meshParams");

	Mesh* mesh = NULL;
	if(meshFile && cJSON_IsString(meshFile)) {
		if(meshFile->valuestring[0] == '.' && meshFile->valuestring[1] == '/'){
			char* meshString = joinDirectories(currPath, meshFile->valuestring);
			mesh = loadMeshFromObj(meshString, false);
			free(meshString);
			sprintf(mesh->filePath, "%s", meshFile->valuestring);
		}else
			mesh = loadMeshFromObj(meshFile->valuestring, false);
		if(!mesh){
			char* warningLog = malloc(512);
			sprintf(warningLog, "Failed to load mesh from %s\n", meshFile->valuestring);
			logToConsole(warningLog, CONSOLELOG_WARNING);
		}
	} else if(meshType && meshParams && cJSON_IsString(meshType)) {
		mesh = createMeshByType(meshType->valuestring, meshParams);
		if(!mesh)
		printf("Failed to generate procedural mesh: %s\n", meshType->valuestring);
	}
    
	if(mesh)
		meshData->mesh = mesh;
    
	loadTextureJSON(obj, &meshData->diffuse);
}
DataType meshClass = (DataType){"Mesh\0", 4, 0, meshInit, NULL, NULL, meshDestroy, NULL, meshLoad};

void blockInit(DataObj* object){
	(void)object;
}
void blockDraw(DataObj* object){
	Mesh *itemMesh = cubePrim;
	TextureRef *itemTex = NULL;
	DataObj *meshItem = firstChildOfType(object, &meshClass);
	float *meshTransform = object->transform;
	float *meshMatrix;
	if(meshItem){
		MeshData* meshHandler = meshItem->objOther;

		if(meshHandler->mesh) itemMesh = meshHandler->mesh;
		if(meshHandler->diffuse) itemTex = meshHandler->diffuse;
		meshMatrix = genMatrix(meshItem->pos, meshItem->scale, meshItem->rot);
		meshTransform = multMatrix(meshMatrix, object->transform);
	}
	drawMeshOpenGL(itemMesh, meshTransform, ConvertSDLColour(object->colour), itemTex);
	if(meshItem){ 
		free(meshTransform); 
		free(meshMatrix);
	}
}
DataType blockClass = {"Block\0", 3, 0, blockInit, NULL, blockDraw, NULL, NULL, NULL};

DataType groupClass = {"Group\0", 5, 0, NULL, NULL, NULL, NULL, NULL, NULL};

extern float aspectRatio;
void cameraInit(DataObj* object){
	Camera *cam = calloc(1, sizeof(Camera));
	cam->fov = 90; cam->zoom = 90; cam->focusDist = 16;
	object->props[OBJVAL_OTHER] = cam;

	cam->pos = object->pos;
	cam->rot = object->rot;
}
void cameraUpdate(DataObj* object){
	Camera *cam = object->props[OBJVAL_OTHER];
	if(cam == NULL) return;

	object->pos = cam->pos;
	object->rot = cam->rot;
}
extern Mesh *cameraMesh;
extern TextureRef *cameraTex;
void cameraDraw(DataObj* object){
	Camera *cam = object->props[OBJVAL_OTHER];
	if(cam == NULL) return;
	cam->pos = object->pos;
	cam->rot = object->rot;

	if(!client.debug || client.gameWorld->currCamera == cam) return;

	drawMeshOpenGL(cameraMesh, object->transform, (SDL_FColor){1, 1, 1, 1}, cameraTex);
}
void cameraDestroy(DataObj* object){
	free(object->props[OBJVAL_OTHER]);
}
DataType cameraClass = {"Camera\0", 6, 0, cameraInit, cameraUpdate, cameraDraw, cameraDestroy, NULL, NULL};

void imageInit(DataObj* object){
	ImageData* handler = malloc(sizeof(ImageData));
	handler->texture = NULL;
	handler->billboard = false;

	object->objOther = handler;
}
extern Mesh* planePrim;
void imageDraw(DataObj* object){
	ImageData* handler = object->objOther;
	if(!handler) return;

	if(!handler->texture) return;

	if(!handler->billboard){
		drawMeshOpenGL(planePrim, object->transform, ConvertSDLColour(object->colour), handler->texture);
		return;
	}

	float* centerTrans = translateMatrix(defaultMatrix, (Vector3){-object->scale.x * 0.5, 0, -object->scale.z * 0.5});
	float* partScale = scaleMatrix(centerTrans, object->scale);
	float* partRot = rotateMatrix(partScale, (Vector3){
		client.gameWorld->currCamera->rot.x + HALFPI,
		client.gameWorld->currCamera->rot.y,
		0,
	}, ROT_XYZ);
	float* partTranslate = translateMatrix(partRot, object->pos);
	drawMeshOpenGL(planePrim, partTranslate, ConvertSDLColour(object->colour), handler->texture);
	free(centerTrans); free(partScale); free(partRot); free(partTranslate);
}
void imageDestroy(DataObj* object){
	ImageData* handler = object->objOther;
	if(handler)
		free(handler);
}
void imageLoad(DataObj* object, void* json){
	if(!json) return;
	cJSON* obj = (cJSON*)json;

	ImageData* handler = object->objOther;

	cJSON* billboard = cJSON_GetObjectItem(obj, "billboard");

	handler->billboard = billboard && cJSON_IsBool(billboard) && cJSON_IsTrue(billboard);
	loadTextureJSON(obj, &handler->texture);
}
DataType imageClass = {"Image\0", 8, 0, imageInit, NULL, imageDraw, imageDestroy, NULL, imageLoad};

extern Mesh* boneMesh;
void armatureInit(DataObj* object){
	Skeleton *itemSkele = genTestRig();
	object->props[OBJVAL_OTHER] = itemSkele;
}
void armatureUpdate(DataObj* object){
	if(object->parent->classData != &playerClass) return;

	object->pos = object->parent->pos;
	object->scale = object->parent->scale;
	object->rot = object->parent->rot;
}
void armatureDraw(DataObj* object){
	if(!client.debug) return;
	Skeleton *itemSkele = object->props[OBJVAL_OTHER];
	if(!itemSkele) return;

	setGlValue(GL_DEPTH_TEST, false);
	drawBone(itemSkele->rootBone, object->transform);
	setGlValue(GL_DEPTH_TEST, true);
}
void armatureDestroy(DataObj* object){
	free(object->props[OBJVAL_OTHER]);
}
DataType armatureClass = {"Armature\0", 11, 0, armatureInit, armatureUpdate, armatureDraw, armatureDestroy, NULL, NULL};

Particle* addParticle(ParticleEmitter* emitter, Vector3 pos){
	if(!emitter) return NULL;
	Particle* newParticle = malloc(sizeof(Particle));
	if(!newParticle) return NULL;

	newParticle->pos = pos; newParticle->vel = (Vector3){0, 0, 0};
	newParticle->life = emitter->life; newParticle->parent = emitter;
	newParticle->colour = (CharColour){255, 255, 255, 255, 0, COLOURMODE_RGB};
	newParticle->size = 0.2;

	newParticle->prev = NULL; newParticle->next = NULL;

	if(!emitter->headParticle){
		emitter->headParticle = newParticle;
		return newParticle;
	}

	Particle* currParticle = emitter->headParticle;
	while(currParticle->next){
		currParticle = currParticle->next;
	}
	currParticle->next = newParticle;
	newParticle->prev = currParticle;

	return newParticle;
}
void freeParticle(Particle* particle){
	if(!particle) return;

	if(particle->next)particle->next->prev = particle->prev;
	if(particle->prev)particle->prev->next = particle->next;

	if(particle->parent->headParticle == particle) 
		particle->parent->headParticle = particle->next;

	free(particle);
}

void particleInit(DataObj* object){
	ParticleEmitter* emitter = malloc(sizeof(ParticleEmitter));

	emitter->headParticle = NULL;

	emitter->waitTime = 0.2;
	emitter->timer = emitter->waitTime;
	emitter->life = 3;

	emitter->velRand = 1;
	emitter->initVel = (Vector3){0, 12, 0};
	emitter->accel = (Vector3){0, -12, 0};

	object->objOther = emitter;
}
void particleUpdate(DataObj* object){
	ParticleEmitter* emitter = object->objOther;
	if(!emitter) return;

	emitter->timer -= deltaTime;
	if(emitter->timer <= 0){
		emitter->timer = emitter->waitTime;
		Particle* newParticle = addParticle(emitter, object->pos);

		newParticle->vel = vec3Add(emitter->initVel, (Vector3){
			fRand(-emitter->velRand, emitter->velRand), 
			fRand(-emitter->velRand, emitter->velRand), 
			fRand(-emitter->velRand, emitter->velRand)
		});
	}

	Particle* currParticle = emitter->headParticle;
	while(currParticle){
		Particle* nextParticle = currParticle->next;
		currParticle->vel = vec3Add(currParticle->vel, vec3Mult(emitter->accel, (Vector3){deltaTime, deltaTime, deltaTime}));
		currParticle->pos = vec3Add(currParticle->pos, vec3Mult(currParticle->vel, (Vector3){deltaTime, deltaTime, deltaTime}));

		//currParticle->colour.a = min(currParticle->life * 255, 255);

		currParticle->life -= deltaTime;
		if(currParticle->life <= 0)
			freeParticle(currParticle);

		currParticle = nextParticle;
	}
}
void particleDraw(DataObj* object){
	ParticleEmitter* emitter = object->objOther;
	if(!emitter) return;

	glUniform4fv(glLocs[GLVAL_LIGHTCOLOUR], 1, (float*)&flatLight);
	glUniform4fv(glLocs[GLVAL_AMBCOLOUR], 1, (float*)&flatAmb);

	Particle* currParticle = emitter->headParticle;
	while(currParticle){
		float* centerTrans = translateMatrix(defaultMatrix, (Vector3){-0.5, 0, -0.5});
		float* partRot = rotateMatrix(centerTrans, (Vector3){
			client.gameWorld->currCamera->rot.x + HALFPI,
			client.gameWorld->currCamera->rot.y,
			0,
		}, ROT_XYZ);
		float* partTranslate = translateMatrix(partRot, currParticle->pos);
		drawMeshOpenGL(planePrim, partTranslate, ConvertSDLColour(currParticle->colour), emitter->texture);
		free(centerTrans); free(partRot); free(partTranslate);

		currParticle = currParticle->next;
	}

	glUniform4fv(glLocs[GLVAL_LIGHTCOLOUR], 1, (float*)&lightColour);
	glUniform4fv(glLocs[GLVAL_AMBCOLOUR], 1, (float*)&lightAmbient);
}
void particleDestroy(DataObj* object){
	ParticleEmitter* emitter = (ParticleEmitter*)object->objOther;
	if(!emitter) return;

	Particle* currParticle = emitter->headParticle;
	while(currParticle){
		Particle* nextParticle = currParticle->next;
		freeParticle(currParticle);
		currParticle = nextParticle;
	}

	free(emitter);
}
void particleLoad(DataObj* object, void* json){
	if(!json) return;
	cJSON* obj = (cJSON*)json;

	ParticleEmitter* handler = object->objOther;

	loadTextureJSON(obj, &handler->texture);

	cJSON* emitterVel = cJSON_GetObjectItem(obj, "emitterVel");
	if(emitterVel && cJSON_IsArray(emitterVel) && cJSON_GetArraySize(emitterVel) >= 3){
		handler->initVel = (Vector3){
			cJSON_GetArrayItem(emitterVel, 0)->valuedouble,
			cJSON_GetArrayItem(emitterVel, 1)->valuedouble,
			cJSON_GetArrayItem(emitterVel, 2)->valuedouble,
		};
	}

	cJSON* emitterAcc = cJSON_GetObjectItem(obj, "emitterAcc");
	if(emitterAcc && cJSON_IsArray(emitterAcc) && cJSON_GetArraySize(emitterAcc) >= 3){
		handler->accel = (Vector3){
			cJSON_GetArrayItem(emitterAcc, 0)->valuedouble,
			cJSON_GetArrayItem(emitterAcc, 1)->valuedouble,
			cJSON_GetArrayItem(emitterAcc, 2)->valuedouble,
		};
	}

	cJSON* emitterWait = cJSON_GetObjectItem(obj, "emitterWait");
	if(emitterWait && cJSON_IsNumber(emitterWait)){
		handler->waitTime = emitterVel->valuedouble;
	}

	cJSON* emitterLife = cJSON_GetObjectItem(obj, "emitterLife");
	if(emitterLife && cJSON_IsNumber(emitterLife)){
		handler->life = emitterLife->valuedouble;
	}
}
DataType particleClass = {"Particles\0", 12, 0, particleInit, particleUpdate, particleDraw, particleDestroy, NULL, particleLoad};

void objSpinFunc(DataObj* object){
	object->parent->rot = vec3Add(object->parent->rot, (Vector3){0.02, 0.01, 0.005});
}

void killBrickFunc(DataObj* object){
	if(!game.currPlayer) return;
	Vector3 *playerPos = &game.currPlayer->pos;
	DataObj* parent = object->parent;
	if(
		between(playerPos->x, parent->pos.x - 1, parent->pos.x + parent->scale.x + 1) && 
		between(playerPos->y, parent->pos.y - parent->scale.y - 4, parent->pos.y + 1) &&
		between(playerPos->z, parent->pos.z - 1, parent->pos.z + parent->scale.z + 1)
	)
		killPlayer();
}

void scriptUpdate(DataObj* object){
	ScriptItem *scriptFunc = object->props[OBJVAL_SCRIPT];
	if(scriptFunc != NULL)
		scriptFunc->func(object);
}
DataType scriptClass = {"Script\0", 9, 0, NULL, scriptUpdate, NULL, NULL, NULL, NULL};

extern TextureRef* textBubbleTex;
void textBubbleInit(DataObj* object){
	TextBubbleData* handler = calloc(1, sizeof(TextBubbleData));
	handler->size = (SDL_FPoint){3, 3};
	handler->targetOffset = (Vector3){0, 0, 0};
	handler->target = NULL;
	object->objOther = handler;
}
void textBubbleUpdate(DataObj* object){
	TextBubbleData* handler = object->objOther;
	(void)handler;

	if(!handler->target) return;

	Vector3 targetOffset = (Vector3){
		object->pos.x - handler->targetOffset.x - handler->target->pos.x,
		object->pos.y - handler->targetOffset.y - handler->size.y - handler->target->pos.y,
		object->pos.z - handler->targetOffset.z - handler->target->pos.z
	};

	object->pos = vec3Add(object->pos, vec3Mult(targetOffset, (Vector3){-deltaTime, -deltaTime, -deltaTime}));
}
void textBubbleDraw(DataObj* object){
	TextBubbleData* handler = object->objOther;

	glUniform4fv(glLocs[GLVAL_LIGHTCOLOUR], 1, (float*)&flatLight);
	glUniform4fv(glLocs[GLVAL_AMBCOLOUR], 1, (float*)&flatAmb);

	float* partScale = scaleMatrix(defaultMatrix, (Vector3){handler->size.x, 1, handler->size.y});
	float* centerTrans = translateMatrix(partScale, (Vector3){-handler->size.x * 0.5, 0, -handler->size.y * 0.5});
	float* partRot = rotateMatrix(centerTrans, (Vector3){
		client.gameWorld->currCamera->rot.x + HALFPI,
		client.gameWorld->currCamera->rot.y,
		0,
	}, ROT_XYZ);
	float* partTranslate = translateMatrix(partRot, object->pos);
	drawMeshOpenGL(planePrim, partTranslate, (SDL_FColor){1, 1, 1, 1}, textBubbleTex);
	free(partScale); free(centerTrans); free(partRot); free(partTranslate);

	if(handler->target){
		Vector3 targetOffset = (Vector3){
			object->pos.x - handler->targetOffset.x - handler->target->pos.x,
			object->pos.y - handler->targetOffset.y - handler->size.y * 0.5 - handler->target->pos.y,
			object->pos.z - handler->targetOffset.z - handler->target->pos.z
		};

		float* tailRot = rotateMatrix(defaultMatrix, (Vector3){0, client.gameWorld->currCamera->rot.y, 0}, ROT_XYZ);
		float* tailTranslate = translateMatrix(tailRot, vec3Add(object->pos, (Vector3){0, -handler->size.y * 0.25, 0}));
		tailTranslate[1] = targetOffset.x; 
		tailTranslate[5] = targetOffset.y;
		tailTranslate[9] = targetOffset.z;
		drawMeshOpenGL(cubePrim, tailTranslate, (SDL_FColor){1, 1, 1, 1}, NULL);
		free(tailTranslate); free(tailRot);
	}

	if(!handler->text) goto textDrawSkip;
	float textRatio = bufferGLText(textBufferTex, &defaultFont, handler->text, 4);

	float* textScale = scaleMatrix(defaultMatrix, (Vector3){0.5 / textRatio, 1, 0.5});
	float* textCenter = translateMatrix(textScale, (Vector3){-(0.125 / textRatio) -handler->size.x * 0.5, 0.025, -handler->size.y * 0.5});
	float* textRot = rotateMatrix(textCenter, (Vector3){
			client.gameWorld->currCamera->rot.x + HALFPI,
			client.gameWorld->currCamera->rot.y,
			0,
		}, 
		ROT_XYZ
	);
	float* textMatrix = translateMatrix(textRot, object->pos);
	drawMeshOpenGL(planePrim, textMatrix, (SDL_FColor){0, 0, 0, 1}, textBufferTex);
	free(textScale); free(textCenter); free(textRot); free(textMatrix);
textDrawSkip:
	glUniform4fv(glLocs[GLVAL_LIGHTCOLOUR], 1, (float*)&lightColour);
	glUniform4fv(glLocs[GLVAL_AMBCOLOUR], 1, (float*)&lightAmbient);
}
void textBubbleDestroy(DataObj* object){
	TextBubbleData* handler = object->objOther;
	if(handler->text)free(handler->text);
	free(handler);
}
DataType textBubbleClass = {"Text Bubble\0", 13, 0, textBubbleInit, textBubbleUpdate, textBubbleDraw, textBubbleDestroy, NULL, NULL};