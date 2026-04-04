//
// Created by pc on 4/3/2026.
//

#ifndef OS_C_TYPES_H
#define OS_C_TYPES_H
typedef struct {
   int first;
   int second;
} IntPair;
typedef struct {
   char name[16];
   char value[50];
} MemoryWord;
typedef struct {
   MemoryWord memory[40];
   int available;
} Memory;
#endif //OS_C_TYPES_H