# [SKKU] Introduction to Computer Architectures

This repository contains assignments for the **[SWE3005] Introduction to Computer Architectures** course at Sungkyunkwan University in Fall 2026. The assignments covers RISC-V disassembly, Single-cycle CPU simulation, and Spike RISC-V simulator.

## Course Information

| Field | Details |
|---|---|
| **Course Title** | **Introduction to Computer Architectures**<br>컴퓨터구조개론 |
| **Institution** | Sungkyunkwan University |
| **Department** | Dept. of Computer Science and Engineering |
| **Semester** | Fall 2026 |
| **Grade** | A+ |

## Projects

| Project | Topic | Description |
|---|---|---|
| [Project 1](/proj1/) | RISC-V Disassembly | Write a program that reads RISC-V machine code from a binary file and prints the corresponding assembly instructions. |
| [Project 2](/proj2/) | Single-cycle RISC-V CPU Simulator | Implement an instruction simulator for a subset of RISC-V instructions. |
| [Project 3](/proj3/) | Spike RISC-V Simulator | Modify the Spike RISC-V simulator to implement the LRU replacement algorithm. |

Each project directory contains its own source code and README with project-specific details and instructions.

## Requirements
- Linux (Tested environment: Arch Linux 64-bit, Ubuntu 24.04 LTS 64-bit)
- g++ 11 or higher, supporing C++20 standard
- make

## Getting Started
1. Clone this repository.
2. Navigate to the directory of the assignment you want to explore.
3. `make` to compile the code.
4. Run the executable.

## Project Structure
```
.
├── proj0/
├── proj1/
├── proj2/
├── proj3/
├── README.md       // This file
├── submit.sh       // Submission script
└── test2.sh        // Test script for Project 2
```

## Acknowledgements
- Spike RISC-V Simulator [v1.1.0](https://github.com/riscv-software-src/riscv-isa-sim/tree/v1.1.0)
