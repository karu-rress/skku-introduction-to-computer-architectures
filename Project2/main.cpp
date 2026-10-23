/**
 *
 * SWE3005
 * Introduction to Computer Architectures
 *
 * Project 2: RISC-V Simulator
 *
 * @file main.cpp
 * @note This project uses C++20 standard
 *
 */

// Reads instructions from a binary file
// and executes them one at a time
// After execution, print the final register values.

// Supported instructions:
//   add, sub, addi
//   xor, or, and, xori, ori, andi
//   slli, srli, srai, sll, srl, sra
//   slti, slt
//   auipc, lui
//   jal, jalr
//   beq, bne, blt, bge
//   lw, sw

// Arguments:
// - With 2 arguments: ./riscv-sim test1_inst.bin 100
//   1. instruction binary file (load this file into instruction memory starting at address 0x00000000)
//   2. maximum number of instructions to execute (N)
// - With 3 arguments: ./riscv-sim test1_inst.bin test1_data.bin 100
//   1. Instruction binary file
//   2. Data binary file (load this file into data memory starting at address 0x10000000)
//   3. maximum number of instructions to execute (N)

// Stop after N instructions, or earlier if there's no next instruction to execute
// branches and jumps can revisit instructions. Count each execution, including repeated executions of the same instruction.

// Registers:
// x0 always reads as zero. writes to x0 have no effect.
// after execution, print the final values of x0-x31 in order.
// x\d+: 0x\d{8x}

// Address range:
// 0x10000000 - 0x1000FFFF (64KiB): assume ordinary data access stay within this range.
// Handle console I/O at 0x20000000 separately.
// Data binary file: load to 0x10000000, and after load init all remaining bytes after loaded to 0xFF

// A 'sw' to 0x20000000 produces console output.
// print the ASCII character represented by the low 8 bits to stdout
// Do not append an extra newline after the character(only cout << (char)value_8bit;)
// A 'lw' from 0x20000000 reads console input.
// Wait for the user to enter a number thru stdin. decimal integer.
// Assume the input is a valid integer. Input error handling is not required.
// Write the input value to rd as the result of the lw instruction.

#include "proj2.hpp"
#include "simulator.h"

#include <format>
#include <iostream>
#include <string>

using namespace std;

int main(int argc, char *argv[]) {
    if (argc < 3 || argc > 4) { // Check the command-line argument
        cerr << format("Usage: {} <inst_file> [data_file] <max_insts>", argv[0]) << endl;
        return 1;
    }

    size_t max_instructions; // Maximum number of instructions to execute

    try {
        max_instructions = stoull(argv[argc - 1]);

        Simulator sim{max_instructions};

        if (argc == 3) {
            sim.init(argv[1]);
        }
        else if (argc == 4) {
            sim.init(argv[1], argv[2]);
        }
        sim.run();
    }
    catch (const exception &e) {
        cerr << format("Error: {}", e.what()) << endl;
        return 1;
    }
    catch (...) {
        cerr << "Error: Unknown exception" << endl;
        return 1;
    }

    return 0;
}
