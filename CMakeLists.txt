cmake_minimum_required(VERSION 3.20)
project(os_c C)

set(CMAKE_C_STANDARD 11)

# --- Raylib ---
set(RAYLIB_DIR "C:/raylib")

include_directories(${RAYLIB_DIR}/include)
link_directories(${RAYLIB_DIR}/lib)

# --- sources ---
add_executable(os_c main.c
        src/memory.c
        src/process.c
        include/syscalls.h
        src/Deque.c
        include/deque.h
        src/syscalls.c
        src/codeparser.c
        include/codeparser.h
        include/scheduler.h
        src/scheduler.c)

# --- Link ---
target_link_libraries(os_c raylib opengl32 gdi32 winmm)

set_target_properties(os_c PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
)