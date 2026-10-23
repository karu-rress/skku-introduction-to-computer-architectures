# Project 2: Single-cycle RISC-V CPU Simulator

The goal of project 2 is to implement an instruction simulator for a subset of RISC-V instructions. It reads instructions from a binary file and executes them one at a time. After execution, it prints the final register values.

- Executable name: `riscv-sim`
- Input:
  1. A binary file containing RISC-V instructions
  2. (Optional) A data binary file to be loaded into memory
  3. Maximum number of instructions to execute

## Output
- After execution, the final values of all registers (x0 to x31) are printed in the following format:  
  `x<register no.>: <32-bit hex value>`

## Simulator Specifications
- Data memory: address range with **`0x10000000` to `0x1000FFFF`** (64KiB)
  - After loading the data binary file, the remaining bytes are initialized to 0xFF.
- Console I/O is performed at `0x20000000`

## Supported instructions
- Arithmetic: `add`, `sub`, `addi`
- Logical: `and`, `or`, `xor`, `andi`, `ori`, `xori`
- Shift: `slli`, `srli`, `srai`, `sll`, `srl`, `sra`
- Comparison: `slt`, `slti`
- Upper immediate: `auipc`, `lui`
- Jump: `jal`, `jalr`
- Branch: `beq`, `bne`, `blt`, `bge`
- Memory: `lw`, `sw`

## Running Environment
- Requirements: C++20, g++ compiler
- Platform: Linux environment
