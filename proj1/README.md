# Project 1: RISC-V Disassembly

The goal of project 1 is to write a program that reads RISC-V machine code from a binary file and prints the corresponding assembly instructions.

- Executable name: `riscv-sim`
- Input: A binary file containing RISC-V machine code  
  The file name should not exceed 255 characters.
- Output: Prints the disassembled instructions in the following format:  
  `inst <instruction no.>: <32-bit hex code> <disassembled instruction>`

## Output Format
- Uses lowercase (add, sub, sw, ...)
- Uses register numbers, not aliases (x0, x1, x20, ...)
- Uses one space after the instruction name
- Separates operands with a comma and one space
- Uses `offset(register)` with no spaces
- Immediate and address offsets are signed decimal integers

## Supported instructions
- R-format: `add`, `sub`, `sll`, `slt`, `sltu`, `xor`, `srl`, `sra`, `or`, `and`
- I-format: `addi`, `slti`, `sltiu`, `xori`, `ori`, `andi`, `slli`, `srli`, `srai`, `lb`, `lh`, `lw`, `lbu`, `lhu`, `jalr`
- S-format: `sb`, `sh`, `sw`
- SB-format: `beq`, `bne`, `blt`, `bge`, `bltu`, `bgeu`
- U-format: `lui`, `auipc`
- UJ-format: `jal`
- Other than the above instructions, 'unknown instruction' should be printed.

## Running Environment
- Requirements: C++20, g++ compiler
- Platform: Linux environment
