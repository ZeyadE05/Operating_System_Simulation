//
// Created by pc on 4/11/2026.
//
#include "../include/process.h"

#include <stdio.h>

#include "../include/memory.h"
#include "../include/structs.h"
#include "../include/deque.h"

void init_process_table(SimulationState* state) {
    state->readyQueue = createDeque();
    state->blockedQueue = createDeque();
    for (int i=0;i<MAX_PROCESSES;i++) {
        state->processTable[i].pid = i+1;
        state->processTable[i].arrivalTime = ARRIVAL_TIMES[i];
        state->processTable[i].burstTime = 0;
        state->processTable[i].waitingTime = 0;
        state->processTable[i].onDisk=-1;
        state->processTable[i].numInstructions = count_lines(PROGRAM_FILES[i]);
    }
}
void display_process_table(const SimulationState* state) {
    for (int i=0;i<MAX_PROCESSES;i++) {
        printf("Process %d: arrivalTime=%d, waitingTime=%d, pid=%d, numInstructions=%d\n", i, state->processTable[i].arrivalTime, state->processTable[i].waitingTime, state->processTable[i].pid,state->processTable[i].numInstructions);
    }
}
int create_process(int index,const char* filename, SimulationState* state) {
    printf("%d\n", state->processTable[index].numInstructions);
    state->processTable[index].pcb.state=READY;
    state->processTable[index].pcb.pid=state->processTable[index].pid;
    state->processTable[index].pcb.programCounter=0;
    add_process_to_memory(filename,&state->processTable[index].pcb,state);
    pushTail(state->readyQueue, state->processTable[index].pid);
    printQueue(state->readyQueue, "readyQueue");
    return 0;
}
void check_arrivals(SimulationState* state) {
    printf("clock:%d\n", state->clock);
    for (int i=0;i<MAX_PROCESSES;i++) {
        printf("process %d arrivalTime:%d current clk = %d\n", i, state->processTable[i].arrivalTime, state->clock);
        if (state->processTable[i].arrivalTime==state->clock) {
            create_process(i, PROGRAM_FILES[i], state);
            printf("process %d has arrived and is created\n", state->processTable[i].pid);
        }
    }
}
void init(SimulationState* state) {
    init_memory(&state->memory);
    init_process_table(state);
}