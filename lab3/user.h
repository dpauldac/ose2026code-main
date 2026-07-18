
#ifndef USER_H
#define USER_H
#include "types.h"
uint64 syscall(uint64 i, uint64 param);

#define PUTCHAR 0
#define GETCHAR 1

enum { PRINTASTRING = 1, PUTACHAR = 2, GETACHAR = 3 };

uint64 syscall(uint64 i, uint64 param);

void printastring(char *s);

void putachar(char c);

char getachar(void);

int main(void);
#endif
