#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "include/memory.h"
#include "include/process.h"
#include "include/scheduler.h"
#include "include/syscalls.h"

#define SCREEN_W 1400
#define SCREEN_H  900

/* ── palette ────────────────────────────────── */
static const Color C_BG      = { 12,  14,  24, 255};
static const Color C_PANEL   = { 22,  24,  40, 255};
static const Color C_BORDER  = { 55,  60,  90, 255};
static const Color C_DIM     = {130, 135, 165, 255};
static const Color C_BRIGHT  = {215, 220, 255, 255};
static const Color C_ACTIVE  = { 50, 130, 255, 255};
static const Color C_RUN     = {255,  80,  80, 255};
static const Color C_PROC[3] = {
    { 60, 200,  80, 255},  /* P1 – green  */
    {230, 150,  40, 255},  /* P2 – orange */
    {190,  60, 210, 255},  /* P3 – purple */
};

SimulationState state;

/* ── helpers ─────────────────────────────────── */
static void box(int x, int y, int w, int h, Color fill, Color border) {
    DrawRectangle(x, y, w, h, fill);
    DrawRectangleLines(x, y, w, h, border);
}

static Color dim_color(Color c, int divisor) {
    return (Color){c.r / divisor, c.g / divisor, c.b / divisor, 255};
}

/* returns process table index that owns memory word idx, -1 if none */
static int owner_of(int idx) {
    for (int i = 0; i < MAX_PROCESSES; i++) {
        ProcessEntry *pe = &state.processTable[i];
        if (pe->onDisk != 0) continue;                     /* not in memory */
        if (pe->pcb.state == FINISHED) continue;
        if (pe->pcb.memLower <= idx && idx <= pe->pcb.memUpper)
            return i;
    }
    return -1;
}

/* ── algorithm selector panel ────────────────── */
static void draw_algo_panel(int x, int y) {
    DrawText("SCHEDULING ALGORITHM", x, y, 15, C_DIM);
    y += 22;

    static const char *labels[3] = {"Round Robin", "HRRN", "MLFQ"};
    for (int i = 0; i < 3; i++) {
        bool active    = (state.algorithm == (SchedulingAlgorithm)i);
        Color fill     = active ? (Color){18, 50, 110, 255} : C_PANEL;
        Color border   = active ? C_ACTIVE : C_BORDER;
        Color txtColor = active ? C_BRIGHT : C_DIM;

        box(x, y + i * 68, 350, 58, fill, border);

        /* number badge */
        Color badgeFill = active ? C_ACTIVE : C_BORDER;
        DrawRectangle(x + 10, y + i * 68 + 11, 34, 34, badgeFill);
        char num[4];
        sprintf(num, "%d", i + 1);
        DrawText(num, x + 21, y + i * 68 + 16, 20, active ? BLACK : C_DIM);

        DrawText(labels[i], x + 56, y + i * 68 + 18, 20, txtColor);
    }
}

/* ── process table panel ─────────────────────── */
static void draw_process_panel(int x, int y) {
    DrawText("PROCESSES", x, y, 15, C_DIM);
    y += 22;

    static const char *state_labels[] = {"READY", "RUNNING", "BLOCKED", "FINISHED"};
    for (int i = 0; i < MAX_PROCESSES; i++) {
        ProcessEntry *pe   = &state.processTable[i];
        bool created       = (pe->onDisk != -1);
        bool isRunning     = (pe->pcb.pid == state.currentPid && state.currentPid != -1);

        Color accent = C_BORDER;
        if (created) accent = C_PROC[i];
        if (isRunning) accent = C_RUN;
        if (pe->pcb.state == FINISHED) accent = C_BORDER;

        box(x, y + i * 82, 350, 72, C_PANEL, accent);

        if (!created) {
            char waiting[32];
            sprintf(waiting, "P%d  (arrives at t=%d)", i + 1, pe->arrivalTime);
            DrawText(waiting, x + 12, y + i * 82 + 26, 15, C_BORDER);
            continue;
        }

        char line1[64], line2[64];
        sprintf(line1, "PID %d  [%s]%s", pe->pcb.pid,
                state_labels[pe->pcb.state],
                pe->onDisk == 1 ? "  (on disk)" : "");
        sprintf(line2, "PC:%d  Mem:[%d-%d]  Wait:%d",
                pe->pcb.programCounter,
                pe->pcb.memLower, pe->pcb.memUpper,
                pe->waitingTime);

        DrawText(line1, x + 12, y + i * 82 + 10, 17, accent);
        DrawText(line2, x + 12, y + i * 82 + 36, 13, C_DIM);
    }
}

