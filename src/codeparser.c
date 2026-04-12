//
// Created by Zeyad on 12/04/2026.
//
#include "../include/codeparser.h"
#include "../include/syscalls.h"
#include "../include/structs.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

void parse_and_execute(int pid, SimulationState *state) {
    ProcessEntry *proc = &state->processTable[pid - 1];
    PCB *pcb = &proc->pcb;

    // 1. Fetch instruction [cite: 34]
    int target_index = pcb->memLower + pcb->programCounter;
    char *instruction = state->memory.memory[target_index].value;

    char instr_copy[100];
    strcpy(instr_copy, instruction);

    char *command = strtok(instr_copy, " ");
    char *arg1 = strtok(NULL, " ");
    char *arg2 = strtok(NULL, " ");

    // 2. Execute Commands
    if (strcmp(command, "print") == 0) {
        char *val = resolve_variable(pid, arg1, state);
        system_call_print(val);
    }
    else if (strcmp(command, "assign") == 0) {
        if (arg2 != NULL && strcmp(arg2, "input") == 0) {
            char input_buf[50];
            system_call_take_input(input_buf);
            system_call_write_memory(pid, arg1, input_buf, &state->memory);
        } else {
            char *val = resolve_variable(pid, arg2, state);
            system_call_write_memory(pid, arg1, val, &state->memory);
        }
    }
    else if (strcmp(command, "writeFile") == 0) {
        char *filename = resolve_variable(pid, arg1, state);
        char *data = resolve_variable(pid, arg2, state);
        system_call_write_file(filename, data);
    }
    else if (strcmp(command, "readFile") == 0) {
        char *filename = resolve_variable(pid, arg1, state);
        char file_content[50];
        system_call_read_file(filename, file_content);
        system_call_write_memory(pid, arg1, file_content, &state->memory);
    }
    else if (strcmp(command, "printFromTo") == 0) {
        int start = atoi(resolve_variable(pid, arg1, state));
        int end = atoi(resolve_variable(pid, arg2, state));
        for (int i = start; i <= end; i++) {
            char buf[12];
            snprintf(buf, sizeof(buf), "%d", i);
            system_call_print(buf);
        }
    }
    else if (strcmp(command, "semWait") == 0) {
        // Here you call your Mutex logic [cite: 75, 80]
        // If resource is busy, set pcb->state = BLOCKED
    }
    else if (strcmp(command, "semSignal") == 0) {
        // Here you call your Mutex logic to release [cite: 77, 80]
    }

    // 3. Update Program Counter [cite: 55]
    pcb->programCounter++;
}

char* resolve_variable(int pid, char* var_name, SimulationState *state) {
    if (var_name == NULL) return "";

    // Check if it's a number (literal)
    if ((*var_name >= '0' && *var_name <= '9') || (*var_name == '-' && *(var_name+1) >= '0')) {
        return var_name;
    }

    PCB *pcb = &state->processTable[pid - 1].pcb;
    int var_start = pcb->memLower + state->processTable[pid - 1].numInstructions;

    for (int i = 0; i < MAX_VARS; i++) {
        if (strcmp(state->memory.memory[var_start + i].name, var_name) == 0) {
            return state->memory.memory[var_start + i].value;
        }
    }
    return var_name;
}
