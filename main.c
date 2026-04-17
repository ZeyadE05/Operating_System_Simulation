#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "include/deque.h"
#include "include/memory.h"
#include "include/process.h"
#include "include/scheduler.h"
#include "include/syscalls.h"

#define SCREEN_W 1900
#define SCREEN_H  950

/* ── palette ── */
static const Color C_BG     = { 12,  14,  24, 255};
static const Color C_PANEL  = { 22,  24,  40, 255};
static const Color C_BORDER = { 55,  60,  90, 255};
static const Color C_DIM    = {130, 135, 165, 255};
static const Color C_BRIGHT = {215, 220, 255, 255};
static const Color C_ACTIVE = { 50, 130, 255, 255};
static const Color C_RUN    = {255,  80,  80, 255};
static const Color C_IDLE   = { 30,  30,  48, 255};
static const Color C_PROC[4] = {
    { 30,  30,  48, 255},
    { 60, 200,  80, 255},
    {230, 150,  40, 255},
    {190,  60, 210, 255},
};

SimulationState state;

/* ── helpers ── */
static void box(int x, int y, int w, int h, Color fill, Color border) {
    DrawRectangle(x, y, w, h, fill);
    DrawRectangleLines(x, y, w, h, border);
}
static Color dim_color(Color c, int d) {
    return (Color){c.r/d, c.g/d, c.b/d, 255};
}
static int owner_of(int idx) {
    for (int i = 0; i < MAX_PROCESSES; i++) {
        ProcessEntry *pe = &state.processTable[i];
        if (pe->onDisk != 0) continue;
        if (pe->pcb.state == FINISHED) continue;
        if (pe->pcb.memLower <= idx && idx <= pe->pcb.memUpper)
            return i + 1;
    }
    return 0;
}

/* ── restart ── */
static int  saved_quantum    = 2;
static SchedulingAlgorithm saved_algo = ROUND_ROBIN;

static void restart(bool *autoRun, bool *simDone, int *fTimer) {
    /* free old deque memory */
    freeDeque(state.readyQueue);
    freeDeque(state.userInput->blocked);
    freeDeque(state.userOutput->blocked);
    freeDeque(state.file->blocked);
    free(state.userInput);
    free(state.userOutput);
    free(state.file);

    /* free old graph (init_process_table will alloc a new one) */
    free(state.graph);
    state.graph = NULL;

    /* re-init everything */
    init(&state);
    state.algorithm     = saved_algo;
    state.quantum       = saved_quantum;
    state.clock         = 0;
    state.currentPid    = -1;
    state.finishedCount = 0;
    state.rrCounter     = 0;
    state.current_slice = 0;

    *autoRun = false;
    *simDone = false;
    *fTimer  = 0;
}

/* ── status bar ── */
static void draw_status_bar(bool paused, bool done) {
    static const char *algo_names[] = {"Round Robin", "HRRN", "MLFQ"};
    char buf[128];
    sprintf(buf, "Clock: %d   Algo: %s   Q: %d   Finished: %d/%d   [%s]",
            state.clock, algo_names[state.algorithm], state.quantum,
            state.finishedCount, MAX_PROCESSES,
            done ? "DONE" : (paused ? "PAUSED" : "RUNNING"));
    DrawRectangle(0, 0, SCREEN_W, 44, C_PANEL);
    DrawLine(0, 44, SCREEN_W, 44, C_BORDER);
    DrawText("OS SIMULATOR", 14, 12, 22, C_BRIGHT);
    DrawText(buf, 230, 14, 16, C_DIM);
}

/* ── algorithm selector ── */
static void draw_algo_panel(int x, int y) {
    DrawText("SCHEDULING ALGORITHM", x, y, 14, C_DIM);
    y += 20;
    static const char *labels[3] = {"Round Robin", "HRRN", "MLFQ"};
    for (int i = 0; i < 3; i++) {
        bool active  = (state.algorithm == (SchedulingAlgorithm)i);
        Color fill   = active ? (Color){18,50,110,255} : C_PANEL;
        Color border = active ? C_ACTIVE : C_BORDER;
        Color tc     = active ? C_BRIGHT : C_DIM;
        box(x, y + i*62, 280, 54, fill, border);
        Color badge = active ? C_ACTIVE : C_BORDER;
        DrawRectangle(x+8, y + i*62 + 10, 32, 32, badge);
        char num[4]; sprintf(num, "%d", i+1);
        DrawText(num, x+18, y + i*62 + 14, 18, active ? BLACK : C_DIM);
        DrawText(labels[i], x+50, y + i*62 + 16, 18, tc);
    }
}