/* ── memory grid panel ───────────────────────── */
static void draw_memory_panel(int x, int y, int panelW) {
    char title[64];
    sprintf(title, "MEMORY  (%d / 40 words used)", 40 - state.memory.available);
    DrawText(title, x, y, 15, C_DIM);
    y += 22;

    int cols  = 5;
    int cellW = panelW / cols;
    int cellH = 78;

    for (int idx = 0; idx < MEMORY_SIZE; idx++) {
        int col = idx % cols;
        int row = idx / cols;
        int cx  = x + col * cellW;
        int cy  = y + row * cellH;

        int owner      = owner_of(idx);
        Color accent   = (owner >= 0) ? C_PROC[owner] : C_BORDER;
        Color fill     = (owner >= 0) ? dim_color(C_PROC[owner], 5) : (Color){18, 18, 32, 255};

        box(cx, cy, cellW - 2, cellH - 2, fill, accent);

        /* index badge */
        char idx_s[8];
        sprintf(idx_s, "%d", idx);
        DrawText(idx_s, cx + 4, cy + 3, 11, C_DIM);

        MemoryWord *w = &state.memory.memory[idx];
        if (w->name[0] != '\0') {
            DrawText(w->name, cx + 4, cy + 18, 14, accent);
            /* truncate value to avoid overflow */
            char val[22];
            strncpy(val, w->value, 20);
            val[20] = '\0';
            DrawText(val, cx + 4, cy + 40, 12, C_DIM);
        } else {
            DrawText("empty", cx + 4, cy + 30, 12, C_BORDER);
        }
    }
}

/* ── top status bar ──────────────────────────── */
static void draw_status_bar(bool paused, bool done) {
    char buf[128];
    const char *mode = done ? "DONE" : (paused ? "PAUSED" : "RUNNING");
    static const char *algo_names[] = {"Round Robin", "HRRN", "MLFQ"};
    sprintf(buf, "Clock: %d   Algo: %s   Finished: %d/%d   [%s]",
            state.clock, algo_names[state.algorithm],
            state.finishedCount, MAX_PROCESSES, mode);

    DrawRectangle(0, 0, SCREEN_W, 44, C_PANEL);
    DrawLine(0, 44, SCREEN_W, 44, C_BORDER);
    DrawText("OS SIMULATOR", 16, 12, 22, C_BRIGHT);
    DrawText(buf, 220, 14, 16, C_DIM);
}

/* ── main ────────────────────────────────────── */
int main(void) {
    InitWindow(SCREEN_W, SCREEN_H, "OS Simulator");
    SetTargetFPS(60);

    init(&state);
    state.algorithm    = ROUND_ROBIN;
    state.quantum      = 2;
    state.clock        = 0;
    state.currentPid   = -1;
    state.finishedCount = 0;
    state.rrCounter    = 0;

    bool autoRun  = false;
    bool simDone  = false;
    int  fTimer   = 0;
    int  fInterval = 45; /* frames between auto-steps (~0.75 s at 60 fps) */

    while (!WindowShouldClose()) {
        /* ── input ─────────────────────────── */
        if (IsKeyPressed(KEY_ONE))   state.algorithm = ROUND_ROBIN;
        if (IsKeyPressed(KEY_TWO))   state.algorithm = HRRN;
        if (IsKeyPressed(KEY_THREE)) state.algorithm = MLFQ;
        if (IsKeyPressed(KEY_R))     autoRun = !autoRun;

        bool doStep = IsKeyPressed(KEY_SPACE);

        if (autoRun && !simDone) {
            fTimer++;
            if (fTimer >= fInterval) { fTimer = 0; doStep = true; }
        }

        if (doStep && !simDone) {
            check_arrivals(&state);
            schedule(&state);
            state.clock++;
            display(&state.memory);
            if (state.finishedCount >= MAX_PROCESSES || state.clock >= 100)
                simDone = true;
        }

        /* ── draw ──────────────────────────── */
        BeginDrawing();
        ClearBackground(C_BG);

        draw_status_bar(!autoRun, simDone);

        /* left column */
        draw_algo_panel(20, 60);
        draw_process_panel(20, 310);

        /* memory — right column */
        int memX  = 400;
        int memW  = SCREEN_W - memX - 16;
        draw_memory_panel(memX, 56, memW);

        /* controls hint */
        DrawText("[1/2/3] Switch algo    [SPACE] Step    [R] Run/Pause    [ESC] Quit",
                 20, SCREEN_H - 26, 13, C_DIM);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}