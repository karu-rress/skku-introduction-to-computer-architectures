/**
 *
 * SWE3005
 * Introduction to Computer Architectures
 *
 * Project 1: RISC-V Disassembler
 *
 * @file main.cpp
 * @note This project uses C++20 standard
 *
 */

#include <bit>
#include <format>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>

#include "proj1.hpp"

using namespace std;

/// @brief Decode a RISC-V instruction to assembly string
/// @param inst The 32-bit instruction to decode
/// @return Assembly instruction string if successful, otherwise std::nullopt
optional<string> decode(inst_t inst);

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

    inst_t inst;
    long long inst_count{0};

    while (fin.read(reinterpret_cast<char *>(&inst), sizeof(inst))) {
        // If host is not little-endian, we need to byteswap
        if constexpr (endian::native != endian::little) {
            inst = byteswap(inst);
        }

        // If valid instruction, decode and print it.
        // print "unknown instruction" for invalid instruction
        string instruction{decode(inst).value_or("unknown instruction")};
        cout << format("inst {}: {:08x} {}", inst_count++, inst, instruction) << endl;
    }
    return 0;
}

optional<string> decode(inst_t inst) {
    switch (opcode_t opcode{extract<6, 0>(inst)}; opcode) {
        using enum opcode_t;
    case op: { // R-format instructions
        inst_t rd{extract<11, 7>(inst)};
        inst_t funct3{extract<14, 12>(inst)};
        inst_t rs1{extract<19, 15>(inst)};
        inst_t rs2{extract<24, 20>(inst)};
        inst_t funct7{extract<31, 25>(inst)};

        string_view opr;
        if (funct7 == 0b0000000)
            opr = r_ops1[funct3];
        else if (funct7 == 0b0100000)
            opr = r_ops2[funct3];

        if (!opr.empty()) [[likely]] // Check if the operation is valid
            return format("{} x{}, x{}, x{}", opr, rd, rs1, rs2);
        break;
    }
    case op_imm:
    case load:
    case jalr: { // I-format instructions
        inst_t funct3{extract<14, 12>(inst)};
        inst_t rd{extract<11, 7>(inst)};
        inst_t rs1{extract<19, 15>(inst)};
        int32_t imm{sign_extend<12>(extract<31, 20>(inst))};

        string_view opr;
        if (opcode == op_imm) {
            // Check for shift instructions (funct == 0b001 or 0b101)
            if (funct3 == 0b001) { // slli
                if (inst_t funct7{extract<31, 25>(inst)}; funct7 != 0b0000000) [[unlikely]]
                    break; // Invalid instruction

                imm = extract<24, 20>(inst); // lower imm is shamt
            }
            else if (funct3 == 0b101) { // srli / srai
                if (inst_t funct7{extract<31, 25>(inst)}; funct7 == 0b0000000)
                    opr = "srli";
                else if (funct7 == 0b0100000)
                    opr = "srai";
                else [[unlikely]]
                    break; // Invalid instruction

                imm = extract<24, 20>(inst); // lower imm is shamt
            }
            return format("{} x{}, x{}, {}", i_ops[funct3], rd, rs1, imm);
        }
        else if (opcode == load) {
            if (opr = load_ops[funct3]; !opr.empty()) [[likely]]
                return format("{} x{}, {}(x{})", opr, rd, imm, rs1);
        }
        else if (opcode == jalr) {
            if (funct3 == 0b000) [[likely]] // Only funct3 == 0b000 is valid for jalr
                return format("jalr x{}, {}(x{})", rd, imm, rs1);
        }
        break;
    }
    case store: { // S-format instructions (sb, sh, sw)
        inst_t funct3{extract<14, 12>(inst)};
        inst_t rs1{extract<19, 15>(inst)}; // base register
        inst_t rs2{extract<24, 20>(inst)}; // source register
        int32_t imm{extract_imm<store>(inst)};

        if (auto opr{store_ops[funct3]}; !opr.empty()) [[likely]] {
            return format("{} x{}, {}(x{})", opr, rs2, imm, rs1);
        }
        break;
    }
    case branch: { // SB-format instructions (beq, bne, blt, bge, bltu, bgeu)
        inst_t funct3{extract<14, 12>(inst)};
        inst_t rs1{extract<19, 15>(inst)};
        inst_t rs2{extract<24, 20>(inst)};
        int32_t imm{extract_imm<branch>(inst)};

        if (auto opr{branch_ops[funct3]}; !opr.empty()) [[likely]] {
            return format("{} x{}, x{}, {}", opr, rs1, rs2, imm);
        }
        break;
    }
    case lui:
    case auipc: { // U-format instructions (lui, auipc)
        inst_t rd{extract<11, 7>(inst)};
        int32_t imm{static_cast<int32_t>(inst & 0xFFFFF000)};

        string_view opr{opcode == lui ? "lui" : "auipc"};
        return format("{} x{}, {}", opr, rd, imm);
    }
    case jal: { // UJ-format instruction (jal)
        inst_t rd{extract<11, 7>(inst)};
        int32_t imm{extract_imm<jal>(inst)};

        return format("jal x{}, {}", rd, imm);
    }
    default:
        break;
    }

    return nullopt;
}
