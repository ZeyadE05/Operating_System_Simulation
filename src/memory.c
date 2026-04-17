//
// Created by pc on 4/4/2026.
//
#include "../include/memory.h"

#include "../include/structs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int is_free(int index, const Memory* mem) {
    return mem->memory[index].name[0]=='\0';
}
int count_lines(const char filename[50]) {
    FILE *file = fopen(filename,"r");
    int count=0;
    char line[100];
    while (fgets(line, sizeof(line), file) != NULL) {
        count++;
    }
    fclose(file);
    return count;
}
void init_memory(Memory* mem) {
    for (int i = 0; i < MEMORY_SIZE; i++) {
        memset(&mem->memory[i], 0, sizeof(MemoryWord));
    }
    mem->available=MEMORY_SIZE;
}
void clear_word(const int index, Memory* mem) {
    memset(&mem->memory[index], 0, sizeof(MemoryWord));
}

void display(const Memory* mem) {
    printf("---------------------------------------\n");
    for (int i = 0; i < MEMORY_SIZE; i++) {
        printf("memory[%d]: %s : %s\n", i,mem->memory[i].name, mem->memory[i].value);
    }
    printf("available=%d\n---------------------------------------\n",mem->available);
}
void addToMemory(const char* a,const char* b,int index, Memory* mem) {
    strcpy(mem->memory[index].name, a);
    strcpy(mem->memory[index].value, b);
    mem->available--;
}
int clear_range(int lower,int upper, Memory* mem) {
    for (int i=lower;i<=upper;i++) {
        clear_word(i, mem);
    }
    mem->available+=upper-lower+1;
    return upper-lower+1;
}
IntPair findFreeMemory(const int size, const Memory* mem) {
    int acc=0;
    int j=0;
    for (int i=0;i<MEMORY_SIZE;i++) {
        if (mem->memory[i].name[0]=='\0') {
            acc++;
            if (acc==size) {
                break;
            }
        }
        else {
            acc=0;
            j=i+1;
        }
    }
    if (acc==size) {
        IntPair h;
        h.first=j;
        h.second=acc+j-1;
        return h;
    }
    IntPair h;
    h.first=-1;
    h.second=-1;
    return h;
}
void make_room(int wordsNeeded, SimulationState *state) {
    if (findFreeMemory(wordsNeeded, &state->memory).first!=-1) {
        return;
    }
    int i=0;
    while (state->memory.available < wordsNeeded && i<MAX_PROCESSES) {
        if (state->processTable[i].onDisk==0) {
            swap_out(i, state->processTable[i].pcb.memUpper, state->processTable[i].pcb.memLower, state);
            printf("process with pid %d and index %d and u/l = %d:%d\n",state->processTable[i].pcb.pid,i,state->processTable[i].pcb.memUpper,state->processTable[i].pcb.memLower);
        }
        i++;
    }
    printf("before defragmentation\n");
    display(&state->memory);
    defragment(state);  // compact once after all swaps
    printf("after defragmentation\n");
    display(&state->memory);
}
void add_process_to_memory(const char *filename, PCB *pcb, SimulationState *state) {
    int noOfLines=count_lines(filename)+MAX_VARS+PCB_SIZE;
    make_room(noOfLines, state);
    printf("available %d\n", state->memory.available);
    IntPair pair = findFreeMemory(noOfLines, &state->memory);
    int lower = pair.first;
    int upper = pair.second;
    printf("upper %d lower %d\n", upper, lower);
    pcb->memUpper=upper;
    pcb->memLower=lower;
    FILE *file = fopen(filename,"r");
    char line[100];
    int i=0;
    while (fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        char name[16];
        snprintf(name, sizeof(name), "line %d", i);
        addToMemory(name,line,lower++, &state->memory);
        i++;
    }
    fclose(file);
    for (int i=0;i<MAX_VARS;i++) {
        char name[16]="uninitialized";
        addToMemory(name,"0",lower++, &state->memory);
    }
    char name[16]="pid";
    char pid[50];
    sprintf(pid, "%d", pcb->pid);
    addToMemory(name,pid,lower++, &state->memory);
    char name1[16]="programCounter";
    addToMemory(name1,"0",lower++, &state->memory);
    char name2[16]="state";
    addToMemory(name2,"READY",lower++, &state->memory);
    char name3[16]="upper_bound";
    char upper_bound[50];
    sprintf(upper_bound, "%d", pcb->memUpper);
    addToMemory(name3,upper_bound,lower++, &state->memory);
    char name4[16]="lower_bound";
    char lower_bound[50];
    sprintf(lower_bound, "%d", pcb->memLower);
    addToMemory(name4,lower_bound,lower++, &state->memory);
    printf("process %d added to memory\n", pcb->pid);
    if (lower>upper+1) {
        printf("error");
    }
    display(&state->memory);
}
void swap_out(int index,int upper, int lower, SimulationState *state) {
    Memory* mem = &state->memory;
    state->processTable[index].onDisk=1;
    printf("index %d\n",index);
    printf("process with pid %d was transferred to the disk\n",state->processTable[index].pcb.pid);
    char fileName[20];
    sprintf(fileName,"swap/%d.txt",state->processTable[index].pcb.pid);
    FILE *file = fopen(fileName,"w");
    if (file == NULL) {
        perror("fopen failed");
        return;
    }
    fprintf(file,"%d\n",upper-lower+1);
    for (int i=lower;i<=upper;i++) {
        if (strcmp(mem->memory[i].name, "programCounter")==0)
            fprintf(file,"%s:%d\n",mem->memory[i].name,state->processTable[index].pcb.programCounter);
        else if (strcmp(mem->memory[i].name, "state")==0) {
            static const char *state_str[] = {"READY","RUNNING","BLOCKED","FINISHED"};
            fprintf(file,"%s:%s\n",mem->memory[i].name,state_str[state->processTable[index].pcb.state]);
        }
        else if (strcmp(mem->memory[i].name, "upper_bound")==0)
            fprintf(file,"%s:%d\n",mem->memory[i].name,state->processTable[index].pcb.memUpper);
        else if (strcmp(mem->memory[i].name, "lower_bound")==0)
            fprintf(file,"%s:%d\n",mem->memory[i].name,state->processTable[index].pcb.memLower);
        else if (strcmp(mem->memory[i].name, "pid")==0)
            fprintf(file,"%s:%d\n",mem->memory[i].name,state->processTable[index].pcb.pid);
        else
            fprintf(file,"%s:%s\n",mem->memory[i].name,mem->memory[i].value);
    }
    fclose(file);
    clear_range(lower,upper,mem);
    display(&state->memory);
}

