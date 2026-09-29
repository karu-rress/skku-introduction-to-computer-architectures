/**
 *
 * SWE3005
 * Introduction to Computer Architectures
 *
 * Project 1: RISC-V Disassembler
 * Read the RISC-V machine code from a binary file
 * and print the corresponding assembly instructions.
 *
 * @file main.cpp
 *
 */

#include <bit>
#include <format>
#include <fstream>
#include <iostream>
#include <string>

#include "proj1.hpp"

using namespace std;

int main(int argc, char *argv[]) {
    if (argc != 2) { // Check the command-line argument
        cerr << format("Usage: {} <binary_file>", argv[0]) << endl;
        return 1;
    }

    // Open the binary file
    ifstream fin{argv[1], ios::binary};
    if (!fin) {
        cerr << format("Error: Could not open file \'{}\'", argv[1]) << endl;
        return 2;
    }

    // Using uint32_t, as the size of the instruction is 32 bits
    uint32_t inst;
    uint32_t inst_count{0};
    while (fin.read(reinterpret_cast<char *>(&inst), sizeof(inst))) {
        string decode{"unknown instruction"};
        // If host is not little-endian, we need to byteswap
        if constexpr (endian::native != endian::little) {
            inst = byteswap(inst);
        }

        // Get the opcode (the last 7 bits)
        switch (uint32_t opcode{extract<6, 0>(inst)}; opcode) {
        case opcode::op: { // R-format instructions
            uint32_t rd{extract<11, 7>(inst)};
            uint32_t funct3{extract<14, 12>(inst)};
            uint32_t rs1{extract<19, 15>(inst)};
            uint32_t rs2{extract<24, 20>(inst)};
            uint32_t funct7{extract<31, 25>(inst)};

            string_view op{(funct7 == 0b0000000) ? r_ops1[funct3] : r_ops2[funct3]};
            decode = format("{} x{}, x{}, x{}", op, rd, rs1, rs2);
            break;
        }
        case opcode::op_imm:
        case opcode::load:
        case opcode::jalr: { // I-format instructions
            uint32_t funct3{extract<14, 12>(inst)};
            uint32_t rd{extract<11, 7>(inst)};
            uint32_t rs1{extract<19, 15>(inst)};
            int32_t imm{sign_extend<12>(extract<31, 20>(inst))};

            string_view op;
            if (opcode == opcode::op_imm) {
                // Shift operations
                op = i_ops[funct3];

                if (funct3 == 0b001 || funct3 == 0b101) {
                    imm = extract<24, 20>(inst); // immediate is shamt

                    // Check funct7 for srli / srai
                    if (funct3 == 0b101 && extract<31, 25>(inst) == 0b0100000)
                        op = "srai";
                }
                decode = format("{} x{}, x{}, {}", op, rd, rs1, imm);
            }
            else if (opcode == opcode::load) {
                op = load_ops[funct3];
                decode = format("{} x{}, {}(x{})", op, rd, imm, rs1);
            }
            else if (opcode == opcode::jalr) {
                decode = format("jalr x{}, {}(x{})", rd, imm, rs1);
            }
            break;
        }
        case opcode::store: { // S-format instructions (sb, sh, sw)
            uint32_t funct3{extract<14, 12>(inst)};
            uint32_t rs1{extract<19, 15>(inst)}; // base register
            uint32_t rs2{extract<24, 20>(inst)}; // source register
            int32_t imm{extract_imm<opcode::store>(inst)};

            decode = format("{} x{}, {}(x{})", store_ops[funct3], rs2, imm, rs1);
            break;
        }
        case opcode::branch: { // SB-format instructions (beq, bne, blt, bge, bltu, bgeu)
            uint32_t funct3{extract<14, 12>(inst)};
            uint32_t rs1{extract<19, 15>(inst)};
            uint32_t rs2{extract<24, 20>(inst)};
            int32_t imm{extract_imm<opcode::branch>(inst)};

            decode = format("{} x{}, x{}, {}", branch_ops[funct3], rs1, rs2, imm);
            break;
        }
        case opcode::lui:
        case opcode::auipc: { // U-format instructions (lui, auipc)
            uint32_t rd{extract<11, 7>(inst)};
            int32_t imm{static_cast<int32_t>(inst & 0xFFFFF000)};

            string_view op{(opcode == opcode::lui) ? "lui" : "auipc"};
            decode = format("{} x{}, {}", op, rd, imm);
            break;
        }
        case opcode::jal: { // UJ-format instruction (jal)
            uint32_t rd{extract<11, 7>(inst)};
            int32_t imm{extract_imm<opcode::jal>(inst)};

            decode = format("jal x{}, {}", rd, imm);
            break;
        }
        default:
            break;
        }

        // Print the instruction in the required format
        cout << format("inst {}: {:08x} {}", inst_count++, inst, decode) << endl;
    }
    return 0;
}