/* ── quantum control — returns true if clicked up/down ── */
static void draw_quantum_control(int x, int y) {
    DrawText("QUANTUM", x, y, 14, C_DIM);
    y += 20;
    box(x, y, 280, 44, C_PANEL, C_BORDER);

    /* down button */
    box(x+8, y+8, 28, 28, C_PANEL, C_BORDER);
    DrawText("-", x+17, y+11, 20, C_BRIGHT);

    /* value */
    char qstr[8]; sprintf(qstr, "%d", state.quantum);
    DrawText(qstr, x+130, y+12, 20, C_BRIGHT);

    /* up button */
    box(x+244, y+8, 28, 28, C_PANEL, C_BORDER);
    DrawText("+", x+251, y+11, 20, C_BRIGHT);
}

/* ── restart button — returns true if clicked ── */
static bool draw_restart_button(int x, int y) {
    Vector2 mouse = GetMousePosition();
    Rectangle r   = {x, y, 280, 38};
    bool hover    = CheckCollisionPointRec(mouse, r);
    bool clicked  = hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    Color fill    = hover  ? (Color){180,40,40,255} : (Color){120,20,20,255};
    box(x, y, 280, 38, fill, (Color){255,80,80,255});
    DrawText("RESTART  [ENTER]", x+60, y+10, 16, C_BRIGHT);
    return clicked;
}

/* ── process table ── */
static void draw_process_panel(int x, int y) {
    DrawText("PROCESSES", x, y, 14, C_DIM);
    y += 20;
    static const char *slabels[] = {"READY","RUNNING","BLOCKED","FINISHED"};

    /* find max waiting time for bar scaling */
    int maxWait = 1;
    for (int i = 0; i < MAX_PROCESSES; i++)
        if (state.processTable[i].waitingTime > maxWait)
            maxWait = state.processTable[i].waitingTime;

    for (int i = 0; i < MAX_PROCESSES; i++) {
        ProcessEntry *pe = &state.processTable[i];
        bool created   = (pe->onDisk != -1);
        bool isRunning = (pe->pcb.pid == state.currentPid && state.currentPid != -1);
        Color accent   = created ? C_PROC[i+1] : C_BORDER;
        if (isRunning) accent = C_RUN;
        if (pe->pcb.state == FINISHED) accent = C_BORDER;

        int cardH = created ? 82 : 68;
        box(x, y + i*88, 280, cardH, C_PANEL, accent);

        if (!created) {
            char s[40]; sprintf(s, "P%d  (arrives t=%d)", i+1, pe->arrivalTime);
            DrawText(s, x+10, y + i*88 + 24, 14, C_BORDER);
            continue;
        }

        char l1[64], l2[64];
        sprintf(l1, "PID %d  [%s]%s", pe->pcb.pid, slabels[pe->pcb.state],
                pe->onDisk==1 ? " (disk)" : "");
        sprintf(l2, "PC:%d  Mem:[%d-%d]", pe->pcb.programCounter,
                pe->pcb.memLower, pe->pcb.memUpper);
        DrawText(l1, x+10, y + i*88 + 7,  15, accent);
        DrawText(l2, x+10, y + i*88 + 28, 12, C_DIM);

        /* waiting time label + bar */
        char wlbl[24]; sprintf(wlbl, "Wait: %d", pe->waitingTime);
        DrawText(wlbl, x+10, y + i*88 + 48, 12, C_DIM);

        int barMaxW = 200;
        int barW    = (pe->waitingTime * barMaxW) / maxWait;
        Color barColor = (pe->pcb.state == BLOCKED)   ? (Color){255,160,40,255}  :
                         (pe->pcb.state == FINISHED)   ? C_BORDER :
                         (pe->pcb.state == RUNNING)    ? C_RUN    : accent;
        DrawRectangle(x+70, y + i*88 + 50, barMaxW, 8, (Color){30,30,50,255});
        DrawRectangle(x+70, y + i*88 + 50, barW,    8, barColor);
    }
}

