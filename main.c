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
    state.algorithm     = saved_algo;
    init(&state);
    state.quantum       = saved_quantum;
    state.clock         = 0;
    state.currentPid    = -1;
    state.finishedCount = 0;
    state.rrCounter     = 0;
    state.mlfqCounter   = 0;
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

/* ── quantum control ── */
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

/* ── restart button ── */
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
        sprintf(l1, "PID %d  [%s]%s", pe->pcb.pid, slabels[pe->pcb.state], pe->onDisk==1 ? " (disk)" : "");
        sprintf(l2, "PC:%d  Mem:[%d-%d]", pe->pcb.programCounter, pe->pcb.memLower, pe->pcb.memUpper);
        DrawText(l1, x+10, y + i*88 + 7,  15, accent);
        DrawText(l2, x+10, y + i*88 + 28, 12, C_DIM);

        char wlbl[24]; sprintf(wlbl, "Wait: %d", pe->waitingTime);
        DrawText(wlbl, x+10, y + i*88 + 48, 12, C_DIM);

        int barMaxW = 200;
        int barW    = (pe->waitingTime * barMaxW) / maxWait;
        Color barColor = (pe->pcb.state == BLOCKED)  ? (Color){255,160,40,255} :
                         (pe->pcb.state == FINISHED) ? C_BORDER :
                         (pe->pcb.state == RUNNING)  ? C_RUN    : accent;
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
    if (state.algorithm == HRRN) return;
    DrawText("QUEUES", x, y, 14, C_DIM);
    y += 20;

    if (state.algorithm == MLFQ) {
        static const Color mlfq_colors[MLFQ_SIZE] = {
            {80, 220, 120, 255}, {80, 180, 255, 255}, {255, 200, 60, 255}, {255, 100, 80, 255},
        };
        for (int i = 0; i < MLFQ_SIZE; i++) {
            char lbl[48];
            sprintf(lbl, "Q%d (q=%d)", i, state.mlfq->queues[i]->quantum);
            draw_queue_row(x, y, panelW, lbl, state.mlfq->queues[i]->queue, mlfq_colors[i]);
            y += 60;
        }
    } else {
        draw_queue_row(x, y, panelW, "Ready Queue", state.readyQueue, C_ACTIVE);
        y += 60;
    }

    char lbl[48];
    sprintf(lbl, "userInput [%s]", state.userInput->locked ? "LOCKED" : "free");
    draw_queue_row(x, y, panelW, lbl, state.userInput->blocked, (Color){100,200,255,255});
    y += 60;
    sprintf(lbl, "userOutput [%s]", state.userOutput->locked ? "LOCKED" : "free");
    draw_queue_row(x, y, panelW, lbl, state.userOutput->blocked, (Color){255,200,100,255});
    y += 60;
    sprintf(lbl, "file [%s]", state.file->locked ? "LOCKED" : "free");
    draw_queue_row(x, y, panelW, lbl, state.file->blocked, (Color){180,255,150,255});
}

/* ── memory panel ── */
static void draw_memory_panel(int x, int y) {
    char title[48];
    sprintf(title, "MEMORY (%d/40 used)", 40 - state.memory.available);
    DrawText(title, x, y, 14, C_DIM);
    y += 20;
    int cellW = 250, cellH = 36;
    for (int idx = 0; idx < MEMORY_SIZE; idx++) {
        int cx  = x + (idx % 2) * (cellW + 2);
        int cy  = y + (idx / 2) * cellH;
        int pid = owner_of(idx);
        Color ac   = pid > 0 ? C_PROC[pid] : C_BORDER;
        Color fill = pid > 0 ? dim_color(C_PROC[pid], 5) : (Color){18,18,32,255};

        /* Highlight active instruction */
        int targetPid = (state.inputActive) ? state.inputTargetPid : state.currentPid;
        if (targetPid != -1) {
            int slot = -1;
            for(int i=0; i<MAX_PROCESSES; i++) if(state.processTable[i].pid == targetPid) { slot = i; break; }
            if (slot != -1 && state.processTable[slot].pcb.state != FINISHED) {
                int highlightPC = state.processTable[slot].pcb.programCounter;
                /* If blocked or waiting for input, the "active" line is the previous one */
                if (state.inputActive || state.processTable[slot].pcb.state == BLOCKED) highlightPC--;
                
                if (idx == (state.processTable[slot].pcb.memLower + highlightPC)) {
                    fill = (Color){255, 255, 0, 100}; ac = YELLOW;
                }
            }
        }

        box(cx, cy, cellW, cellH-1, fill, ac);
        char idx_s[6]; sprintf(idx_s, "%d", idx);
        DrawText(idx_s, cx+3, cy+3, 10, C_DIM);
        MemoryWord *w = &state.memory.memory[idx];
        if (w->name[0] != '\0') {
            char line[40]; snprintf(line, sizeof(line), "%s: %s", w->name, w->value);
            DrawText(line, cx+22, cy+11, 11, ac);
        } else DrawText("---", cx+22, cy+11, 11, C_BORDER);
    }
}

