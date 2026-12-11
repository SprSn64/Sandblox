#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

typedef enum operatingSystem{
	OS_OTHER,
	OS_WINDOWS,
	OS_LINUX,
	OS_MAC,
} operatingSystem;

//do something with linux support or something here
#ifdef _WIN32
	Uint32 osType = OS_WINDOWS;
#endif

#ifdef __linux__
	Uint32 osType = OS_LINUX;
#endif

#include "structs.h"
#include "input.h"
#include "loader.h"
#include "pages.h"
#include "avatar.h"

char* version = "0.0 INDEV";
char* basePath;

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;

SDL_Point windowScale = {640, 480};

Uint64 last = 0;
Uint64 now = 0;
double deltaTime = 0;
Uint32 lastFPS = 0;

float timer = 0;

#define KEYBINDCOUNT 2
ButtonMap keyList[KEYBINDCOUNT];

bool windowHover = false;

SDL_MouseButtonFlags mouseState;
SDL_FPoint mousePos;
ButtonMap mouseButtons[3];
void HandleKeyInput();

SDL_Texture *newTexture(char* path, SDL_ScaleMode scaleMode);
void drawText(SDL_Renderer *renderLoc, Font *textFont, char* text, short posX, short posY, float scale, SDL_FColor colour);
void drawMapList();

SDL_Texture* fontTex = NULL;
Font defaultFont;

char osText[12];

extern Uint32 currPage;
extern Page pageList[PAGE_MAX];
extern Page sidePanel;

extern char** langStrings;
extern Button* currButtonItem;

extern SDL_Texture* avatarBaseTex;

bool between(float input, float min, float max){return(input >= min && input <= max);}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]){
	(void)appstate; (void)argv;
	SDL_SetAppMetadata("Tessel Launcher", version, NULL);
	
	for(int i=0; i < argc; i++){
		//printf("%s\n", argv[i]);
	}
	
	if(!SDL_Init(SDL_INIT_VIDEO)){
		SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
		return SDL_APP_FAILURE;
	}

	char windowName[64] = "Tessel Launcher vXX.XX";
	sprintf(windowName, "Tessel Launcher v%s", version);

	if(!SDL_CreateWindowAndRenderer(windowName, windowScale.x, windowScale.y, SDL_WINDOW_RESIZABLE * 0, &window, &renderer)){
		SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
		return SDL_APP_FAILURE;
	}
	//SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	SDL_SetWindowMinimumSize(window, 320, 240);
	SDL_SetRenderVSync(renderer, 1);
	
	basePath = SDL_GetPrefPath("Tessel", "Tessel");

	fontTex = newTexture("assets/font.png", SDL_SCALEMODE_LINEAR);
	defaultFont = (Font){fontTex, 32, (SDL_Point){32, 32}, (SDL_Point){8, 8}, (SDL_FPoint){6, 0}, 16};
	
	mouseButtons[0].code = SDL_BUTTON_LMASK; mouseButtons[1].code = SDL_BUTTON_MMASK; mouseButtons[2].code = SDL_BUTTON_RMASK;
	
	switch(osType){
		case OS_WINDOWS: sprintf(osText, "Windows"); break;
		case OS_LINUX: sprintf(osText, "Linux"); break;
		case OS_MAC: sprintf(osText, "Mac"); break;
		default: sprintf(osText, "Undefined"); break;
	}
	
	printf("Operating system is %s\n", osText);

	initAvatar();
	initPages();

	char* mapPath = malloc(256); sprintf(mapPath, "%smaps", SDL_GetCurrentDirectory());  
	loadMapDir(mapPath);
	free(mapPath);

	loadLanguage(LANG_EN);
	for(int i=0; i<6; i++){
		printf("%s\n", langStrings[i]);
	}

	return SDL_APP_CONTINUE;
}	

extern Uint16 textCursor;
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event){
	(void)appstate;

	char* string;
	switch(event->type){
		case SDL_EVENT_QUIT: return SDL_APP_SUCCESS;
		case SDL_EVENT_TEXT_INPUT:
			if(!currButtonItem || !currButtonItem->target || textCursor >= 20) break;
			string = currButtonItem->target;

			string[textCursor] = *event->text.text; textCursor++;
			break;
		case SDL_EVENT_KEY_DOWN:
			if(!currButtonItem || !currButtonItem->target) break;
			if(event->key.scancode != SDL_SCANCODE_BACKSPACE || textCursor == 0) break;
			string = currButtonItem->target;
			string[textCursor - 1] = 0x00; textCursor--;

			break;
	}
	return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate){
	(void)appstate;
	HandleKeyInput();
	
	windowHover = SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS;
	SDL_SetCursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT));
	
	mouseState = SDL_GetMouseState(&mousePos.x, &mousePos.y);
	for(int i=0; i<3; i++){
		mouseButtons[i].down = windowHover && (mouseState & mouseButtons[i].code);
		mouseButtons[i].pressed = false;
		if(mouseButtons[i].down){
			if(!mouseButtons[i].pressCheck){
				mouseButtons[i].pressCheck = true;
				mouseButtons[i].pressed = true;
			}

			if(currButtonItem && !(between(mousePos.x - currButtonItem->rect.x, 0, currButtonItem->rect.w) && between(mousePos.y - currButtonItem->rect.y, 0, currButtonItem->rect.h))){
				currButtonItem = NULL;
			}
		}else mouseButtons[i].pressCheck = false;
	}
	SDL_SetCursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT));
	
	last = now;
	now = SDL_GetTicks();
	deltaTime = min(((double)now - (double)last) / 1000.0f, 1);
	timer += deltaTime;
	
	SDL_GetWindowSize(window, &windowScale.x, &windowScale.y);
	//windowScaleFactor = min((float)windowScale.x / windowScaleIntent.x, (float)windowScale.y / windowScaleIntent.y);
	
	SDL_SetRenderDrawColor(renderer, 20, 22, 24, SDL_ALPHA_OPAQUE);
	SDL_RenderClear(renderer);

	drawText(renderer, &defaultFont, osText, 0, 0, 2, (SDL_FColor){1, 1, 1, 1});

	if(currPage == PAGE_GAME)
		drawMapList();
	
	/*updateButton(&launchButton); drawButton(renderer, &launchButton);
	updateButton(&clientDirButton); drawButton(renderer, &clientDirButton);*/
	if(currPage == PAGE_AVATAR)
		drawAvatar((SDL_Point){96, 24});

	updatePage(renderer, &pageList[currPage]);
	updatePage(renderer, &sidePanel);

	SDL_RenderPresent(renderer);

	return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result){
	(void)appstate; (void)result;
	SDL_DestroyTexture(fontTex);
	SDL_DestroyTexture(avatarBaseTex);
}
    
