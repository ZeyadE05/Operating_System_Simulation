//
// Created by pc on 4/11/2026.
//

#ifndef OS_C_MEMORY_H
#define OS_C_MEMORY_H
#include "structs.h"
void display(const Memory* mem);
void add_process_to_memory(const char *filename, PCB *pcb, SimulationState *state);
void addToMemory(const char* name, const char* value, int index, Memory* mem);
void swap_in(const int processNo, SimulationState* state);
int count_lines(const char filename[50]);
void init_memory(Memory* mem);
void swap_out(int processNo,int upper, int lower, SimulationState* state);
int clear_range(int lower,int upper, Memory* mem);
IntPair findFreeMemory(const int size, const Memory* mem);
void clear_word(const int index, Memory* mem);
int defragment(SimulationState* state);
void make_room(int wordsNeeded, SimulationState *state);
void sync_all_pcbs_to_memory(SimulationState *state);
#endif //OS_C_MEMORY_H
//submission 1
