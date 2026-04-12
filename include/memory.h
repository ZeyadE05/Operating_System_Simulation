//
// Created by pc on 4/11/2026.
//

#ifndef OS_C_MEMORY_H
#define OS_C_MEMORY_H
#include "structs.h"
void display(const Memory* mem);
void add_process_to_memory(const char *filename, PCB *pcb, SimulationState *state);
void addToMemory(const char* name, const char* value, int index, Memory* mem);
void swap_in(const int processNo, Memory* mem);
int count_lines(const char filename[50]);
void init_memory(Memory* mem);
void swap_out(int processNo,int upper, int lower, Memory* mem);
#endif //OS_C_MEMORY_H