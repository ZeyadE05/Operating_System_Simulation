//
// Created by pc on 4/11/2026.
//

#ifndef OS_C_PROCESS_H
#define OS_C_PROCESS_H
#include "structs.h"
void init(SimulationState* state);
void init_process_table(SimulationState *state);
void load_program(int pid, char* filename, int lower);
void store_pcb(PCB *pcb, int upper);
void load_pcb(PCB *pcb, int upper);
void check_arrivals(SimulationState *state);
void terminate_process(int pid, SimulationState *state);
void update_waiting_times(SimulationState *state);
void display_process_table(const SimulationState *state);
#endif //OS_C_PROCESS_H
//submission 1
