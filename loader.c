/*
 * loader.c : Defines loader functions for opening and loading object files
 */

#include "loader.h"

// memory array location
unsigned short memoryAddress;

/*
 * Read an object file and modify the machine state as described in the writeup
 * Inputs:
 * - filename: name of obj file in the LC4 file format
 * - MachineState: pointer to the current machine state
 * Outputs:
 * - Initialize the memory of the machine based on the obj instructions (only care about code and data)
 */
int ReadObjectFile(char* filename, MachineState* CPU)
{
  FILE *src_file = fopen(filename, "rb");

  // Determine file size
  fseek(src_file, 0, SEEK_END);
  long fileSize = ftell(src_file);
  fseek(src_file, 0, SEEK_SET);

  if (fileSize <= 0) {
    printf("Error gettting file size.");
    fclose(src_file);
    return 1;
  }

  // Dynamically allocate memory for the buf based on the file size
  char *buf = (char *)malloc(fileSize);

  if (buf == NULL) {
    printf("Error allocating memory for the buf.");
    fclose(src_file);
    return 1;
  }

  // Read the entire file into the buf
  size_t bytesRead = fread(buf, 1, fileSize, src_file);

  if (bytesRead != fileSize) {
    printf("Number of bytes read != file size.");
    free(buf);
    fclose(src_file);
    return 1;
  }

  fclose(src_file);
  printf("Successfully processed bytes.\n");
  
  unsigned char currentByte;
  unsigned char nextByte;
  unsigned int startAddr;
  unsigned int numInstr;

  for (size_t i=0; i < fileSize; i++) {
    currentByte = (unsigned char)buf[i];
    nextByte = (unsigned char)buf[i+1];

		// Print hex dump of buf
    //printf("%02X ", currentByte);

    // Copy code section(s) into memory
    if (currentByte == 0xCA && nextByte == 0xDE) {
      startAddr = ((buf[i+2] & 0xFF) << 8) | (buf[i+3] & 0xFF);
      numInstr = ((buf[i+4] & 0xFF) << 8) | (buf[i+5] & 0xFF);
      //printf("Start address in memory: %u\n", startAddr);
      //printf("Number of instructions: %u\n", numInstr);

      for (int j=0; j < numInstr; j++) {
        CPU->memory[startAddr+j] = ((buf[i+6+(2*j)] & 0xFF) << 8) | (buf[i+7+(2*j)] & 0xFF);
      }
    }
		
		// Copy data section(s) into memory
    if (currentByte == 0xDA && nextByte == 0xDA) {
      startAddr = ((buf[i+2] & 0xFF) << 8) | (buf[i+3] & 0xFF);
      numInstr = ((buf[i+4] & 0xFF) << 8) | (buf[i+5] & 0xFF);
      //printf("Start address of data in memory: %u\n", startAddr);
      //printf("Number of values: %u\n", numInstr);

      for (int j=0; j < numInstr; j++) {
        CPU->memory[startAddr+j] = ((buf[i+6+(2*j)] & 0xFF) << 8) | (buf[i+7+(2*j)] & 0xFF);
      }
    }
		
    // Each instruction represents 2 bytes, takes up 1 memory address (16b)
    
    // Print newlines for readability
    if ((i+1) % 16 == 0) {
      printf("\n");
    }
  }

  free(buf);
  
  return 0;
}