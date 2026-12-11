#include "loader.h"
#include "structs.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

#include <sys/stat.h>

MapEntry* mapListHead = NULL;
MapEntry* addMapEntry(char* path, char* name){
	MapEntry* newEntry = malloc(sizeof(MapEntry));
	newEntry->path = malloc(256); sprintf(newEntry->path, "%s", path);
	newEntry->name = malloc(256); sprintf(newEntry->name, "%s", name);
	newEntry->folder = false;

	//child->parent = parent;
	newEntry->parent = NULL; newEntry->child = NULL;
	newEntry->prev = NULL; newEntry->next = NULL;

	if(!mapListHead){
		mapListHead = newEntry;
		return newEntry;
	}

	MapEntry *loopItem = mapListHead;
	while(loopItem->next){
		loopItem = loopItem->next;
	}
	loopItem->next = newEntry;
	newEntry->prev = loopItem;

	return newEntry;
}
MapEntry* addMapFolder(char* path, char* name){
	MapEntry* newEntry = malloc(sizeof(MapEntry));
	newEntry->path = malloc(256); sprintf(newEntry->path, "%s", path);
	newEntry->name = malloc(256); sprintf(newEntry->name, "%s", name);
	newEntry->folder = true;

	newEntry->parent = NULL; newEntry->child = NULL;
	newEntry->prev = NULL; newEntry->next = NULL;

	if(!mapListHead){
		mapListHead = newEntry;
		return newEntry;
	}

	MapEntry *loopItem = mapListHead;
	while(loopItem->next){
		loopItem = loopItem->next;
	}
	loopItem->next = newEntry;
	newEntry->prev = loopItem;

	return newEntry;
}

void sortMapItems(MapEntry* head){
	MapEntry* currItem = head;
	while(currItem->next){
		/*MapEntry* itemA = currItem;
		MapEntry* itemB = currItem->next;
		if(strcmp(itemA->name, itemB->name) > 0){
			itemA->next = itemB->next;
			itemB->next = itemA;
		}*/
		currItem = currItem->next;
	}
}

bool loadMapDir(char* path){
	struct dirent* entry;

	DIR *dir = opendir(path);
	if(!dir){
		printf("Couldn't open map directory (%s)\n", path);
		return 1;
	}

	char fullPath[512];
	while((entry = readdir(dir))){
		printf("%s\n", entry->d_name);
		sprintf(fullPath, "%s/%s", path, entry->d_name);

		if(!strcmp(entry->d_name, ".")) continue;

		char* extChar = strrchr(entry->d_name, '.');
		if(!extChar) continue;

		if(!strcmp(extChar, ".json")){
			addMapEntry(fullPath, entry->d_name);
			continue;
		}
      }

      sortMapItems(mapListHead);

	closedir(dir); 
	return 0;
}

char* langFiles[24] = { //file paths without the "assets/lang/" and ".txt"
	"english", "ptbr", "spanish", "german", "japanese"
};

char** langStrings;

bool loadLanguage(Uint32 lang){
	char* langPath = malloc(64);
	sprintf(langPath, "assets/lang/%s.txt", langFiles[lang]);
	FILE *file = fopen(langPath, "r");
	free(langPath);
	if (!file) return 1;

	Uint32 lineCount = 0;
	while(!feof(file)){
		char ch = fgetc(file);
		if(ch == '\n') lineCount++;
	}
	rewind(file);

	if(langStrings) free(langStrings);
	langStrings = malloc(sizeof(char*) * lineCount);

	char* buffer = malloc(256);
	for(Uint32 i=0; i<lineCount; i++){
		buffer = fgets(buffer, 255, file);
		langStrings[i] = malloc(256);
		strcpy(langStrings[i], buffer);
	}

	free(buffer);
	fclose(file);
	return 0;
}

Uint32 getUnicode(char* string, Uint32* charIndex){
	uint8_t currByte = string[*charIndex];

	if(currByte & 0b10000000){
		uint8_t charLength = 0;
		while(currByte & (1 << (7 - charLength))){
			charLength++;
		}
		
		uint8_t headMask = ((1 << (7 - charLength)) - 1);
		uint32_t fullChar = (string[*charIndex] & headMask) << ((8 * charLength - 8) - (1 << (charLength - 1)));
		for(int i=1; i<charLength; i++){
			fullChar = fullChar | ((string[*charIndex + i] & 0b00111111) << ((charLength - i - 1) * 6));
		}
		
		*charIndex += charLength;
		return fullChar;
	}else{
		*charIndex += 1;
		return currByte;
	}
} 
uint32_t unicodeLength(char* string){
	uint32_t charIndex = 0;
	uint32_t charCount = 0;
	while(string[charIndex] != '\0'){
		getUnicode(string, &charIndex);
		charCount++;
	}

	return charCount;
}