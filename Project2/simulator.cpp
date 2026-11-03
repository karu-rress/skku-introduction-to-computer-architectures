/**
 *
 * SWE3005
 * Introduction to Computer Architectures
 *
 * Project 2: RISC-V Simulator
 *
 * @file simulator.cpp
 *
 */

#include "simulator.h"

#include <bit>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>

using namespace std;

// ================== CPU ==================

void CPU::set_reg(uint32_t index, uint32_t value) {
    if (index != 0) [[likely]] // Writing to x0 has no effect
        regs.at(index) = value;
}

void CPU::dump_registers() const {
    for (size_t i{}; i < regs.size(); i++) {
        cout << format("x{}: 0x{:08x}", i, regs[i]) << endl;
    }
}

// ================== Memory ==================

uint32_t InstMemory::fetch(uint32_t pc) const {
    if (uint32_t index = pc / 4; index < insts.size()) [[likely]]
        return insts[index];

    else [[unlikely]]
        throw std::out_of_range(format("The PC value is out of range: 0x{:08x}", pc));
}

void InstMemory::load_file(string_view file) {
    ifstream fin{file.data(), ios::binary};
    if (!fin)
        throw runtime_error(format("Could not open instruction binary file: {}", file));

    fin.seekg(0, ios::end);
    std::streamsize size{fin.tellg()};
    fin.seekg(0, ios::beg);

    if (size % 4 != 0)
        throw runtime_error(format("Instruction binary file size is not a multiple of 4: {}", file));

    size_t num_insts{static_cast<size_t>(size / 4)};
    insts.resize(num_insts);

    // Read the instruction binary as a whole
    fin.read(reinterpret_cast<char *>(insts.data()), size);

    if constexpr (endian::native != endian::little) {
        for (auto &inst : insts) {
            inst = byteswap(inst);
        }
    }
}

uint8_t &DataMemory::operator[](uint32_t addr) {
    // Check if the address is valid (0x10000000 ~ 0x1000FFFF)
    if (addr < base_addr || addr - base_addr > mem_size - 4) {
        throw out_of_range(format("Data memory access out of range: 0x{:08x}", addr));
    }

    uint32_t offset{addr - base_addr};
    uint8_t *byte_ptr{reinterpret_cast<uint8_t *>(mem.data())};

    return byte_ptr[offset];
}

const uint8_t &DataMemory::operator[](uint32_t addr) const {
    if (addr < base_addr || addr - base_addr > mem_size - 4) {
        throw out_of_range(format("Data memory access out of range: 0x{:08x}", addr));
    }

    uint32_t offset{addr - base_addr};
    const uint8_t *byte_cptr{reinterpret_cast<const uint8_t *>(mem.data())};

    return byte_cptr[offset];
}

uint32_t DataMemory::read(uint32_t addr) const {
    uint32_t offset{addr - base_addr};
    if (addr < base_addr || offset > mem_size - 4) {
        throw out_of_range(format("Data memory read out of range: 0x{:08x}", addr));
    }

    // Maybe addr is not aligned to 4 bytes
    uint32_t index{offset / 4};
    uint32_t shift{(offset % 4) * 8};

    uint32_t word1{mem[index]};

    if (shift == 0) [[likely]]
        return word1; // OK, aligned.

    uint32_t word2{mem[index + 1]};
    return (word1 >> shift) | (word2 << (32 - shift));
}

