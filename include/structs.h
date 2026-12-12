//probably should split this up into several files soon

#ifndef STRUCTS_H
#define STRUCTS_H

#include <SDL3/SDL.h>

#define PI 3.14159265359
#define HALFPI PI / 2
#define RAD2DEG 180 / PI
#define DEG2RAD PI / 180
#define UNUSED __attribute__((unused))

typedef enum gameKeybinds{
	KEYBIND_W, KEYBIND_S, KEYBIND_A, KEYBIND_D,
	KEYBIND_SPACE, KEYBIND_SHIFT,
	KEYBIND_UP, KEYBIND_DOWN, KEYBIND_LEFT, KEYBIND_RIGHT,
	KEYBIND_I, KEYBIND_O,
	KEYBIND_SWAPRENDER, KEYBIND_MENU,
	KEYBIND_Q, KEYBIND_E,
	KEYBIND_MAX
} gameKeybinds;

#define max(a,b) ((a) > (b) ? (a) : (b))
#define min(a,b) ((a) < (b) ? (a) : (b))

typedef float mat4[16];

typedef struct{
	float x, y;
} Vector2;
typedef struct{
	float x, y, z;
} Vector3;
typedef struct{
	float x, y, z, w;
} Vector4;

typedef enum colourModes{
	COLOURMODE_RGB, COLOURMODE_HSV, COLOURMODE_CMYK, COLOURMODE_OKLAB
} colourModes;

typedef struct{
	Uint8 r, g, b, a;
	float hue;
	Uint32 mode; //colourModes enum
} CharColour;

typedef struct DataObj DataObj;

typedef struct{
	char *name;
	Uint16 id;
	Uint32 propType; //the avaliable options and properties and stuff for the object as an enum probably
	
	void (*init)(DataObj*);
	void (*update)(DataObj*);
	void (*draw)(DataObj*);
	void (*destroy)(DataObj*);

	void (*save)(DataObj*); //for saving object to json file
	void (*load)(DataObj*, void*); //for loading object from json file;
} DataType;

typedef enum objValues{ //array items for the pointers (the void *values)
	OBJVAL_OTHER, OBJVAL_SCRIPT,
	OBJVAL_COLLIDER, OBJVAL_VELOCITY,
	OBJVAL_MESH, OBJVAL_TEXTURE,
	OBJVAL_MAX, //always put in end
} objValues;

#define objOther props[OBJVAL_OTHER]
#define objScr props[OBJVAL_SCRIPT]
#define objColl props[OBJVAL_COLLIDER]
#define objVel props[OBJVAL_VELOCITY]
#define objMesh props[OBJVAL_MESH]
#define objTex props[OBJVAL_TEXTURE]

typedef struct DataObj{
	Vector3 pos, scale, rot;
	float *transform;
	CharColour colour;
	char *name;
	DataType* classData;

	//replace props entirely with behaviour handler struct probably
	void *props[OBJVAL_MAX];

	struct DataObj* prev;
	struct DataObj* next;
	struct DataObj* parent;
	struct DataObj* child;
	
	bool studioOpen;
	Uint32 netId; //id SPECIFICALLY for objects staying constant over multiple clients and servers
	bool netSync;
} DataObj;

typedef struct{
	Vector3 pos, rot;
	float fov, zoom, focusDist;
	DataObj* focusObj;
	float *transform;
	float *proj;
} Camera;

typedef struct PlayerEntry{
	Uint32 playerID;
	char* name;
	DataObj* character;

	Uint32 ip;
	Uint16 port;
	Uint16 ping;

	struct PlayerEntry* prev;
	struct PlayerEntry* next;
} PlayerEntry;

typedef struct TextureRef TextureRef;
typedef struct{
	DataObj* headObj;
	Camera* currCamera;
	DataObj* currPlayer;

	TextureRef* skybox;
	SDL_FColor fogColour;
	SDL_FPoint fogRange;

	float playerRespawn;
} GameWorld;
typedef struct{
	bool debug, pause, studio, online, hosting;
	char* version;
	Uint32 playerID; PlayerEntry* selfEntry;
	GameWorld *gameWorld;
} ClientData;

typedef struct{
	bool down, pressed, released, pressCheck;
	Uint32 code;
} ButtonMap;

//collision slop i think

typedef enum CollisionHullShapes{
	COLLHULL_POINT,
	COLLHULL_SPHERE,
	COLLHULL_CUBE,
	COLLHULL_CYLINDER,
	COLLHULL_FUNCTION,
} CollisionHullShapes;

typedef struct CollisionHull{
	DataObj* parent;
	Uint32 shape;
	Vector3 pos, rot, scale, offset;

	bool active; //no physics when false
	float mass; //either this or density
	
	void (*funkyCollision)(void); //custom collision function for COLLHULL_FUNCTION
} CollisionHull;

typedef struct{
	CollisionHull* hullA;
	CollisionHull* hullB;
	Vector3 outNorm;
} CollisionReturn;

typedef struct{
	Vector3 pos, norm;
} RayCast;

typedef struct{
	float dist; float depth;
	Vector3 hitPos;
	CollisionHull* hit;
} RayReturn;

typedef struct{
	void *head;
	Uint32 length;
} ListData;

typedef enum RotationOrder{
	ROT_XYZ, ROT_YXZ, ROT_ZXY, ROT_ZYX
} RotationOrder;

#endif
