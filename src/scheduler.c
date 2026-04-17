//
// Created by pc on 4/15/2026.
//
#include <stdio.h>

#include "../include/structs.h"
#include "../include/memory.h"
#include "../include/codeparser.h"
#include "../include/deque.h"
#include "../include/scheduler.h"
int process_finished(int pid, SimulationState *state) {
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (state->processTable[i].pid == pid) {
            return state->processTable[i].pcb.programCounter >= state->processTable[i].numInstructions;
        }
    }
    return 0;
}

void schedule(SimulationState *state) {
    sync_all_pcbs_to_memory(state);
    switch (state->algorithm) {
        case ROUND_ROBIN: rr_schedule(state); break;
        case HRRN:        hrrn_schedule(state); break;
        case MLFQ:        mlfq_schedule(state); break;
    }
}
void rr_schedule(SimulationState *state) {
    if (isEmpty(state->readyQueue)) return;

    int pid = peekHead(state->readyQueue);
    int index=-1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (state->processTable[i].pid==pid) {
            index=i;
            break;
        }
    }
    if (index==-1) {
        printf("error at rr_schedule:");
        return;
    }
    // swap in if on disk
    if (state->processTable[index].onDisk == 1) {
        make_room(state->processTable[index].numInstructions + MAX_VARS + PCB_SIZE, state);
        swap_in(index, state);
        state->processTable[index].onDisk = 0;
    }

    state->currentPid = pid;
    state->processTable[index].pcb.state = RUNNING;

    // execute quantum instructions
    for (int i = 0; i < state->quantum; i++) {
        // check if process finished
        printf("process %d is running pc=%d\n", pid,state->processTable[index].pcb.programCounter);
        if (process_finished(pid, state)) {
            popHead(state->readyQueue);
            state->processTable[index].pcb.state = FINISHED;
            state->finishedCount++;
            printf("process %d finished\n", pid);
            swap_out(index,state->processTable[index].pcb.memUpper,state->processTable[index].pcb.memLower,state);
            return;
        }
        state->graph[state->current_slice]=state->processTable[index].pid;
        state->current_slice++;
        // check if process got blocked mid quantum
        if (state->processTable[index].pcb.state == BLOCKED) {
            popHead(state->readyQueue);
            return;
        }

        parse_and_execute(pid, state);
    }

    printf("graph ->[");
    for (int i=0;i<state->graph_size;i++) {
        printf("%d ",state->graph[i]);
    }
    printf("]\n");
    // quantum exhausted, move to tail
    if (state->processTable[index].pcb.state == RUNNING) {
        printf("process %d was moved to the tail of the ready queue quantum exhausted\n", pid);
        popHead(state->readyQueue);
        pushTail(state->readyQueue, pid);
        state->processTable[index].pcb.state = READY;
    }

}
void hrrn_schedule(SimulationState *state) {

}
void mlfq_schedule(SimulationState *state) {

}