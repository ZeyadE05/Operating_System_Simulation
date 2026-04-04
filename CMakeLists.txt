cmake_minimum_required(VERSION 3.20)
project(os_c C)

set(CMAKE_C_STANDARD 11)

# --- Raylib ---
set(RAYLIB_DIR "C:/raylib")

include_directories(${RAYLIB_DIR}/include)
link_directories(${RAYLIB_DIR}/lib)

# --- sources ---
add_executable(os_c main.c
        include/types.h
        src/memory.c)

# --- Link ---
target_link_libraries(os_c raylib opengl32 gdi32 winmm)