/* ── HRRN table ── */
static void draw_hrrn_table(int x, int y, int w) {
    DrawText("RESPONSE RATIO", x, y, 14, C_DIM);
    y += 20;
    int rowH = 26;
    box(x, y, w, rowH, (Color){28,30,52,255}, C_BORDER);
    DrawText("PID", x+6, y+6, 12, C_DIM);
    DrawText("Wait Time", x+56, y+6, 12, C_DIM);
    DrawText("Burst Time", x+166, y+6, 12, C_DIM);
    DrawText("Response Ratio / Status", x+276, y+6, 12, C_DIM);
    y += rowH;

    for (int i = 0; i < MAX_PROCESSES; i++) {
        ProcessEntry *pe = &state.processTable[i];
        Color rowFill = (pe->pcb.state == RUNNING && pe->onDisk != -1) ? (Color){40,18,18,255} : C_PANEL;
        box(x, y + i*rowH, w, rowH - 1, rowFill, C_BORDER);
        char pid_s[6]; sprintf(pid_s, "P%d", i+1);
        DrawText(pid_s, x+6, y + i*rowH + 6, 13, C_PROC[i+1]);

        if (pe->onDisk == -1) {
            char msg[48]; sprintf(msg, "Not arrived (t=%d)", pe->arrivalTime);
            DrawText(msg, x+276, y + i*rowH + 6, 12, C_DIM);
            continue;
        }
        char wt[16], bt[16]; sprintf(wt, "%d", pe->waitingTime); sprintf(bt, "%d", pe->burstTime);
        DrawText(wt, x+56, y + i*rowH + 6, 13, C_DIM);
        DrawText(bt, x+166, y + i*rowH + 6, 13, C_DIM);

        if (pe->pcb.state == FINISHED) DrawText("Process finished", x+276, y+i*rowH+6, 12, C_DIM);
        else {
            char rs[48]; sprintf(rs, "%.4f %s", state.lastRatio[i], pe->pcb.state == RUNNING ? "(running)" : (pe->pcb.state == BLOCKED ? "(blocked)" : ""));
            Color rc = (pe->pcb.state == RUNNING) ? C_RUN : (pe->pcb.state == BLOCKED ? (Color){255,160,40,255} : C_BRIGHT);
            DrawText(rs, x+276, y + i*rowH + 6, 13, rc);
        }
    }
}

/* ── output log ── */
static void draw_output_panel(int x, int y, int w, int h) {
    DrawText("PROCESS OUTPUT [j] older [k] newer", x, y, 14, C_DIM);
    y += 20; box(x, y, w, h, C_PANEL, C_BORDER);
    int lineH = 18, visLines = (h - 10) / lineH;
    int total = state.outputCount < MAX_OUTPUT_LINES ? state.outputCount : MAX_OUTPUT_LINES;
    int maxScroll = total > visLines ? total - visLines : 0;
    if (state.outputScroll > maxScroll) state.outputScroll = maxScroll;
    if (total == 0) { DrawText("(no output yet)", x + 10, y + h/2 - 8, 13, C_BORDER); return; }
    int startL = total - visLines - state.outputScroll; if (startL < 0) startL = 0;
    for (int i = 0; i < visLines && startL + i < total; i++) {
        int slot = (state.outputCount - total + (startL + i)) % MAX_OUTPUT_LINES;
        int pid = state.outputPid[slot];
        char line[MAX_OUTPUT_LINE_LEN + 8];
        if (pid >= 1 && pid <= MAX_PROCESSES) snprintf(line, sizeof(line), "[P%d] %s", pid, state.outputLog[slot]);
        else snprintf(line, sizeof(line), "%s", state.outputLog[slot]);
        DrawText(line, x + 8, y + 5 + i * lineH, 13, (pid >= 1 && pid <= MAX_PROCESSES) ? C_PROC[pid] : C_DIM);
    }
}

/* ── input popup ── */
static void draw_input_popup(void) {
    if (!state.inputActive) return;
    int w = 500, h = 200, x = (SCREEN_W - w) / 2, y = (SCREEN_H - h) / 2;
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){0, 0, 0, 150});
    box(x, y, w, h, C_PANEL, C_ACTIVE);
    char title[64], prompt[128];
    sprintf(title, "INPUT REQUIRED: P%d", state.inputTargetPid);
    sprintf(prompt, "Enter value for '%s':", state.inputTargetVar);
    DrawText(title, x + 20, y + 20, 22, C_BRIGHT);
    DrawText(prompt, x + 20, y + 60, 16, C_DIM);
    box(x + 20, y + 90, w - 40, 40, C_BG, C_BORDER);
    DrawText(state.inputBuffer, x + 30, y + 100, 20, C_BRIGHT);
    if ((GetTime() * 2) - (int)(GetTime() * 2) > 0.5) DrawRectangle(x + 30 + MeasureText(state.inputBuffer, 20) + 2, y + 98, 2, 24, C_ACTIVE);
}

