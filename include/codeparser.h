#ifndef CODE_PARSER_H
#define CODE_PARSER_H

#include "structs.h"

void parse_and_execute(int pid, SimulationState *state);

char* resolve_variable(int pid, char* var_name, SimulationState *state);

#endif
//submission 1