void DataMemory::write(uint32_t addr, uint32_t value) {
    uint32_t offset{addr - base_addr};
    if (addr < base_addr || offset > mem_size - 4) {
        throw out_of_range(format("Data memory write out of range: 0x{:08x}", addr));
    }

    uint32_t index{offset / 4};
    uint32_t shift{(offset % 4) * 8};

    if (shift == 0) [[likely]] {
        mem[index] = value; // OK, aligned.
        return;
    }

    uint32_t mask1{0xFFFF'FFFFU << shift};
    uint32_t mask2{(1u << shift) - 1};

    mem[index] = (mem[index] & ~mask1) | (value << shift);
    mem[index + 1] = (mem[index + 1] & ~mask2) | (value >> (32 - shift));
}

void DataMemory::load_file(string_view file) {
    if (file.empty()) // In case an empty string is passed
        return;

    ifstream fin{file.data(), ios::binary};
    if (!fin)
        throw runtime_error(format("Could not open data binary file: {}", file));

    fin.seekg(0, ios::end);
    std::streamsize size{fin.tellg()};
    fin.seekg(0, ios::beg);

    if (static_cast<size_t>(size) > mem_size)
        throw runtime_error(format("Data binary file size exceeds data memory size: {}", file));

    if (size == 0)
        return;

    fin.read(reinterpret_cast<char *>(mem.data()), size);
    if constexpr (endian::native != endian::little) {
        for (size_t i{0}; i < static_cast<size_t>(size / sizeof(uint32_t)); i++) {
            mem[i] = byteswap(mem[i]);
        }
    }
}

// ================= Simulator =================

void Simulator::init(string_view binary_file, string_view data_file) {
    inst_mem.load_file(binary_file);
    data_mem.load_file(data_file); // data load is skipped if data_file is empty
}

void Simulator::run() {
    for (size_t count{}; count < max_instructions; count++) {
        if (!step()) {
            DEBUG_PRINT(format("No more instruction, current count: {}", count));
            break; // No more inst. to execute || Invalid inst.
        }
    }

    // Print all registers after the simulation is finished
    cpu.dump_registers();
}

bool Simulator::step() {
    // 1. Instruction Fetch (Check if there's remaining instruction to execute)
    uint32_t pc{cpu.get_pc()};
    if (!inst_mem.is_valid(pc)) [[unlikely]]
        return false; // No more instruction to execute
    uint32_t raw_inst{inst_mem.fetch(pc)};

    // 2. Instruction Decode
    Instruction inst{decode(raw_inst)};
    if (inst.type == InstType::UNKNOWN) [[unlikely]]
        return false; // Invalid instruction!

    // 3. Instruction Execute
    bool pc_changed{false};
    execute(inst, pc_changed);

    // 4. Update PC if branch/jump is not executed
    if (!pc_changed) [[likely]]
        cpu.increase_pc();

    return true;
}

Instruction Simulator::decode(uint32_t inst) {
    switch (opcode_t opcode{extract<6, 0>(inst)}; opcode) {
        using enum opcode_t;
    case op: { // R-format instructions
        uint32_t rd{extract<11, 7>(inst)};
        uint32_t funct3{extract<14, 12>(inst)};
        uint32_t rs1{extract<19, 15>(inst)};
        uint32_t rs2{extract<24, 20>(inst)};
        uint32_t funct7{extract<31, 25>(inst)};

        InstType opr{InstType::UNKNOWN};
        if (funct7 == 0b0000000)
            opr = r_ops1[funct3];
        else if (funct7 == 0b0100000)
            opr = r_ops2[funct3];

        if (opr != InstType::UNKNOWN) [[likely]] // Check if the operation is valid
            return {opr, rd, rs1, rs2, 0};
        break;
    }
    case op_imm:
    case load:
    case jalr: { // I-format instructions
        uint32_t funct3{extract<14, 12>(inst)};
        uint32_t rd{extract<11, 7>(inst)};
        uint32_t rs1{extract<19, 15>(inst)};
        int32_t imm{sign_extend<12>(extract<31, 20>(inst))};

        if (opcode == op_imm) {
            InstType opr{i_ops[funct3]};

            // Check for shift instructions (funct == 0b001 or 0b101)
            if (funct3 == 0b001) { // slli
                if (uint32_t funct7{extract<31, 25>(inst)}; funct7 != 0b0000000) [[unlikely]]
                    break; // Invalid instruction

                imm = extract<24, 20>(inst); // lower imm is shamt
            }
            else if (funct3 == 0b101) { // srli / srai
                if (uint32_t funct7{extract<31, 25>(inst)}; funct7 == 0b0100000)
                    opr = InstType::SRAI;
                else if (funct7 != 0b0000000) [[unlikely]]
                    break; // Neither srai nor srli, invalid.

                imm = extract<24, 20>(inst); // lower imm is shamt
            }
            return {opr, rd, rs1, 0, imm, true};
        }
        else if (opcode == load) { // Only lw is valid in Project2
            if (funct3 == 0b010) [[likely]]
                return {InstType::LW, rd, rs1, 0, imm, true};
        }
        else if (opcode == jalr) {
            if (funct3 == 0b000) [[likely]] // Only funct3 == 0b000 is valid for jalr
                return {InstType::JALR, rd, rs1, 0, imm, true};
        }
        break;
    }
    case store: { // S-format instructions: only sw is valid in Project2
        uint32_t funct3{extract<14, 12>(inst)};
        uint32_t rs1{extract<19, 15>(inst)}; // base register
        uint32_t rs2{extract<24, 20>(inst)}; // source register
        int32_t imm{extract_imm<store>(inst)};

        if (funct3 == 0b010) [[likely]] {
            return {InstType::SW, 0, rs1, rs2, imm, true};
        }
        break;
    }
    case branch: { // SB-format instructions (beq, bne, blt, bge)
        uint32_t funct3{extract<14, 12>(inst)};
        uint32_t rs1{extract<19, 15>(inst)};
        uint32_t rs2{extract<24, 20>(inst)};
        int32_t imm{extract_imm<branch>(inst)};

        if (auto opr{branch_ops[funct3]}; opr != InstType::UNKNOWN) [[likely]] {
            return {opr, 0, rs1, rs2, imm};
        }
        break;
    }
    case lui:
    case auipc: { // U-format instructions (lui, auipc)
        uint32_t rd{extract<11, 7>(inst)};
        int32_t imm{i32(inst & 0xFFFFF000)};

        InstType opr{opcode == lui ? InstType::LUI : InstType::AUIPC};
        return {opr, rd, 0, 0, imm, true};
    }
    case jal: { // UJ-format instruction (jal)
        uint32_t rd{extract<11, 7>(inst)};
        int32_t imm{extract_imm<jal>(inst)};

        return {InstType::JAL, rd, 0, 0, imm};
    }
    default:
        break;
    }

    return {};
}

namespace {
    using alu_func_t = uint32_t (*)(uint32_t, uint32_t);
    const alu_func_t add_ = [](uint32_t a, uint32_t b) { return a + b; };
    const alu_func_t sub_ = [](uint32_t a, uint32_t b) { return a - b; };
    const alu_func_t and_ = [](uint32_t a, uint32_t b) { return a & b; };
    const alu_func_t or_ = [](uint32_t a, uint32_t b) { return a | b; };
    const alu_func_t xor_ = [](uint32_t a, uint32_t b) { return a ^ b; };
    const alu_func_t sll_ = [](uint32_t a, uint32_t b) { return a << (b & 0x1F); };
    const alu_func_t srl_ = [](uint32_t a, uint32_t b) { return a >> (b & 0x1F); };
    const alu_func_t sra_ = [](uint32_t a, uint32_t b) { return u32(i32(a) >> (b & 0x1F)); };
    const alu_func_t slt_ = [](uint32_t a, uint32_t b) { return i32(a) < i32(b) ? 1u : 0u; };

    using branch_func_t = bool (*)(uint32_t, uint32_t);
    const branch_func_t beq_ = [](uint32_t a, uint32_t b) { return a == b; };
    const branch_func_t bne_ = [](uint32_t a, uint32_t b) { return a != b; };
    const branch_func_t blt_ = [](uint32_t a, uint32_t b) { return i32(a) < i32(b); };
    const branch_func_t bge_ = [](uint32_t a, uint32_t b) { return i32(a) >= i32(b); };
}

void Simulator::execute(const Instruction &inst, bool &pc_changed) {
    using enum InstType;

    pc_changed = false;
    uint32_t operand1{cpu.get_reg(inst.rs1)};
    uint32_t operand2{cpu.get_reg(inst.rs2)};
    uint32_t alu_op2{inst.alu_src ? u32(inst.imm) : operand2};

    if (inst.type <= SLTI) { // Arithmetic & Logics
        static array alu_ops{add_, sub_, add_, and_, or_, xor_, and_, or_, xor_, sll_, srl_, sra_, sll_, srl_, sra_, slt_, slt_};
        cpu.set_reg(inst.rd, alu_ops[i32(inst.type)](operand1, alu_op2));
        return;
    }
    if (inst.type >= BEQ && inst.type <= BGE) { // Branches
        static array branch_ops{beq_, bne_, blt_, bge_};
        if (branch_ops[i32(inst.type) - i32(BEQ)](operand1, operand2)) {
            cpu.set_pc(cpu.get_pc() + u32(inst.imm));
            pc_changed = true;
        }
        return;
    }
    switch (inst.type) {
    // Load immediates
    case InstType::AUIPC:
        cpu.set_reg(inst.rd, cpu.get_pc() + u32(inst.imm));
        break;
    case InstType::LUI:
        cpu.set_reg(inst.rd, u32(inst.imm));
        break;
    // Jumps
    case InstType::JAL:
        cpu.set_reg(inst.rd, cpu.get_pc() + 4);
        cpu.set_pc(cpu.get_pc() + u32(inst.imm));
        pc_changed = true;
        break;
    case InstType::JALR: {
        uint32_t target_pc = (operand1 + u32(inst.imm)) & ~1U; // Mask the LSB to 0
        cpu.set_reg(inst.rd, cpu.get_pc() + 4);
        cpu.set_pc(target_pc);
        pc_changed = true;
        break;
    }
    // Memory & stdio
    case InstType::LW: {
        uint32_t target{operand1 + u32(inst.imm)};
        if (target == 0x20000000) { // stdin
            int32_t input_val{0};
            cin >> input_val;
            cpu.set_reg(inst.rd, u32(input_val));
        }
        else {
            cpu.set_reg(inst.rd, data_mem.read(target));
        }
        break;
    }
    case InstType::SW: {
        uint32_t target{operand1 + u32(inst.imm)};
        if (target == 0x20000000) { // stdout the low 8 bits
            char value_8bit = static_cast<char>(operand2 & 0xFF);
            cout << value_8bit;
        }
        else {
            data_mem.write(target, operand2);
        }
        break;
    }
    default:
        break;
    }
}
