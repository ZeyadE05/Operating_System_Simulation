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
    for (int i = 0; i < 40; i++) {
        memset(&mem->memory[i], 0, sizeof(MemoryWord));
    }
    mem->available=40;
}
void clear_word(const int index, Memory* mem) {
    memset(&mem->memory[index], 0, sizeof(MemoryWord));
}

void display(const Memory* mem) {
    printf("---------------------------------------\n");
    for (int i = 0; i < 40; i++) {
        printf("memory[%d]: %s : %s\n", i,mem->memory[i].name, mem->memory[i].value);
    }
    printf("available=%d\n---------------------------------------\n",mem->available);
}
void addToMemory(const char* a,const char* b,int index, Memory* mem) {
    strcpy(mem->memory[index].name, a);
    strcpy(mem->memory[index].value, b);
    mem->available--;
}
void clear_range(int lower,int upper, Memory* mem) {
    for (int i=lower;i<=upper;i++) {
        clear_word(i, mem);
    }
    mem->available+=upper-lower+1;
}
IntPair findFreeMemory(const int size, const Memory* mem) {
    int acc=0;
    int j=0;
    for (int i=0;i<40;i++) {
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
void add_process_to_memory(const char *filename, PCB *pcb, SimulationState *state) {
    int noOfLines=count_lines(filename)+MAX_VARS+PCB_SIZE;
    IntPair pair = findFreeMemory(noOfLines, &state->memory);
    if (pair.first!=-1) {
        int lower = pair.first;
        int upper = pair.second;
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
        addToMemory(name3,"0",lower++, &state->memory);
        char name4[16]="lower_bound";
        char lower_bound[50];
        sprintf(lower_bound, "%d", pcb->memLower);
        addToMemory(name4,lower_bound,lower++, &state->memory);
        if (lower>upper+1) {
            printf("error");
        }
    }
    else {
        swap_out(2,state->processTable[1].pcb.memUpper,state->processTable[1].pcb.memLower,&state->memory);
        add_process_to_memory(filename, pcb, state);
    }
}
void swap_out(int processNo,int upper, int lower, Memory* mem) {
    printf("swap out %d\n", processNo);
    printf("upper %d lower %d\n", upper, lower);
    char fileName[20];
    sprintf(fileName,"swap/%d.txt",processNo);
    FILE *file = fopen(fileName,"w");
    if (file == NULL) {
        perror("fopen failed");
        return;
    }
    fprintf(file,"%d\n",upper-lower+1);
    for (int i=lower;i<=upper;i++) {
        fprintf(file,"%s:%s\n",mem->memory[i].name,mem->memory[i].value);
    }
    fclose(file);
    clear_range(lower, upper, mem);
}
int defragment() { //depends on the pcb struct
    //implementation should return the start of the free space at the end
    //should also update the lower and upper for each process's pcb that got shifted
    /*
     *possible scenarios:
     * free.
     * free
     * 0X---: process 1 code start
     * ----
     * MemoryBoundaries of process 1
     * free
     * free
     * free
     * 0X---: process 2 code start
     * --
     * ---
     * ---
     * ---
     * MemoryBoundaries
    */
    return 0;
}
void swap_in(const int processNo, Memory* mem) {
    char fileName[20];
    sprintf(fileName,"swap/%d.txt",processNo);
    FILE *file = fopen(fileName,"r");
    char line[100];
    int noOfLines=-1;
    if (fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        noOfLines=atoi(line);
    }
    IntPair pair = findFreeMemory(noOfLines, mem);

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
    }
    else {
        if (noOfLines<=mem->available) {
            int lower = defragment();
            if (40-lower<noOfLines) {
                printf("error");
                return;
            }
            while (fgets(line, sizeof(line), file) != NULL) {
                line[strcspn(line, "\n")] = '\0';
                char *name = strtok(line, ":");
                char *value = strtok(NULL, ":");
                printf("inside swap in %s:%s\n",name,value);
                addToMemory(name,value,lower++,mem);
            }
        }
        else {
        }
    }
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
