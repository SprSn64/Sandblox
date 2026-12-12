#include <SDL3/SDL.h>
#include <GL/glew.h>

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#ifdef _WIN32
// shitty windows deoesnt have strndup
char *strndup(const char *s, size_t n) {
	size_t len = 0;
	while(len < n && s[len]){
		len++;
	}
    
	char *p = (char *)malloc(len + 1);
	if(p){
		memcpy(p, s, len);
		p[len] = '\0';
	}
	return p;
}
#endif

char* loadTextFile(char* dir){ 
    FILE *file = fopen(dir, "r");
    if (!file){
        printf("Couldn't find %s.\n", dir);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);

    char *buffer = malloc(size + 1);
    if (!buffer){
        fclose(file);
        return NULL;
    }

    size_t readSize = fread(buffer, 1, size, file);
    buffer[readSize] = '\0';

    fclose(file);
    return buffer;
}

char* joinDirectories(char* dirA, char* dirB){
    char *output = malloc(1024); strcpy(output, dirA);

    if(dirB[0] == '.' && dirB[1] == '/')
        sprintf(output, "%s%s", dirA, dirB + 1);

    printf("%s\n", output);
    return output;
}

extern char* clientPath;
char* formatDirectory(char* dir){
    char* output = malloc(512 * sizeof(Uint8));

    int slashLoc = strcspn(dir, "/");
    char* stringPiece = malloc((slashLoc + 1) * sizeof(Uint8));
    strncpy(stringPiece, dir, slashLoc);
    stringPiece[slashLoc] = '\0';

    if(!strcmp(stringPiece, "$CLIENT")){
        sprintf(output, "%s%s", clientPath, dir + slashLoc + 1);
        printf("!-- String %s is in client\n", output);
    }else
        strcpy(output, dir);

    printf("!-- output is %s\n", output);

    free(stringPiece);

    return output;
}

uint32_t getUnicode(char* string, uint32_t* charIndex){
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
	while(string[charIndex]){
		getUnicode(string, &charIndex);
		charCount++;
	}

	return charCount;
}