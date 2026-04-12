#ifndef SYSCALLS_H
#define SYSCALLS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "structs.h"
// 1. Print data on the screen
void system_call_print(const char* data);

// 2. Take text input from the user
void system_call_take_input(char* buffer);

// 3. Read the data of any file from the disk
void system_call_read_file(const char* filename, char* buffer);

// 4. Write text output to a file in the disk
void system_call_write_file(const char* filename, const char* data);

// read — needs result buffer to fill
void system_call_read_memory(int process_id, const char var_name[16], Memory* memory, char* result, int result_size);

// write — just needs the value to store, no result needed
void system_call_write_memory(int process_id, const char var_name[16], const char value[50], Memory* memory);

#endif // SYSCALLS_H