//
// Created by pc on 4/15/2026.
//
#include <stdio.h>

#include "../include/structs.h"
#include "../include/memory.h"
#include "../include/codeparser.h"
#include "../include/deque.h"
#include "../include/scheduler.h"
#include "../include/process.h"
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
    check_arrivals(state);
    update_waiting_times(state);
    switch (state->algorithm) {
        case ROUND_ROBIN: rr_schedule(state); break;
        case HRRN:        hrrn_schedule(state); break;
        case MLFQ:        mlfq_schedule(state); break;
    }
    state->clock++;
}
void rr_schedule(SimulationState *state) {
    if (isEmpty(state->readyQueue)) {
        state->currentPid = -1;
        return;
    }

    int pid = peekHead(state->readyQueue);
    int index = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (state->processTable[i].pid == pid) { index = i; break; }
    }
    if (index == -1) { printf("error at rr_schedule\n"); return; }

    /* swap in if on disk */
    if (state->processTable[index].onDisk == 1) {
        make_room(state->processTable[index].numInstructions + MAX_VARS + PCB_SIZE, state);
        swap_in(index, state);
        state->processTable[index].onDisk = 0;
    }

    state->currentPid = pid;
    state->processTable[index].pcb.state = RUNNING;

    /* check finished before executing */
    printf("process %d is running pc=%d\n", pid, state->processTable[index].pcb.programCounter);
    if (process_finished(pid, state)) {
        popHead(state->readyQueue);
        state->processTable[index].pcb.state = FINISHED;
        state->finishedCount++;
        state->rrCounter = 0;
        printf("process %d finished\n", pid);
        swap_out(index, state->processTable[index].pcb.memUpper, state->processTable[index].pcb.memLower, state);
        state->processTable[index].pcb.memUpper = -1;
        state->processTable[index].pcb.memLower = -1;
        return;
    }

    /* record instruction in graph (clock == instruction tick) */
    if (state->clock < state->graph_size)
        state->graph[state->clock] = pid;

    /* execute one instruction */
    parse_and_execute(pid, state);
    state->rrCounter++;

    if (process_finished(pid, state)) {
        popHead(state->readyQueue);
        state->processTable[index].pcb.state = FINISHED;
        state->finishedCount++;
        state->rrCounter = 0;
        printf("process %d finished\n", pid);
        swap_out(index, state->processTable[index].pcb.memUpper, state->processTable[index].pcb.memLower, state);
        state->processTable[index].pcb.memUpper = -1;
        state->processTable[index].pcb.memLower = -1;
        return;
    }
    /* blocked during execution */
    if (state->processTable[index].pcb.state == BLOCKED) {
        state->rrCounter = 0;
        return;
    }

    /* quantum exhausted */
    if (state->rrCounter >= state->quantum) {
        state->rrCounter = 0;
        printf("process %d quantum exhausted, moved to tail\n", pid);
        popHead(state->readyQueue);
        pushTail(state->readyQueue, pid);
        state->processTable[index].pcb.state = READY;
    }
}

int hrrn_helper(SimulationState *state) {
    int bestPid = -1;
    double maxRatio = -1.0;

    for (int i = 0; i < MAX_PROCESSES; i++) {
        // Only consider processes that are actually READY
        if (state->processTable[i].pcb.state == READY) {

            // Cast to double to avoid integer division truncation
            double waitTime = (double)state->processTable[i].waitingTime;
            double burstTime = (double)state->processTable[i].burstTime;

            // Avoid division by zero if burstTime isn't initialized
            if (burstTime <= 0) burstTime = 1.0;

            double response_ratio = (waitTime + burstTime) / burstTime;

            if (response_ratio > maxRatio) {
                maxRatio = response_ratio;
                bestPid = state->processTable[i].pid;
            }
        }
    }
    return bestPid;
}

void hrrn_schedule(SimulationState *state) {
    int pid = state->currentPid;
    int index = -1;

    // 1. If no process is running, pick the best one using HRRN
    if (pid == -1) {
        pid = hrrn_helper(state);
        if (pid == -1) return; // Nothing ready
        state->currentPid = pid;
    }

    // 2. Find the index of the current (or newly picked) PID
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (state->processTable[i].pid == pid) {
            index = i;
            break;
        }
    }

    if (index == -1) { printf("error at hrrn_schedule\n"); return; }

    /* swap in if on disk */
    if (state->processTable[index].onDisk == 1) {
        make_room(state->processTable[index].numInstructions + MAX_VARS + PCB_SIZE, state);
        swap_in(index, state);
        state->processTable[index].onDisk = 0;
    }

    state->processTable[index].pcb.state = RUNNING;

    /* check finished before executing */
    if (process_finished(pid, state)) {
        state->processTable[index].pcb.state = FINISHED;
        state->finishedCount++;
        state->currentPid = -1; // Free CPU
        printf("process %d finished\n", pid);
        swap_out(index, state->processTable[index].pcb.memUpper, state->processTable[index].pcb.memLower, state);
        state->processTable[index].pcb.memUpper = -1;
        state->processTable[index].pcb.memLower = -1;
        return;
    }

    /* record instruction in graph */
    if (state->clock < state->graph_size)
        state->graph[state->clock] = pid;

    /* execute one instruction */
    parse_and_execute(pid, state);

    /* check finished after execution */
    if (process_finished(pid, state)) {
        state->processTable[index].pcb.state = FINISHED;
        state->finishedCount++;
        state->currentPid = -1; // Free CPU
        printf("process %d finished\n", pid);
        swap_out(index, state->processTable[index].pcb.memUpper, state->processTable[index].pcb.memLower, state);
        state->processTable[index].pcb.memUpper = -1;
        state->processTable[index].pcb.memLower = -1;
        return;
    }

    /* check if blocked during execution */
    if (state->processTable[index].pcb.state == BLOCKED) {
        state->currentPid = -1; // Free CPU to pick next HRRN process
        return;
    }
}

void mlfq_schedule(SimulationState *state) {

}