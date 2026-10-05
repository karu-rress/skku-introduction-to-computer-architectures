/**
 *
 * SWE3005
 * Introduction to Computer Architectures
 *
 * Project 1: RISC-V Disassembler
 *
 * @file proj1.hpp
 *
 */

#ifndef _PROJ1_HPP_
#define _PROJ1_HPP_

#include <array>
#include <cstdint>
#include <string_view>

// =========== Type Aliases ============
// Using uint32_t to represent a 32-bit instruction
using inst_t = std::uint32_t;
using op_strings = std::array<std::string_view, 8>;

// ============ Constants ============

// RISC-V opcode values
namespace opcode {
    // using 0b literal for better readability
    constexpr inst_t lui{0b0110111};
    constexpr inst_t auipc{0b0010111};
    constexpr inst_t jal{0b1101111};
    constexpr inst_t jalr{0b1100111};
    constexpr inst_t branch{0b1100011};
    constexpr inst_t load{0b0000011};
    constexpr inst_t store{0b0100011};
    constexpr inst_t op_imm{0b0010011};
    constexpr inst_t op{0b0110011};
}

// constexpr arrays
namespace {
    constexpr std::string_view na{""};
    constexpr op_strings r_ops1{"add", "sll", "slt", "sltu", "xor", "srl", "or", "and"};
    constexpr op_strings r_ops2{"sub", na, na, na, na, "sra", na, na};
    constexpr op_strings i_ops{"addi", "slli", "slti", "sltiu", "xori", "srli", "ori", "andi"};
    constexpr op_strings load_ops{"lb", "lh", "lw", na, "lbu", "lhu", na, na};
    constexpr op_strings store_ops{"sb", "sh", "sw", na, na, na, na, na};
    constexpr op_strings branch_ops{"beq", "bne", na, na, "blt", "bge", "bltu", "bgeu"};
}

// ============ Helper Functions ============
// Before C++23, there's no byteswap function in <bit>.
// Note: the original byteswap function is template-based.
#ifndef __cpp_lib_byteswap
/// @brief Swap the endianness of a 32-bit unsigned integer
/// @param value The value to swap
/// @return The value with swapped endianness
[[maybe_unused]] inline inst_t byteswap(inst_t value) {
    return (value >> 24) | ((value >> 8) & 0x0000FF00) | ((value << 8) & 0x00FF0000) | (value << 24);
}
#endif

// Starting from C++20, we can simply use >> operator to sign-extend.
// However, for the clearity, using separated function here.
template <int bits>
constexpr int32_t sign_extend(uint32_t value) {
    static_assert(bits > 0 && bits <= 32, "Invalid bit width for sign extension");

    struct helper {
        helper(uint32_t u)
            : x{static_cast<int32_t>(u)} { }
        operator int32_t() const { return x; }
        int32_t x : bits;
    };

    return helper{value};
}

// extract the bits of the range [low, high] from the instruction
template <size_t high, size_t low>
constexpr inst_t extract(inst_t inst) {
    static_assert(high >= low && high < 32, "Invalid bit range for extraction");
    constexpr inst_t mask = (1ULL << (high - low + 1)) - 1; // prevent overflow
    return (inst >> low) & mask;
}

// extract the immediate value from the instruction
template <inst_t op>
constexpr int32_t extract_imm(inst_t inst) {
    static_assert(op == opcode::branch || op == opcode::jal || op == opcode::store);

    if constexpr (op == opcode::branch) {
        inst_t imm_b{(extract<31, 31>(inst) << 12) | (extract<7, 7>(inst) << 11) | (extract<30, 25>(inst) << 5) | (extract<11, 8>(inst) << 1)};
        return sign_extend<13>(imm_b);
    }
    else if constexpr (op == opcode::jal) {
        inst_t imm_j = (extract<31, 31>(inst) << 20) | (extract<19, 12>(inst) << 12) | (extract<20, 20>(inst) << 11) | (extract<30, 21>(inst) << 1);
        return sign_extend<21>(imm_j);
    }
    else { // op == opcode::store
        inst_t imm_s{(extract<31, 25>(inst) << 5) | extract<11, 7>(inst)};
        return sign_extend<12>(imm_s);
    }
}

#endif