void sync_all_pcbs_to_memory(SimulationState *state) {
    static const char *state_str[] = {"READY","RUNNING","BLOCKED","FINISHED"};
    for (int i = 0; i < MAX_PROCESSES; i++) {
        ProcessEntry *pe = &state->processTable[i];
        if (pe->onDisk != 0) continue;
        PCB *pcb = &pe->pcb;
        int u = pcb->memUpper;
        char buf[50];

        sprintf(buf, "%d", pcb->pid);
        strcpy(state->memory.memory[u - 4].value, buf);

        sprintf(buf, "%d", pcb->programCounter);
        strcpy(state->memory.memory[u - 3].value, buf);

        strcpy(state->memory.memory[u - 2].value, state_str[pcb->state]);

        sprintf(buf, "%d", pcb->memUpper);
        strcpy(state->memory.memory[u - 1].value, buf);

        sprintf(buf, "%d", pcb->memLower);
        strcpy(state->memory.memory[u].value, buf);
    }
}

int shift_range(int lower, int gap, SimulationState * state) {
    int pid = -1;
    for (int i=lower;i<MEMORY_SIZE;i++) {
        if (strcmp(state-> memory.memory[gap+i].name,"pid")==0) {
           pid = atoi(state->memory.memory[gap+i].value);
        }
        strcpy(state->memory.memory[i].name,state->memory.memory[i+gap].name);
        strcpy(state->memory.memory[i].value,state->memory.memory[i+gap].value);
        if (strcmp(state->memory.memory[i].name,"lower_bound")==0) {
            lower = i;
            break;
        }
    }
    printf("pidddddd %d\n",pid);
    state->memory.available-=clear_range(lower+1, lower+gap, &state->memory);
    for (int i=0;i<MAX_PROCESSES;i++) {
        if (state->processTable[i].pcb.pid==pid) {
            state->processTable[i].pcb.memLower-=gap;
            state->processTable[i].pcb.memUpper-=gap;
            printf("verify: bounds in the pcb %d are u: %d and l:%d\n",state->processTable[i].pcb.pid,state->processTable[i].pcb.memLower,state->processTable[i].pcb.memUpper);
            char str1[16];
            sprintf(str1, "%d", state->processTable[i].pcb.memLower);
            strcpy(state->memory.memory[state->processTable[i].pcb.memUpper].value,str1);
            char str2[16];
            sprintf(str2, "%d", state->processTable[i].pcb.memUpper);
            strcpy(state->memory.memory[state->processTable[i].pcb.memUpper-1].value,str2);
            printf("str1 %s and str2 %s\n",str1,str2);
            return lower;
        }
    }
    printf("error in shift range");
    return -1;
}

