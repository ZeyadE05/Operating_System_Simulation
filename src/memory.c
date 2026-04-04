//
// Created by pc on 4/4/2026.
//
#include "../include/types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Memory mem;
void init_memory() {
    for (int i = 0; i < 40; i++) {
        memset(&mem.memory[i], 0, sizeof(MemoryWord));
    }
    mem.available=40;
}
void clear_word(const int index) {
    memset(&mem.memory[index], 0, sizeof(MemoryWord));
}

void display() {
    for (int i = 0; i < 40; i++) {
        printf("memory[%d]: %s : %s\n", i,mem.memory[i].name, mem.memory[i].value);
    }
}
void addToMemory(char a[16],char b[50],int index) {
    strcpy(mem.memory[index].name, a);
    strcpy(mem.memory[index].value, b);

}
void clear_range(int lower,int upper) {
    for (int i=lower;i<=upper;i++) {
        clear_word(i);
    }
    mem.available+=upper-lower+1;
}
IntPair findFreeMemory(const int size) {
    int acc=0;
    int j=0;
    for (int i=0;i<40;i++) {
        if (mem.memory[i].name[0]=='\0') {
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
void swap_out(int processNo,int upper, int lower) {
    char fileName[10];
    sprintf(fileName,"%d.txt",processNo);
    FILE *file = fopen(fileName,"w");
    fprintf(file,"%d\n",upper-lower+2);
    for (int i=lower;i<=upper;i++) {
        fprintf(file,"%s:%s\n",mem.memory[i].name,mem.memory[i].value);
    }
    fclose(file);
    clear_range(lower,upper);
}
int defragment() {
    //implementation
    return 0;
}
void swap_in(int processNo) {
    char fileName[10];
    sprintf(fileName,"%d.txt",processNo);
    FILE *file = fopen(fileName,"r");
    char line[100];
    int noOfLines=-1;
    if (fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        noOfLines=atoi(line);
    }
    IntPair pair = findFreeMemory(noOfLines);

    if (pair.first!=-1) {
        int lower = pair.first;
        int upper = pair.second;
        while (upper>=lower&&fgets(line, sizeof(line), file) != NULL) {
            line[strcspn(line, "\n")] = '\0';
            char *name = strtok(line, ":");
            char *value = strtok(NULL, ":");
            printf("inside swap in %s:%s\n",name,value);
            addToMemory(name,value,lower++);
        }
    }
    else {
        if (noOfLines<=mem.available) {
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
                addToMemory(name,value,lower++);
            }
        }
    }
    printf("no of lines %d\n", noOfLines);

}

int main(void) {
    addToMemory("a","12",0);
    addToMemory("b","14",1);
    addToMemory("c","16",2);
    display();
    swap_out(1,2,0);
    display();
    swap_in(1);
    display();
    return 0;
}
