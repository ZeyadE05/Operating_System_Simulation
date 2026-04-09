#include "syscalls.h"

// Requirement 1: Print data on the screen
void system_call_print(const char* data) {
    printf("%s\n", data);
}

// Requirement 2: Take text input from the user
void system_call_take_input(char* buffer) {
    printf("Please enter a value: "); 
    
    if (fgets(buffer, 50, stdin) != NULL) {
        buffer[strcspn(buffer, "\n")] = 0; 
    }
}
// Requirement 3: Read the data of any file from the disk
void system_call_read_file(const char* filename, char* buffer) {
    FILE *file = fopen(filename, "r"); 
    
    if (file == NULL) {
        printf("Error: Could not find file %s\n", filename);
        buffer[0] = '\0'; 
        return;
    }
    
    if (fgets(buffer, 50, file) != NULL) {
        buffer[strcspn(buffer, "\n")] = 0; 
    }

    fclose(file);
}

// Requirement 4: Write text output to a file in the disk
void system_call_write_file(const char* filename, const char* data) {
    FILE *file = fopen(filename, "w"); 
    
    if (file == NULL) {
        printf("Error: Could not create file %s\n", filename);
        return;
    }

    fprintf(file, "%s\n", data);
    fclose(file);
}

// Requirement 5: Reading data from memory
// Requirement 6: Writing data to memory