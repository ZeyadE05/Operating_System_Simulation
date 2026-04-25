# CSEN 602: Operating Systems Simulator

This project is a comprehensive Operating Systems Simulator developed for the German University in Cairo. It simulates a process scheduler, memory management system (with swapping), and a custom instruction interpreter, featuring a real-time interactive GUI built with Raylib.

## 🚀 Key Features

### 1. Multi-Algorithm Process Scheduler
The simulator supports three distinct scheduling algorithms, selectable in real-time:
*   **Round Robin (RR):** Preemptive scheduling with a configurable time slice (quantum).
*   **Highest Response Ratio Next (HRRN):** Non-preemptive scheduling based on the formula: `(Wait Time + Burst Time) / Burst Time`.
*   **Multi-Level Feedback Queue (MLFQ):** Features 4 priority levels with dynamic quantums ($2^0, 2^1, 2^2, 2^3$). Includes "Priority Boosting" for unblocked I/O processes and the "Lecture Rule" optimization to prevent unnecessary demotion.

### 2. Memory Management & Swapping
*   **Fixed Memory Size:** Simulates a physical memory of 40 words.
*   **Instruction & Variable Storage:** Each process is allocated space for its program code, a Process Control Block (PCB), and 3 dedicated variable slots.
*   **Virtual Memory Swapping:** When memory is full, the OS automatically swaps the least recently used processes to the `swap/` directory on the "disk" and swaps them back when they are scheduled to run.
*   **Defragmentation:** Includes a compaction algorithm to eliminate memory gaps and maximize available space.

### 3. Custom Instruction Interpreter
Parses and executes a custom assembly-like syntax:
*   `semWait [resource]`: Request access to `userInput`, `userOutput`, or `file`.
*   `semSignal [resource]`: Release a resource and wake up blocked processes.
*   `assign [var] [value]`: Supports literals, `input` (GUI popup), and `readFile`.
*   `print [var]`: Output variable values to terminal and GUI log.
*   `printFromTo [var1] [var2]`: Prints a sequence of numbers.
*   `writeFile [file] [data]` & `readFile [file]`: Persistent storage operations.

### 4. Interactive GUI (Raylib)
A custom-built dashboard providing real-time visibility into the OS internals:
*   **CPU Timeline (Gantt Chart):** Visual history of process execution.
*   **Memory Grid:** Real-time view of every word in memory with **Yellow Highlighting** of the currently executing instruction.
*   **Queue Monitors:** Live view of the Ready Queue, MLFQ levels, and Blocked resource queues.
*   **Input Popups:** Fully integrated GUI text input fields that block the simulation while waiting for user data.

---

## 🛠️ Installation & Build

### Prerequisites
*   **C Compiler:** (GCC/MinGW recommended)
*   **Raylib:** Ensure the Raylib library is installed on your system.

### Compilation
You can compile the project using the provided `CMakeLists.txt` or via a direct GCC command:

```powershell
gcc src/*.c main.c -Iinclude -lraylib -lopengl32 -lgdi32 -lwinmm -o OS_Simulator.exe
```

---

## 🎮 How to Use

1.  **Launch the Program:** Run the generated executable.
2.  **Algorithm Selection:** Press `1`, `2`, or `3` to switch between RR, HRRN, and MLFQ.
3.  **Control Simulation:**
    *   `[SPACE]`: Execute a single clock cycle (1 instruction).
    *   `[R]`: Toggle Auto-Run mode.
    *   `[UP/DOWN]`: Adjust the Round Robin Quantum.
    *   `[ENTER]`: Restart the simulation.
    *   `[J/K]`: Scroll through the Process Output log.
4.  **Maximize:** The window is resizable and supports the maximize button for better visibility of the Gantt chart and memory grid.

---

## 📁 Project Structure
*   `main.c`: GUI entry point and rendering loop.
*   `src/scheduler.c`: Core logic for RR, HRRN, and MLFQ.
*   `src/memory.c`: Memory allocation, defragmentation, and swapping logic.
*   `src/codeparser.c`: Instruction fetch/decode/execute cycle.
*   `src/syscalls.c`: Implementation of OS system calls.
*   `programs/`: Directory containing test scripts (Program_1.txt, etc.).
*   `swap/`: Virtual disk directory for swapped processes.

---
*Developed as part of the CSEN 602 Operating Systems course, Spring 2026.*