/* ── gantt chart ── */
static void draw_gantt(int x, int y, int panelW) {
    DrawText("CPU TIMELINE", x, y, 14, C_DIM);
    y += 20;
    int maxVisible = (panelW - 4) / 30;
    int start = (state.clock > maxVisible) ? state.clock - maxVisible : 0;
    int cellW = 30, cellH = 80;
    for (int t = start; t < state.clock; t++) {
        int pid = (t < state.graph_size) ? state.graph[t] : 0;
        int cx  = x + (t - start) * cellW;
        Color fill   = pid > 0 ? dim_color(C_PROC[pid], 2) : C_IDLE;
        Color border = pid > 0 ? C_PROC[pid] : C_BORDER;
        box(cx, y, cellW-1, cellH, fill, border);
        if (pid > 0) {
            char s[4]; sprintf(s, "P%d", pid);
            DrawText(s, cx+4, y+cellH/2-8, 14, C_PROC[pid]);
        }
        char tl[8]; sprintf(tl, "%d", t);
        DrawText(tl, cx+4, y+cellH+4, 11, C_DIM);
    }
    int lx = x + panelW - 200;
    DrawText("P1", lx,     y+cellH+22, 13, C_PROC[1]);
    DrawText("P2", lx+40,  y+cellH+22, 13, C_PROC[2]);
    DrawText("P3", lx+80,  y+cellH+22, 13, C_PROC[3]);
}

/* ── queues ── */
static void draw_queue_row(int x, int y, int w, const char *label, Deque *q, Color accent) {
    box(x, y, w, 52, C_PANEL, C_BORDER);
    DrawText(label, x+8, y+6, 12, accent);
    int cx = x + 110;
    if (q == NULL || q->head == NULL) {
        DrawText("empty", cx, y+18, 13, C_BORDER);
        return;
    }
    Node *n = q->head;
    while (n && cx < x+w-40) {
        char s[8]; sprintf(s, "P%d", n->processID);
        DrawRectangle(cx, y+14, 32, 26, dim_color(C_PROC[n->processID], 2));
        DrawRectangleLines(cx, y+14, 32, 26, C_PROC[n->processID]);
        DrawText(s, cx+6, y+20, 13, C_PROC[n->processID]);
        cx += 38;
        n = n->next;
    }
}
static void draw_queues(int x, int y, int panelW) {
    DrawText("QUEUES", x, y, 14, C_DIM);
    y += 20;
    draw_queue_row(x, y, panelW, "Ready Queue", state.readyQueue, C_ACTIVE);
    y += 60;
    char lbl[48];
    sprintf(lbl, "userInput  [%s]", state.userInput->locked  ? "LOCKED" : "free");
    draw_queue_row(x, y, panelW, lbl, state.userInput->blocked,  (Color){100,200,255,255});
    y += 60;
    sprintf(lbl, "userOutput [%s]", state.userOutput->locked ? "LOCKED" : "free");
    draw_queue_row(x, y, panelW, lbl, state.userOutput->blocked, (Color){255,200,100,255});
    y += 60;
    sprintf(lbl, "file       [%s]", state.file->locked       ? "LOCKED" : "free");
    draw_queue_row(x, y, panelW, lbl, state.file->blocked,       (Color){180,255,150,255});
}

/* ── memory panel ── */
static void draw_memory_panel(int x, int y) {
    char title[48];
    sprintf(title, "MEMORY  (%d/40 used)", 40 - state.memory.available);
    DrawText(title, x, y, 14, C_DIM);
    y += 20;
    int cellW = 250, cellH = 36;
    for (int idx = 0; idx < MEMORY_SIZE; idx++) {
        int col = idx % 2;
        int row = idx / 2;
        int cx  = x + col * (cellW + 2);
        int cy  = y + row * cellH;
        int pid    = owner_of(idx);
        Color ac   = pid > 0 ? C_PROC[pid] : C_BORDER;
        Color fill = pid > 0 ? dim_color(C_PROC[pid], 5) : (Color){18,18,32,255};
        box(cx, cy, cellW, cellH-1, fill, ac);
        char idx_s[6]; sprintf(idx_s, "%d", idx);
        DrawText(idx_s, cx+3, cy+3, 10, C_DIM);
        MemoryWord *w = &state.memory.memory[idx];
        if (w->name[0] != '\0') {
            char val[18]; strncpy(val, w->value, 16); val[16]='\0';
            char line[40]; snprintf(line, sizeof(line), "%s: %s", w->name, val);
            DrawText(line, cx+22, cy+11, 11, ac);
        } else {
            DrawText("---", cx+22, cy+11, 11, C_BORDER);
        }
    }
}

