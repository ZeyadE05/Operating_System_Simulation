#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "include/types.h"
Memory mem;
void display() {
    for (int i = 0; i < 40; i++) {
        printf("m[%d]: %s : %s\n", i,mem.memory[i].name, mem.memory[i].value);
    }
}
void addToMemory(char a[16],char b[50],int index) {
    strcpy(mem.memory[index].name, a);
    strcpy(mem.memory[index].value, b);
}
int main(void) {
    addToMemory("a","12",0);
    display();
    InitWindow(800, 450, "raylib");
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Hello from raylib!", 190, 200, 20, LIGHTGRAY);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}