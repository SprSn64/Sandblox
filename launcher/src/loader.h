#ifndef LOADER_H
#define LOADER_H

#include <SDL3/SDL.h>

typedef enum languageItems{
	LANG_EN, LANG_ptBR, LANG_ES, LANG_DE, LANG_JP
} languageItems;

bool loadMapDir(char* path);
bool loadLanguage(Uint32 lang);

uint32_t getUnicode(char* string, uint32_t* charIndex);
uint32_t unicodeLength(char* string);

#endif
