#ifndef UTILS_H
#define UTILS_H

char* loadTextFile(char* dir);

char* joinDirectories(char* dirA, char* dirB);
char* formatDirectory(char* dir);

uint32_t getUnicode(char* string, uint32_t* charIndex);
uint32_t unicodeLength(char* string);

#endif //UTILS_H