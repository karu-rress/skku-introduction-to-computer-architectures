/**
 *
 * SWE3005
 * Introduction to Computer Architectures
 *
 * Project 2: RISC-V Simulator
 *
 * @file simulator.h
 *
 */

#ifndef _SIMULATOR_H_
#define _SIMULATOR_H_

#include "proj2.hpp"

#include <stdexcept>
#include <string_view>
#include <vector>

// =============== Structs =================

/// @brief Represents a RISC-V instruction
/// @note If `type` is `InstType::UNKNOWN`, all the other fields are invalid.
struct Instruction {
    InstType type{InstType::UNKNOWN};
    uint32_t rd; // Destination register
    uint32_t rs1; // Source register 1
    uint32_t rs2; // Source register 2
    int32_t imm; // Immediate value

    // It's better to have separated ControlSignals struct,
    // but we only use the ALUSrc, so place it here.
    bool alu_src{false};
};

// ================ Classes ================

/// @brief Simulates a RISC-V CPU, with PC and 32 registers (x0-x31)
class CPU {
public:
    /// @brief Returns the current PC value
    /// @return The current PC value
    uint32_t get_pc() const noexcept { return pc; }

    /// @brief Increases the PC value by 4
    void increase_pc() noexcept { pc += 4; }

    /// @brief Sets the PC value
    /// @param value The new PC value
    void set_pc(uint32_t value) noexcept { pc = value; }

    // The operator [] is not provided for CPU,
    // as one may accidentally write to x0

    /// @brief Returns the value of the register at the given index
    /// @param index The index of the register
    /// @return The value of the register
    uint32_t get_reg(uint32_t index) const { return regs.at(index); }

    /// @brief Sets the value of the register at the given index
    /// @param index The index of the register
    /// @param value The new value of the register
    /// @note If `index` is 0, it does nothing
    void set_reg(uint32_t index, uint32_t value);

    /// @brief Dumps the values of all registers to stdout
    /// @note This should be called when the simuulation is finished
    void dump_registers() const;

private:
    /// @brief The program counter (PC) of the CPU
    /// @note Initialized to 0x00000000
    uint32_t pc{0x0};

    /// @brief The 32 general-purpose registers (x0-x31)
    std::array<uint32_t, 32> regs{};
};

/// @brief Simulates the instruction memory
class InstMemory {
public:
    /// @brief Fetches the instruction at the given PC
    /// @param pc The program counter value
    /// @return The instruction at the given PC
    /// @throws std::out_of_range if the PC is out of range
    uint32_t fetch(uint32_t pc) const;

    /// @brief Check if the given PC is valid address
    /// @param pc The program counter value
    /// @return true if the PC is valid, false otherwise
    bool is_valid(uint32_t pc) const noexcept { return pc / 4 < insts.size(); }

    /// @brief Returns the size of the instruction memory
    /// @return The number of instructions in the memory
    inline size_t size() const noexcept { return insts.size(); }

    /// @brief Loads the instruction binary file into memory
    /// @param file The path to the instruction binary file
    void load_file(std::string_view file);

private:
    /// @brief A vector simulating the instruction memory
    /// @note The address starts from 0x00000000
    std::vector<uint32_t> insts;
};

/// @brief Simulates the data memory
class DataMemory {
public:
    // operator[] is provided for byte-level access,
    // but it's not recommended to use it for word-level access.
    [[deprecated("NOT recommended")]] uint8_t &operator[](uint32_t addr);
    [[deprecated("NOT recommended")]] const uint8_t &operator[](uint32_t addr) const;

    /// @brief Reads a 32-bit word from the given address
    /// @param addr The address to read from (0x10000000 ~ 0x1000FFFF)
    /// @return The 32-bit word read from the given address
    uint32_t read(uint32_t addr) const;

    /// @brief Writes a 32-bit word to the given address
    /// @param addr The address to write to (0x10000000 ~ 0x1000FFFF)
    /// @param value The 32-bit word to write
    void write(uint32_t addr, uint32_t value);

    /// @brief Loads the data binary file into memory
    /// @param file The path to the data binary file
    /// @return true if the file is loaded successfully, false otherwise
    void load_file(std::string_view file);

private:
    static constexpr uint32_t base_addr{0x10000000}; // Base address of data memory
    static constexpr size_t mem_size{0xFFFF + 1}; // Size of data memory (64KiB)

    /// @brief A vector simulating the data memory
    /// @note The address starts from 0x10000000
    std::vector<uint32_t> mem = std::vector<uint32_t>(mem_size / 4, 0xFFFFFFFF);
};

/// @brief Simulates a RISC-V System
class Simulator {
public:
    explicit Simulator(size_t max_inst)
        : max_instructions{max_inst} { }

    /// @brief Initializes the simulator memory
    /// @param binary_file Instruction binary file
    /// @param data_file Data binary file (optional)
    void init(std::string_view binary_file, std::string_view data_file = "");

    /// @brief Starts the simulation
    void run();

private:
    CPU cpu;
    InstMemory inst_mem;
    DataMemory data_mem;

    const size_t max_instructions;

    /// @brief Runs a single step (IF -> ID -> EX)
    /// @return true if the simulation should continue, false otherwise
    bool step();

    /// @brief Decode a RISC-V instruction to assembly string
    /// @param inst The 32-bit instruction to decode
    /// @return Assembly instruction string if successful, otherwise std::nullopt
    Instruction decode(uint32_t inst);

    /// @brief Execute a RISC-V instruction
    /// @param inst The instruction to execute
    /// @param pc_changed Whether the PC has changed
    void execute(const Instruction &inst, bool &pc_changed);
};

#endif
