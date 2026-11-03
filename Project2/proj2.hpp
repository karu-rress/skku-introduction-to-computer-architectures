/**
 *
 * SWE3005
 * Introduction to Computer Architectures
 *
 * Project 2: RISC-V Simulator
 *
 * @file proj2.hpp
 *
 */

#ifndef _PROJ2_HPP_
#define _PROJ2_HPP_

#include <array>
#include <cstddef>
#include <cstdint>

// ============== Macros =============
#ifdef DEBUG
#include <iostream>
#include <source_location>
#include <string_view>
#warning "NOTE: DEBUG mode is enabled."
inline void DEBUG_PRINT(std::string_view msg, std::source_location loc = std::source_location::current()) {
    std::cerr << "[" << loc.file_name() << ":" << loc.line() << "] " << msg << std::endl;
}
#else
#define DEBUG_PRINT(msg) \
    do {                 \
    } while (0)
#endif

// ============ Constants ============
// Supported instructions in Project2
enum class InstType : int32_t {
    ADD,
    SUB,
    ADDI,
    AND,
    OR,
    XOR,
    ANDI,
    ORI,
    XORI,
    SLLI,
    SRLI,
    SRAI,
    SLL,
    SRL,
    SRA,
    SLT,
    SLTI,
    BEQ,
    BNE,
    BLT,
    BGE,
    AUIPC,
    LUI,
    JAL,
    JALR,
    LW,
    SW,
    UNKNOWN = -1,
};

// RISC-V opcode values
enum class opcode_t : uint32_t {
    // using 0b literal for better readability
    lui = 0b0110111,
    auipc = 0b0010111,
    jal = 0b1101111,
    jalr = 0b1100111,
    branch = 0b1100011,
    load = 0b0000011,
    store = 0b0100011,
    op_imm = 0b0010011,
    op = 0b0110011
};

// constexpr arrays
namespace {
    using enum InstType;
    constexpr InstType na{InstType::UNKNOWN};
    constexpr std::array<InstType, 8> r_ops1{ADD, SLL, SLT, na, XOR, SRL, OR, AND};
    constexpr std::array<InstType, 8> r_ops2{SUB, na, na, na, na, SRA, na, na};
    constexpr std::array<InstType, 8> i_ops{ADDI, SLLI, SLTI, na, XORI, SRLI, ORI, ANDI};
    constexpr std::array<InstType, 8> branch_ops{BEQ, BNE, na, na, BLT, BGE, na, na};
}

// ============ Helper Functions ============
// Before C++23, there's no byteswap function in <bit>.
// Note: the original byteswap function is template-based.
#ifndef __cpp_lib_byteswap
/// @brief Swap the endianness of a 32-bit unsigned integer
/// @param value The value to swap
/// @return The value with swapped endianness
[[maybe_unused]] inline uint32_t byteswap(uint32_t value) {
    return (value >> 24) | ((value >> 8) & 0x0000FF00) | ((value << 8) & 0x00FF0000) | (value << 24);
}
#endif

// We used additional sign_extend logic for Project0,
// but as we use C++20, we can simplify the logic.
template <int bits>
constexpr int32_t sign_extend(uint32_t value) noexcept {
    static_assert(bits > 0 && bits <= 32, "Invalid bit width for sign extension");

    if constexpr (bits == 32) {
        return static_cast<int32_t>(value);
    }
    else {
        constexpr int shift = 32 - bits;
        return static_cast<int32_t>(value << shift) >> shift;
    }
}

// extract the bits of the range [low, high] from the instruction
template <size_t high, size_t low>
constexpr uint32_t extract(uint32_t inst) noexcept {
    static_assert(high >= low && high < 32, "Invalid bit range for extraction");
    constexpr uint32_t mask = (1ULL << (high - low + 1)) - 1; // prevent overflow
    return (inst >> low) & mask;
}

// extract the immediate value from the instruction
template <opcode_t op>
constexpr int32_t extract_imm(uint32_t inst) noexcept {
    static_assert(op == opcode_t::branch || op == opcode_t::jal || op == opcode_t::store);

    if constexpr (op == opcode_t::branch) {
        uint32_t imm_b{(extract<31, 31>(inst) << 12) | (extract<7, 7>(inst) << 11) | (extract<30, 25>(inst) << 5) | (extract<11, 8>(inst) << 1)};
        return sign_extend<13>(imm_b);
    }
    else if constexpr (op == opcode_t::jal) {
        uint32_t imm_j = (extract<31, 31>(inst) << 20) | (extract<19, 12>(inst) << 12) | (extract<20, 20>(inst) << 11) | (extract<30, 21>(inst) << 1);
        return sign_extend<21>(imm_j);
    }
    else { // op == opcode::store
        uint32_t imm_s{(extract<31, 25>(inst) << 5) | extract<11, 7>(inst)};
        return sign_extend<12>(imm_s);
    }
}

// convert uint32_t to int32_t
[[nodiscard]] constexpr int32_t i32(uint32_t u) noexcept {
    return static_cast<int32_t>(u);
}

// convert int32_t to uint32_t
[[nodiscard]] constexpr uint32_t u32(int32_t i32) noexcept {
    return static_cast<uint32_t>(i32);
}

// convert InstType to uint32_t
[[nodiscard]] constexpr uint32_t i32(InstType inst) noexcept {
    return static_cast<uint32_t>(inst);
}

#endif
