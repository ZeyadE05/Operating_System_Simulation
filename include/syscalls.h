#ifndef SYSCALLS_H
#define SYSCALLS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "memory.h" 

// 1. Print data on the screen
void system_call_print(const char* data);

// 2. Take text input from the user
void system_call_take_input(char* buffer);

// 3. Read the data of any file from the disk
void system_call_read_file(const char* filename, char* buffer);

// 4. Write text output to a file in the disk
void system_call_write_file(const char* filename, const char* data);

// 5. Reading data from memory
char* system_call_read_memory(int process_id, const char* var_name);

// 6. Writing data to memory
void system_call_write_memory(int process_id, const char* var_name, const char* value);

#endif // SYSCALLS_H