#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "include/memory.h"
#include "include/process.h"
SimulationState state;
void tick() {
    check_arrivals(&state);
    state.clock++;
}
void reset() {
    state.clock=0;
}
int main(void) {
    // InitWindow(800, 450, "raylib");
    // while (!WindowShouldClose()) {
    //     BeginDrawing();
    //     ClearBackground(RAYWHITE);
    //     DrawText("Hello from raylib!", 190, 200, 20, LIGHTGRAY);
    //     EndDrawing();
    // }
    // CloseWindow();
    init(&state);
    display_process_table(&state);
    display(&state.memory);
    tick();
    display(&state.memory);
    tick();
    display(&state.memory);
    tick();
    display(&state.memory);
    tick();
    display(&state.memory);
    tick();
    display(&state.memory);
    return 0;
}