#ifndef STRUCTS_H
#define STRUCTS_H


#define MLFQ_SIZE 4
#define MAX_PROCESSES 3 /* maximum number of processes in the system (subject to change)*/
#define PCB_SIZE 5
#define MEMORY_SIZE 40

typedef struct Node
{
    int processID;
    struct Node *next;
    struct Node *prev;
} Node;

typedef struct deque
{
    Node *head;
    Node *tail;
    int size;
} Deque;
typedef struct {
    int first;
    int second;
} IntPair;
typedef struct {
    char name[16];
    char value[50];
} MemoryWord;
typedef struct {
    MemoryWord memory[MEMORY_SIZE];
    int available;
} Memory;
typedef struct {
    int locked;
    int owner_pid;
    Deque *blocked;
}Mutex;
typedef struct {
    int quantum;
    Deque *queue;
}MLFQueue;
typedef struct {
    MLFQueue *queues[MLFQ_SIZE];
}MLFQueues;
/* ─────────────────────────────────────────────
   1. ProcessState enum
   ───────────────────────────────────────────── */
typedef enum {
    READY=0,
    RUNNING=1,
    BLOCKED=2,
    FINISHED=3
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
    int memUpper;       /* last memory word owned by this process      */
} PCB;

/* ─────────────────────────────────────────────
   4. ProcessEntry struct
   Combines the PCB with scheduling data
   and the loaded program text.
   ───────────────────────────────────────────── */
#define MAX_VARS         3    /* spec: each process needs 3 var slots  */
#define MAX_OUTPUT_LINES    200
#define MAX_OUTPUT_LINE_LEN  80

typedef struct {
    int pid;
    PCB  pcb;
    /* process arrival & scheduling data */
    int  arrivalTime;           /* clock tick at which process enters  */
    int  burstTime;             /* total time needed to complete process execution (set to numInstructions @ process creation) */
    int  waitingTime;           /* time spent waiting in ready queue   */
    /* ── disk swap ── */
    int  numInstructions;       /* actual count of lines loaded          */
    int onDisk;         /* 0 = stays in memory(memory space available), 1 = swapped to disk(no memory space) */
    char filename[50];
    int  mlfqLevel;             /* current MLFQ queue level (0 = highest priority) */
} ProcessEntry;



/* ─────────────────────────────────────────────
   5. SimulationState struct
   Top-level object the simulator passes around.
   ───────────────────────────────────────────── */
typedef struct {
    ProcessEntry processTable[MAX_PROCESSES];
    Memory memory;
    /* ── queues — to be implemented by Queue DS owner ── */
    Deque *readyQueue;
    Mutex *userInput;
    Mutex *userOutput;
    Mutex *file;

    /* ── clock & scheduling ── */
    int clock;
    SchedulingAlgorithm algorithm;
    int quantum;
    int rrCounter;
    int mlfqCounter;
    int currentPid;
    int finishedCount;

    int *graph;
    int graph_size;
    int current_slice;

    /* HRRN: last computed response ratio per process table slot (-1 = never) */
    double lastRatio[MAX_PROCESSES];

    /* process output log (ring buffer) */
    char outputLog[MAX_OUTPUT_LINES][MAX_OUTPUT_LINE_LEN];
    int  outputPid[MAX_OUTPUT_LINES];
    int  outputCount;
    int  outputScroll;

    MLFQueues *mlfq;

    /* ── GUI Input ── */
    int  inputActive;
    char inputBuffer[50];
    int  inputTargetPid;
    char inputTargetVar[16];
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
// static const int ARRIVAL_TIMES[MAX_PROCESSES] = { 2, 1, 0 };
static const char* PROGRAM_FILES[MAX_PROCESSES] = {
    "programs/Program_1.txt",
    "programs/Program_2.txt",
    "programs/Program_3.txt"
};

//submission 1
#endif /* STRUCTS_H */