void HandleKeyInput(){
	const bool* keyState = SDL_GetKeyboardState(NULL);
	for(int i = 0; i < KEYBINDCOUNT; i++){
		keyList[i].down = keyState[keyList[i].code] && SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS;
		keyList[i].pressed = false;
		if(keyList[i].down){
			if(!keyList[i].pressCheck){
				keyList[i].pressCheck = true;
				keyList[i].pressed = true;
			}
		}else keyList[i].pressCheck = false;
	}
}

SDL_Texture *newTexture(char* path, SDL_ScaleMode scaleMode){
	SDL_Texture *texture = IMG_LoadTexture(renderer, path);
	if(texture == NULL){
		printf("Issue with loading texture %s!\n", path);
		return NULL;
	}
	SDL_SetTextureScaleMode(texture, scaleMode);
	return texture;
}

void drawText(SDL_Renderer *renderLoc, Font *textFont, char* text, short posX, short posY, float scale, SDL_FColor colour){
	SDL_SetTextureColorMod(textFont->image, (Uint8)(colour.r * 255), (Uint8)(colour.g * 255), (Uint8)(colour.b * 255));
	if(!renderLoc){
		printf("cant draw text '%s'\n", text);
		return;
	}
	/*for(size_t i=0; i<=strlen(text); i++){
		char charVal = text[i] - textFont->startChar;
		int xOff = (charVal % textFont->columns) * textFont->glyphSize.x;
		int yOff = floor((float)charVal / textFont->columns) * textFont->glyphSize.y;
		SDL_FRect sprRect = {xOff, yOff, textFont->glyphSize.x, textFont->glyphSize.y};
		SDL_FRect sprPos = {posX + textFont->kerning.x * i * scale, posY + textFont->kerning.y * i * scale, textFont->renderSize.x * scale, textFont->renderSize.y * scale};
		SDL_RenderTexture(renderLoc, textFont->image, &sprRect, &sprPos);
	}*/

	Uint32 charIndex = 0;
	Uint32 charCount = 0;
	while(text[charIndex] != '\0'){
		char charVal = getUnicode(text, &charIndex) - textFont->startChar;

		int xOff = (charVal % textFont->columns) * textFont->glyphSize.x;
		int yOff = floor((float)charVal / textFont->columns) * textFont->glyphSize.y;
		SDL_FRect sprRect = {xOff, yOff, textFont->glyphSize.x, textFont->glyphSize.y};
		SDL_FRect sprPos = {posX + textFont->kerning.x * charCount * scale, posY + textFont->kerning.y * charCount * scale, textFont->renderSize.x * scale, textFont->renderSize.y * scale};
		SDL_RenderTexture(renderLoc, textFont->image, &sprRect, &sprPos);

		charCount++;
	}
}

MapEntry* chosenMap = NULL;
extern MapEntry* mapListHead;
void drawMapList(){
	MapEntry* currItem = mapListHead;
	Uint32 yOffset = 0;
	while(currItem){
		bool hover = between(mousePos.x, 96, 320) && between(mousePos.y, yOffset * 16 + 33, yOffset * 16 + 47);
		if(hover)SDL_SetCursor(SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER));
		if(mouseButtons[0].pressed && hover){
			if(chosenMap == currItem)
				chosenMap = NULL;
			else
				chosenMap = currItem;
		}
		if(chosenMap == currItem){
			SDL_SetRenderDrawColor(renderer, 64, 192, 24, SDL_ALPHA_OPAQUE);
			SDL_RenderFillRect(renderer, &(SDL_FRect){96, yOffset * 16 + 32, 320, 16});
		}
		drawText(renderer, &defaultFont, currItem->name, 96, yOffset * 16 + 32, 1.5, (SDL_FColor){1, 1, 1, 1});
		currItem = currItem->next;
		yOffset++;
	}
}