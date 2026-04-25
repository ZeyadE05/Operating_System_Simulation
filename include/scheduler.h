//
// Created by pc on 4/15/2026.
//

#ifndef OS_C_SCHEDULER_H
#define OS_C_SCHEDULER_H
#include "structs.h"

void schedule(SimulationState *state);
void rr_schedule(SimulationState * state);
void hrrn_schedule(SimulationState * state);
void mlfq_schedule(SimulationState * state);
int process_finished(int pid, SimulationState *state);
void printMlfq(MLFQueues *mlfq);
#endif //OS_C_SCHEDULER_H
//submission 1
