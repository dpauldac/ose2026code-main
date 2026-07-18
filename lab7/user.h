

#ifndef USER_H
#define USER_H
#include "types.h"
uint64 syscall(uint64 i, uint64 param);

enum { PRINTASTRING = 1, PUTACHAR = 2, GETACHAR = 3, YIELD = 4 };

void yield(void);
uint64 syscall(uint64 i, uint64 param);

void printastring(char *s);

void putachar(char c);

char getachar(void);

int main1(void);

int main2(void);
#endif
