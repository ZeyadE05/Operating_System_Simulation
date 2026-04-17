//
// Created by pc on 4/11/2026.
//
#include "../include/process.h"

#include <stdio.h>
#include <stdlib.h>

#include "../include/memory.h"
#include "../include/structs.h"
#include "../include/deque.h"
void initMutex(Mutex *m) {
    m->locked = 0;
    m->blocked = createDeque();
}
void init_process_table(SimulationState* state) {
    int sum = 0;
    for (int i=0;i<MAX_PROCESSES;i++) {
        state->processTable[i].pid = i+1;
        state->processTable[i].arrivalTime = ARRIVAL_TIMES[i];
        state->processTable[i].burstTime = 0;
        state->processTable[i].waitingTime = 0;
        state->processTable[i].onDisk=-1;
        state->processTable[i].numInstructions = count_lines(PROGRAM_FILES[i]);
        sum+=state->processTable[i].numInstructions;
    }
    state->graph = calloc(200, sizeof(int));
    state->graph_size = 200;
    state->current_slice = 0;
}
void update_waiting_times(SimulationState *state) {
    for (int i = 0; i < MAX_PROCESSES; i++) {
        ProcessEntry *pe = &state->processTable[i];
        if (pe->onDisk == -1) continue;  // not created yet
        if (pe->pcb.state == READY)      // only ready processes wait
            pe->waitingTime++;
    }
}


void display_process_table(const SimulationState* state) {
    for (int i=0;i<MAX_PROCESSES;i++) {
        printf("Process %d: arrivalTime=%d, waitingTime=%d, pid=%d, numInstructions=%d, onDisk=%d\n", i, state->processTable[i].arrivalTime, state->processTable[i].waitingTime, state->processTable[i].pid,state->processTable[i].numInstructions, state->processTable[i].onDisk);
    }
}
int create_process(int index,const char* filename, SimulationState* state) {
    printf("%d\n", state->processTable[index].numInstructions);
    state->processTable[index].pcb.state=READY;
    state->processTable[index].pcb.pid=state->processTable[index].pid;
    state->processTable[index].pcb.programCounter=0;
    add_process_to_memory(filename,&state->processTable[index].pcb,state);
    state->processTable[index].onDisk=0;
    pushTail(state->readyQueue, state->processTable[index].pid);
    printQueue(state->readyQueue, "readyQueue");
    return 0;
}
void check_arrivals(SimulationState* state) {
    printf("clock:%d\n", state->clock);
    for (int i=0;i<MAX_PROCESSES;i++) {
        printf("process %d arrivalTime:%d current clk = %d\n", i, state->processTable[i].arrivalTime, state->clock);
        if (state->processTable[i].arrivalTime == state->clock && state->processTable[i].onDisk == -1) {
            create_process(i, PROGRAM_FILES[i], state);
            printf("process %d has arrived and is created\n", state->processTable[i].pid);
        }
    }
}
void init(SimulationState* state) {
    state->readyQueue = createDeque();
    state->userInput  = malloc(sizeof(Mutex));
    state->userOutput = malloc(sizeof(Mutex));
    state->file       = malloc(sizeof(Mutex));
    initMutex(state->userInput);
    initMutex(state->userOutput);
    initMutex(state->file);
    init_memory(&state->memory);
    init_process_table(state);
}