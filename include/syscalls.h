#ifndef SYSCALLS_H
#define SYSCALLS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "structs.h"
// 1. Print data on the screen (also appends to state->outputLog)
void system_call_print(const char* data, SimulationState *state);

// 2. Take text input from the user
void system_call_take_input(SimulationState *state, int pid, const char* varName);

// 3. Read the data of any file from the disk
void system_call_read_file(const char* filename, char* buffer);

// 4. Write text output to a file in the disk
void system_call_write_file(const char* filename, const char* data);

// read — needs result buffer to fill
void system_call_read_memory(int process_id, char var_name[], SimulationState *state, char *result);

// write — just needs the value to store, no result needed
void system_call_write_memory(int process_id, const char var_name[16], const char value[50], SimulationState* state);
//submission 1
#endif // SYSCALLS_H