/* ── main ── */
int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_W, SCREEN_H, "OS Simulator");
    SetTargetFPS(60);
    init(&state);
    state.algorithm = saved_algo; state.quantum = saved_quantum;
    bool autoRun = false, simDone = false;
    int fTimer = 0, fInterval = 45;

    while (!WindowShouldClose()) {
        if (state.inputActive) {
            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= 32) && (key <= 125) && (strlen(state.inputBuffer) < 49)) {
                    int len = strlen(state.inputBuffer);
                    state.inputBuffer[len] = (char)key; state.inputBuffer[len + 1] = '\0';
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE)) { int len = strlen(state.inputBuffer); if (len > 0) state.inputBuffer[len - 1] = '\0'; }
            if (IsKeyPressed(KEY_ENTER)) {
                system_call_write_memory(state.inputTargetPid, state.inputTargetVar, state.inputBuffer, &state);
                state.inputActive = 0;
            }
        } else {
            if (IsKeyPressed(KEY_ONE)) { saved_algo = ROUND_ROBIN; restart(&autoRun, &simDone, &fTimer); }
            if (IsKeyPressed(KEY_TWO)) { saved_algo = HRRN; restart(&autoRun, &simDone, &fTimer); }
            if (IsKeyPressed(KEY_THREE)) { saved_algo = MLFQ; restart(&autoRun, &simDone, &fTimer); }
            if (state.algorithm == ROUND_ROBIN) {
                if (IsKeyPressed(KEY_UP) && saved_quantum < 20) { saved_quantum++; restart(&autoRun, &simDone, &fTimer); }
                if (IsKeyPressed(KEY_DOWN) && saved_quantum > 1) { saved_quantum--; restart(&autoRun, &simDone, &fTimer); }
                Vector2 m = GetMousePosition();
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (CheckCollisionPointRec(m, (Rectangle){18, 294, 28, 28}) && saved_quantum > 1) { saved_quantum--; restart(&autoRun, &simDone, &fTimer); }
                    if (CheckCollisionPointRec(m, (Rectangle){254, 294, 28, 28}) && saved_quantum < 20) { saved_quantum++; restart(&autoRun, &simDone, &fTimer); }
                }
            }
            if (IsKeyPressed(KEY_ENTER) || draw_restart_button(10, 340)) restart(&autoRun, &simDone, &fTimer);
            if (IsKeyPressed(KEY_R)) autoRun = !autoRun;
            if (IsKeyPressed(KEY_J)) state.outputScroll++;
            if (IsKeyPressed(KEY_K) && state.outputScroll > 0) state.outputScroll--;

            bool doStep = IsKeyPressed(KEY_SPACE);
            if (autoRun && !simDone) { if (++fTimer >= fInterval) { fTimer = 0; doStep = true; } }
            if (doStep && !simDone) {
                schedule(&state);
                if (state.finishedCount >= MAX_PROCESSES || state.clock >= 100) simDone = true;
            }
        }

        BeginDrawing();
        ClearBackground(C_BG);
        draw_status_bar(!autoRun, simDone);
        draw_algo_panel(10, 56);
        if (state.algorithm == ROUND_ROBIN) draw_quantum_control(10, 266);
        {
            Vector2 m = GetMousePosition(); Rectangle r = {10, 340, 280, 38};
            Color fill = CheckCollisionPointRec(m, r) ? (Color){180,40,40,255} : (Color){120,20,20,255};
            box(10, 340, 280, 38, fill, (Color){255,80,80,255});
            DrawText("RESTART  [ENTER]", 70, 350, 16, C_BRIGHT);
        }
        draw_process_panel(10, 400);
        draw_gantt(305, 56, 1060);
        draw_queues(305, 200, 1060);
        int qE = (state.algorithm == MLFQ) ? 650 : (state.algorithm == HRRN) ? 200 : 470;
        if (state.algorithm == HRRN) { draw_hrrn_table(305, qE, 1060); draw_output_panel(305, qE+130, 1060, SCREEN_H-36-(qE+130)); }
        else draw_output_panel(305, qE, 1060, SCREEN_H-36-qE);
        draw_memory_panel(1375, 56);
        DrawText("[1/2/3] Algo [↑/↓] Quantum [SPACE] Step [R] Run/Pause [ENTER] Restart [j/k] Scroll [ESC] Quit", 10, SCREEN_H-24, 13, C_DIM);
        draw_input_popup();
        EndDrawing();
    }
    free(state.graph); CloseWindow(); return 0;
}
