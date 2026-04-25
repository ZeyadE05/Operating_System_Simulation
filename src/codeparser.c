//
// Created by Zeyad on 12/04/2026.
//
#include "../include/syscalls.h"
#include "../include/structs.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "../include/deque.h"
#include "../include/process.h"

char* resolve_variable(int pid, char* var_name, SimulationState *state);

void parse_and_execute(int pid, SimulationState *state) {
    update_waiting_times(state);
    ProcessEntry *proc;
    int onDisk=-1;
    for (int i=0;i<MAX_PROCESSES;i++) {
        if (state->processTable[i].pid==pid) {
            proc = &state->processTable[i];
            onDisk = proc->onDisk;
        }
    }
    if (onDisk!=0) {
        printf("Error the process is on disk");
        return;
    }
    PCB *pcb = &proc->pcb;

    // 1. Fetch instruction [cite: 34]
    int target_index = pcb->memLower + pcb->programCounter;
    char *instruction = state->memory.memory[target_index].value;

    char instr_copy[100];
    strcpy(instr_copy, instruction);

    char *command = strtok(instr_copy, " ");
    char *arg1 = strtok(NULL, " ");
    char *arg2 = strtok(NULL, " ");
    printf("raw instruction %s ",instruction);
    printf("executing: %s %s %s\n", command, arg1, arg2);
    // 2. Execute Commands
    if (strcmp(command, "print") == 0) {
        char *val = resolve_variable(pid, arg1, state);
        system_call_print(val, state);
    }
    else if (strcmp(command, "assign") == 0) {
        if (arg2 != NULL && strcmp(arg2, "input") == 0) {
            system_call_take_input(state, pid, arg1);
        } else if (arg2 != NULL && strcmp(arg2, "readFile") == 0) {
            char *arg3 = strtok(NULL, " ");
            char *filename = resolve_variable(pid, arg3, state);
            char file_content[50];
            system_call_read_file(filename, file_content);
            system_call_write_memory(pid, arg1, file_content, state);
        } else {
            char *val = resolve_variable(pid, arg2, state);
            system_call_write_memory(pid, arg1, val, state);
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
        system_call_write_memory(pid, arg1, file_content, state);
    }
    else if (strcmp(command, "printFromTo") == 0) {
        printf("-1-1-1-1-1-1-1-1-1-1-1-1-1\n");
        char *startVal = resolve_variable(pid, arg1, state);
        char *endVal   = resolve_variable(pid, arg2, state);
        int start = atoi(startVal);
        int end   = atoi(endVal);
        printf("[OS] P%d printFromTo: %s(%d) to %s(%d)\n", pid, arg1, start, arg2, end);
        for (int i = start; i <= end; i++) {
            char buf[12];
            snprintf(buf, sizeof(buf), "%d", i);
            system_call_print(buf, state);
        }
    }
    else if (strcmp(command, "semWait") == 0) {
        if (strcmp(arg1, "userInput") ==0) {
            if (state->userInput->locked==0 && isEmpty(state->userInput->blocked)) {
                state->userInput->locked=1;
                state->userInput->owner_pid=pid;
            }
            else {
                if (state->algorithm == ROUND_ROBIN) {
                    popHead(state->readyQueue);
                }
                // else {
                //     for (int i=0;i<MAX_PROCESSES;i++) {
                //         if (state->processTable[i].pid==pid) {
                //             int pid = popHead(state->mlfq->queues[state->processTable[i].mlfqLevel]->queue);
                //             printf("popped %d from mlfq queue level = %d\n",pid,state->processTable[i].mlfqLevel);
                //         }
                //     }
                // }
                pushTail(state->userInput->blocked, pid);
                pcb->state=BLOCKED;
            }
        }else if (strcmp(arg1, "userOutput") ==0) {
            if (state->userOutput->locked==0 && isEmpty(state->userOutput->blocked)) {
                state->userOutput->locked=1;
                state->userOutput->owner_pid=pid;
            }
            else {
                if (state->algorithm == ROUND_ROBIN) popHead(state->readyQueue);
                // else {
                //     for (int i=0;i<MAX_PROCESSES;i++) {
                //         if (state->processTable[i].pid==pid) {
                //             popHead(state->mlfq->queues[state->processTable[i].mlfqLevel]->queue);
                //         }
                //     }
                // }
                pushTail(state->userOutput->blocked, pid);
                pcb->state=BLOCKED;
            }
        }else if (strcmp(arg1, "file") ==0) {
            if (state->file->locked==0 && isEmpty(state->file->blocked)) {
                state->file->locked=1;
                state->file->owner_pid=pid;
            }
            else {
                if (state->algorithm == ROUND_ROBIN) popHead(state->readyQueue);
                // else {
                //     for (int i=0;i<MAX_PROCESSES;i++) {
                //         if (state->processTable[i].pid==pid) {
                //             popHead(state->mlfq->queues[state->processTable[i].mlfqLevel]->queue);
                //         }
                //     }
                // }
                pushTail(state->file->blocked, pid);
                pcb->state=BLOCKED;
            }
        }
    }
    else if (strcmp(command, "semSignal") == 0) {
        if (strcmp(arg1, "userInput") ==0) {
            if (!isEmpty(state->userInput->blocked)) {
                int next_pid = popHead(state->userInput->blocked);
                printf("popped %d from userInput queue\n",next_pid);
                for (int i=0;i<MAX_PROCESSES;i++) {
                    if (state->processTable[i].pid==next_pid) {
                        state->processTable[i].pcb.state = READY;
                        if (state->algorithm == MLFQ) {
                            /* pushTail(state->mlfq->queues[state->processTable[i].mlfqLevel]->queue, next_pid); // Original: keep at same level */
                            state->processTable[i].mlfqLevel = 0; 
                            pushTail(state->mlfq->queues[0]->queue, next_pid);
                        } else if (state->algorithm == ROUND_ROBIN)
                            pushTail(state->readyQueue, next_pid);
                    }
                }
                state->userInput->owner_pid=next_pid;
            } else {
                state->userInput->locked = 0;
            }

        }
        else if (strcmp(arg1, "userOutput") ==0) {
            if (!isEmpty(state->userOutput->blocked)) {
                int next_pid = popHead(state->userOutput->blocked);
                for (int i=0;i<MAX_PROCESSES;i++) {
                    if (state->processTable[i].pid==next_pid) {
                        state->processTable[i].pcb.state = READY;
                        if (state->algorithm == MLFQ) {
                            /* pushTail(state->mlfq->queues[state->processTable[i].mlfqLevel]->queue, next_pid); // Original: keep at same level */
                            state->processTable[i].mlfqLevel = 0; 
                            pushTail(state->mlfq->queues[0]->queue, next_pid);
                        } else if (state->algorithm == ROUND_ROBIN)
                            pushTail(state->readyQueue, next_pid);
                    }
                }
                state->userOutput->owner_pid=next_pid;
            } else {
                state->userOutput->locked = 0;
            }

        }else if (strcmp(arg1, "file") ==0) {
            if (!isEmpty(state->file->blocked)) {
                int next_pid = popHead(state->file->blocked);
                for (int i=0;i<MAX_PROCESSES;i++) {
                    if (state->processTable[i].pid==next_pid) {
                        state->processTable[i].pcb.state = READY;
                        if (state->algorithm == MLFQ) {
                            /* pushTail(state->mlfq->queues[state->processTable[i].mlfqLevel]->queue, next_pid); // Original: keep at same level */
                            state->processTable[i].mlfqLevel = 0; 
                            pushTail(state->mlfq->queues[0]->queue, next_pid);
                        } else if (state->algorithm == ROUND_ROBIN)
                            pushTail(state->readyQueue, next_pid);
                    }
                }
                state->file->owner_pid=next_pid;
            } else {
                state->file->locked = 0;
            }

        }

    }

    // 3. Update Program Counter [cite: 55]
    pcb->programCounter++;
    }

char* resolve_variable(int pid, char* var_name, SimulationState *state) {
    if (var_name == NULL) return "";

    // 1. Check if it's a literal number
    if ((*var_name >= '0' && *var_name <= '9') || (*var_name == '-' && *(var_name+1) >= '0')) {
        return var_name;
    }

    int proc_idx = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (state->processTable[i].pid == pid) { proc_idx = i; break; }
    }
    if (proc_idx == -1) return var_name;

    PCB *pcb = &state->processTable[proc_idx].pcb;
    
    // 2. Targeted search: Variables are usually at memUpper-7 to memUpper-5
    for (int j = pcb->memUpper - 7; j <= pcb->memUpper - 5; j++) {
        if (j >= pcb->memLower && j <= pcb->memUpper) {
            if (strcmp(state->memory.memory[j].name, var_name) == 0) {
                return state->memory.memory[j].value;
            }
        }
    }

    // 3. Fallback search: Scan the entire process memory block just in case
    for (int j = pcb->memLower; j <= pcb->memUpper; j++) {
        if (strcmp(state->memory.memory[j].name, var_name) == 0) {
            return state->memory.memory[j].value;
        }
    }

    return var_name;
}
