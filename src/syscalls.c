#include <stdio.h>
#include <string.h>
#include "../include/structs.h"
// Requirement 1: Print data on the screen
void system_call_print(const char* data, SimulationState *state) {
    printf("%s\n", data);
    int slot = state->outputCount % MAX_OUTPUT_LINES;
    strncpy(state->outputLog[slot], data, MAX_OUTPUT_LINE_LEN - 1);
    state->outputLog[slot][MAX_OUTPUT_LINE_LEN - 1] = '\0';
    state->outputPid[slot] = state->currentPid;
    state->outputCount++;
}

// Requirement 2: Take text input from the user (GUI version)
void system_call_take_input(SimulationState *state, int pid, const char* varName) {
    printf("Please enter a value: "); 
    state->inputActive = 1;
    state->inputTargetPid = pid;
    strncpy(state->inputTargetVar, varName, 15);
    state->inputTargetVar[15] = '\0';
    state->inputBuffer[0] = '\0'; // Clear buffer
    printf("Process %d requesting input for variable %s via GUI\n", pid, varName);
}
// Requirement 3: Read the data of any file from the disk
void system_call_read_file(const char* filename, char* buffer) {
    FILE *file = fopen(filename, "r"); 
    
    if (file == NULL) {
        printf("Error: Could not find file %s\n", filename);
        buffer[0] = '\0'; 
        return;
    }
    
    if (fgets(buffer, 50, file) != NULL) {
        buffer[strcspn(buffer, "\n")] = 0; 
    }

    fclose(file);
}

// Requirement 4: Write text output to a file in the disk
void system_call_write_file(const char* filename, const char* data) {
    FILE *file = fopen(filename, "w"); 
    
    if (file == NULL) {
        printf("Error: Could not create file %s\n", filename);
        return;
    }

    fprintf(file, "%s\n", data);
    fclose(file);
}

// Requirement 5: Reading data from memory
void system_call_read_memory(int process_id, const char var_name[], SimulationState *state, char *result) {
    Memory* memory = &state->memory;
    for (int i = 0; i<MAX_PROCESSES;i++) {
        if (state->processTable[i].pid==process_id) {
            if (state->processTable[i].onDisk==1) {
                printf("Error the process is on disk");
                result[0] = '\0';   
                return;
            }
            if (state->processTable[i].onDisk==-1) {
                printf("process may have not arrived");
                return;
            }
            PCB* pcb = &state->processTable[i].pcb;
            for (int j = pcb->memUpper-7; j <= pcb->memUpper-5; j++) {
                if (strcmp(memory->memory[j].name, var_name) == 0) {
                    strcpy(result,memory->memory[j].value);
                    return;
                }
            }
            printf("error: variable not found");
            return;
        }
    }
    printf("error: process not found");
}

// Requirement 6: Writing data to memory
void system_call_write_memory(int process_id, const char var_name[16], const char value[50], SimulationState* state) {
    Memory* memory = &state->memory;
    for (int i = 0; i<MAX_PROCESSES;i++) {
        if (state->processTable[i].pid==process_id) {
            if (state->processTable[i].onDisk==1) {
                printf("Error the process is on disk");
                return;
            }
            if (state->processTable[i].onDisk==-1) {
                printf("process may have not arrived");
                return;
            }
            PCB* pcb = &state->processTable[i].pcb;
            for (int j = pcb->memUpper-7; j <= pcb->memUpper-5; j++) {
                if (strcmp(memory->memory[j].name, var_name) == 0) {
                    strcpy(memory->memory[j].value, value);
                    printf("Memory updated\n");
                    return;
                }
            }
            for (int j = pcb->memUpper-7; j <= pcb->memUpper-5; j++) {
                if (strcmp(memory->memory[j].name, "uninitialized") == 0) {
                    strcpy(memory->memory[j].name, var_name);
                    strcpy(memory->memory[j].value, value);
                    printf("Memory updated\n");
                    return;
                }
            }
        }
    }
    printf("error: variable/process not found");
    //submission 1
}