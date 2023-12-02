/*
 * trace.c: location of main() to start the simulator
 */

#include "loader.h"
  
// Global variable defining the current state of the machine
MachineState* CPU;


int main(int argc, char** argv)
{
	// 1. Read all .obj files and load simulated memory

    // Malloc memory for the CPU
    CPU = (MachineState*) malloc (sizeof(MachineState));
    if (CPU == NULL) { return -1; }

    // Check that filename and at least 1 .obj file was specified
    if (argc < 3) {
        printf("Need to specify output filename and at least 1 .obj file.\n");
        free(CPU);
        return -1;
    }

    // Check that filenames are valid and open the files
    for (int i=2; i<argc; i++) {
        FILE *src_file = fopen(argv[i], "rb");

        // If any filenames are invalid, do NOT load anything into memory
        if (src_file == NULL) {
            printf("At least 1 filename was invalid.\n");
            free(CPU);
            return -1;
        }

        fclose(src_file);
    }

    // Load machine memory with the contents of .obj files
    for (int i=2; i<argc; i++) {
        ReadObjectFile(argv[i], CPU);
    }

    // 2. Initialize state of simulator ("reset" operation)
    Reset(CPU);
    ClearSignals(CPU);

    // 4. On every iteration, write out a line to output file (.txt)
    FILE *output_file = fopen(argv[1], "w");
    if (output_file == NULL) {
        printf("Unable to open output file.\n");
        free(CPU);
        return -1;
    }

    // 3. Simulate the action of the processor one instruction at a time
	while (CPU->PC != 0x80FF) {
        if (UpdateMachineState(CPU, output_file) == -1) {
            break;
        };
    }

    fclose(output_file);
    free(CPU);
    return 0;
}