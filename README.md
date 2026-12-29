# LC4 Microprocessor Simulator

A command-line simulator for a 16-bit processor called LC4.

Loads machine code into simulated memory and executes it one instruction
at a time, tracking the program counter, registers, status register, control
signals and memory. Each step is written to a trace file.

## Files

- `LC4.c` / `LC4.h`: the processor: machine state and instruction execution
- `loader.c` / `loader.h`: loads `.obj` machine code files into memory
- `trace2.c`: the main program
- `demo.asm` / `demo.obj`: a small example that computes 5! = 120

## Build and run

Requires `make` and `clang`. To use GCC instead:
`gcc -g loader.c trace2.c LC4.c -o trace`

```
make
./trace output.txt demo.obj
```

General usage: `./trace output.txt first.obj [second.obj ...]`

The simulator starts at address `x8200` and stops at `x80FF`.

## Reading the trace

Each line of the output file shows:

1. Program counter
2. Instruction, in binary
3. Register write enable, register number, value written
4. NZP (condition code) write enable, NZP value
5. Data memory write enable, address, value

In the demo, the last write to register 1 is `0078`, which is 120 in hex.