int defragment(SimulationState *state) {
    int lower=0;
    int gap = 0;
    printf("defragment\n");
    for (int i=0;i<MEMORY_SIZE;i++) {
        if (state->memory.memory[i].name[0]=='\0') {
            gap++;
        }
        else if (gap!=0){
            printf("gap %d and lower %d\n",gap,lower);
            lower = shift_range(lower,gap,state);
            gap=0;
        }
    }
    return lower+1;
}
void swap_in(const int index, SimulationState *state) {
    Memory* mem = &state->memory;
    char fileName[20];
    sprintf(fileName,"swap/%d.txt",state->processTable[index].pcb.pid);
    FILE *file = fopen(fileName,"r");
    char line[100];
    int noOfLines=-1;
    if (fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        noOfLines=atoi(line);
    }
    make_room(noOfLines,state);
    IntPair pair = findFreeMemory(noOfLines, mem);
    printf("upper %d lower %d\n", pair.second, pair.first);
    if (pair.first!=-1) {
        int lower = pair.first;
        int upper = pair.second;
        while (upper>=lower&&fgets(line, sizeof(line), file) != NULL) {
            line[strcspn(line, "\n")] = '\0';
            char *name = strtok(line, ":");
            char *value = strtok(NULL, ":");
            printf("inside swap in %s:%s\n",name,value);
            addToMemory(name,value,lower++,mem);
        }
        printf("process %d was transferred from the swap to the memory\n", state->processTable[index].pcb.pid);
    }
    else {
        printf("error in swap in \n");
        return;
    }
    state->processTable[index].onDisk=0;
    state->processTable[index].pcb.memUpper=pair.second;
    state->processTable[index].pcb.memLower=pair.first;
    char str1[16];
    sprintf(str1, "%d", state->processTable[index].pcb.memLower);
    strcpy(state->memory.memory[state->processTable[index].pcb.memUpper].value,str1);
    char str2[16];
    sprintf(str2, "%d", state->processTable[index].pcb.memUpper);
    strcpy(state->memory.memory[state->processTable[index].pcb.memUpper-1].value,str2);
    printf("str1 %s and str2 %s\n",str1,str2);

    printf("no of lines %d\n", noOfLines);
}

/*int main(void) {
    // addToMemory("a","12",0);
    // addToMemory("b","14",1);
    // addToMemory("c","16",2);
    // display();
    // swap_out(1,2,0);
    // display();
    // swap_in(1);
    // display();
    const char fileName[50]="../programs/Program_1.txt";
    printf("lines: %d",count_lines(fileName));

    return 0;
}*/
