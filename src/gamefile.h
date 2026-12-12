#ifndef GAMEFILE_H
#define GAMEFILE_H

#include "structs.h"
#include "renderer.h"
#include "cjosn/cJSON.h"

int loadGameFile(const char* filename);
int saveGameFile(const char* filename);
DataObj* loadPlayerAvatar();

Mesh* createMeshByType(const char* type, cJSON* params);

void loadTextureJSON(cJSON* obj, TextureRef** target);

#endif