/* ── main ── */
int main(void) {
    InitWindow(SCREEN_W, SCREEN_H, "OS Simulator");
    SetTargetFPS(60);

    init(&state);  /* allocates graph inside init_process_table */
    state.algorithm     = saved_algo;
    state.quantum       = saved_quantum;
    state.clock         = 0;
    state.currentPid    = -1;
    state.finishedCount = 0;
    state.rrCounter     = 0;
    state.current_slice = 0;

    bool autoRun  = false;
    bool simDone  = false;
    int  fTimer   = 0;
    int  fInterval = 45;

    while (!WindowShouldClose()) {
        /* ── algo keys (1/2/3) → reset ── */
        if (IsKeyPressed(KEY_ONE)   && state.algorithm != ROUND_ROBIN) {
            saved_algo = ROUND_ROBIN; restart(&autoRun, &simDone, &fTimer);
        }
        if (IsKeyPressed(KEY_TWO)   && state.algorithm != HRRN) {
            saved_algo = HRRN;        restart(&autoRun, &simDone, &fTimer);
        }
        if (IsKeyPressed(KEY_THREE) && state.algorithm != MLFQ) {
            saved_algo = MLFQ;        restart(&autoRun, &simDone, &fTimer);
        }

        /* ── quantum keys (↑/↓) → reset ── */
        if (IsKeyPressed(KEY_UP) && saved_quantum < 20) {
            saved_quantum++; restart(&autoRun, &simDone, &fTimer);
        }
        if (IsKeyPressed(KEY_DOWN) && saved_quantum > 1) {
            saved_quantum--; restart(&autoRun, &simDone, &fTimer);
        }

        /* ── quantum buttons (mouse click) → reset ── */
        Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            /* down button rect: x=10+8, y=280+8, w=28, h=28  (quantum row at y=266+20=286) */
            if (CheckCollisionPointRec(mouse, (Rectangle){18, 294, 28, 28}) && saved_quantum > 1) {
                saved_quantum--; restart(&autoRun, &simDone, &fTimer);
            }
            /* up button rect */
            if (CheckCollisionPointRec(mouse, (Rectangle){254, 294, 28, 28}) && saved_quantum < 20) {
                saved_quantum++; restart(&autoRun, &simDone, &fTimer);
            }
        }

        /* ── restart (ENTER or button) ── */
        if (IsKeyPressed(KEY_ENTER) || draw_restart_button(10, 340)) {
            restart(&autoRun, &simDone, &fTimer);
        }

        if (IsKeyPressed(KEY_R)) autoRun = !autoRun;

        /* ── step ── */
        bool doStep = IsKeyPressed(KEY_SPACE);
        if (autoRun && !simDone) {
            if (++fTimer >= fInterval) { fTimer = 0; doStep = true; }
        }
        if (doStep && !simDone) {
            schedule(&state);
            display(&state.memory);
            if (state.finishedCount >= MAX_PROCESSES || state.clock >= 100)
                simDone = true;
        }

        /* ── draw ── */
        BeginDrawing();
        ClearBackground(C_BG);

        draw_status_bar(!autoRun, simDone);

        /* left column */
        draw_algo_panel(10, 56);
        draw_quantum_control(10, 266);
        /* restart button drawn again here for visual (input was handled above) */
        {
            Vector2 m = GetMousePosition();
            Rectangle r = {10, 340, 280, 38};
            bool hover  = CheckCollisionPointRec(m, r);
            Color fill  = hover ? (Color){180,40,40,255} : (Color){120,20,20,255};
            box(10, 340, 280, 38, fill, (Color){255,80,80,255});
            DrawText("RESTART  [ENTER]", 70, 350, 16, C_BRIGHT);
        }
        draw_process_panel(10, 400);

        /* middle column */
        draw_gantt(305, 56, 1060);
        draw_queues(305, 200, 1060);

        /* right column — memory */
        draw_memory_panel(1375, 56);

        DrawText("[1/2/3] Algo    [↑/↓] Quantum    [SPACE] Step    [R] Run/Pause    [ENTER] Restart    [ESC] Quit",
                 10, SCREEN_H - 24, 13, C_DIM);

        EndDrawing();
    }

    free(state.graph);
    CloseWindow();
    return 0;
}