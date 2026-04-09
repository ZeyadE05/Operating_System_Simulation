#ifndef STRUCTS_H
#define STRUCTS_H



#define MAX_PROCESSES 3 /* maximum number of processes in the system (subject to change)*/

/* ─────────────────────────────────────────────
   1. ProcessState enum
   ───────────────────────────────────────────── */
typedef enum {
    READY,
    RUNNING,
    BLOCKED,
    FINISHED
} ProcessState;

/* ─────────────────────────────────────────────
   2. SchedulingAlgorithm enum
   ───────────────────────────────────────────── */
typedef enum {
    ROUND_ROBIN,
    HRRN,
    MLFQ
} SchedulingAlgorithm;

/* ─────────────────────────────────────────────
   3. PCB struct
   Stored in the 40-word memory array as well
   as tracked here in the process table.
   ───────────────────────────────────────────── */
typedef struct {
    int pid;            /* unique process id assigned at creation      */
    ProcessState state; /* READY / RUNNING / BLOCKED / FINISHED        */
    int programCounter; /* index of the next instruction to execute    */
    int memLower;       /* first memory word owned by this process      */
    int memUpper;       /* last  memory word owned by this process      */
    int onDisk;         /* 0 = stays in memory(memory space available), 1 = swapped to disk(no memory space) */
} PCB;

/* ─────────────────────────────────────────────
   4. ProcessEntry struct
   Combines the PCB with scheduling data
   and the loaded program text.
   ───────────────────────────────────────────── */
#define MAX_INSTRUCTIONS 20   /* generous upper bound for any program  */
#define MAX_INSTR_LEN    100  /* max chars per instruction line        */
#define MAX_VARS         3    /* spec: each process needs 3 var slots  */
#define VAR_NAME_LEN     16
#define VAR_VAL_LEN      50

typedef struct {
    PCB  pcb;
    /* process arrival & scheduling data */
    int  arrivalTime;           /* clock tick at which process enters  */
    int  burstTime;             /* total time needed to complete process execution (set to numInstructions @ process creation) */
    int  waitingTime;           /* time spent waiting in ready queue   */
    /* ── disk swap ── */
    char diskFile[20];          /* e.g. "1.txt" — matches processNo.txt */
    /* ── program text (loaded from .txt file) ── */
    int  numInstructions;       /* actual count of lines loaded          */
} ProcessEntry;



/* ─────────────────────────────────────────────
   5. SimulationState struct
   Top-level object the simulator passes around.
   ───────────────────────────────────────────── */
typedef struct {
    ProcessEntry processTable[MAX_PROCESSES];

    /* ── queues — to be implemented by Queue DS owner ── */
    int readyQueue[MAX_PROCESSES];
    int readyCount;
    int blockedQueue[MAX_PROCESSES];
    int blockedCount;

    /* ── clock & scheduling ── */
    int clock;
    SchedulingAlgorithm algorithm;
    int quantum;
    int rrCounter;
    int currentPid;

    /* ── mutexes — to be implemented by Mutexes owner ── */
    /* Mutex mutexUserOutput; */
    /* Mutex mutexUserInput;  */
    /* Mutex mutexFile;       */

    /* ── memory — to be implemented by Memory Manager owner ── */
    /* Memory memory; */
} SimulationState;

/* ─────────────────────────────────────────────
   6. Arrival-time table
   Hardcoded per spec; kept as a named constant
   array so the TA can update it in one place.

   Process 1 arrives at t=0
   Process 2 arrives at t=1
   Process 3 arrives at t=4
   ───────────────────────────────────────────── */
static const int ARRIVAL_TIMES[MAX_PROCESSES] = { 0, 1, 4 };
static const char* PROGRAM_FILES[MAX_PROCESSES] = {
    "programs/Program_1.txt",
    "programs/Program_2.txt",
    "programs/Program_3.txt"
};

/* ─────────────────────────────────────────────
   Helper: memory layout constants
   Each process block = PCB_WORDS + MAX_VARS + numInstructions words.
   PCB is serialised as 6 words (one field per MemoryWord).
   ───────────────────────────────────────────── */
#define PCB_WORDS  6   /* pid, state, PC, memLower, memUpper, onDisk */

/* Words required per process = PCB_WORDS + MAX_VARS + numInstructions.
   For the largest program (9 lines): 6 + 3 + 9 = 18 words.
   Two processes in memory simultaneously: 36 words < 40.          */

#endif /* STRUCTS_H */
