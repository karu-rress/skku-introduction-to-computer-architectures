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

#include <format>
#include <fstream>
#include <functional>
#include <iostream>

using namespace std;

// ================== CPU ==================

void CPU::dump_registers() const {
    for (int i{0}; i < regs.size(); i++) {
        cout << format("x{}: 0x{:08x}", i, regs[i]) << endl;
    }
}

// ================== Memory ==================

uint32_t InstMemory::fetch(uint32_t pc) const {
    if (uint32_t index = pc / 4; index < insts.size()) [[likely]] {
        return insts[index];
    }
    else [[unlikely]] {
        throw std::out_of_range(format("The PC value is out of range: 0x{:08x}", pc));
    }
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

    size_t num_insts{static_cast<size_t>(size / sizeof(uint32_t))};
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
    if (addr < base_addr || addr >= base_addr + mem_size) {
        throw out_of_range(format("Data memory access out of range: 0x{:08x}", addr));
    }

    uint32_t offset{addr - base_addr};
    uint8_t *byte_ptr{reinterpret_cast<uint8_t *>(mem.data())};

    return byte_ptr[offset];
}

const uint8_t &DataMemory::operator[](uint32_t addr) const {
    if (addr < base_addr || addr >= base_addr + mem_size) {
        throw out_of_range(format("Data memory access out of range: 0x{:08x}", addr));
    }

    uint32_t offset{addr - base_addr};
    const uint8_t *byte_cptr{reinterpret_cast<const uint8_t *>(mem.data())};
    return byte_cptr[offset];
}

uint32_t DataMemory::read(uint32_t addr) const {
    if (addr < base_addr || addr >= base_addr + mem_size) {
        throw out_of_range(format("Data memory access out of range: 0x{:08x}", addr));
    }

    uint32_t offset{addr - base_addr};
    uint32_t index{offset / 4};
    return mem[index];
}

uint32_t DataMemory::read(uint32_t addr) const {
    if (addr < base_addr || addr >= base_addr + mem_size) {
        throw out_of_range(format("Data memory access out of range: 0x{:08x}", addr));
    }

    uint32_t index{(addr - base_addr) / 4};
    return mem[index];
}

void DataMemory::write(uint32_t addr, uint32_t value) {
    if (addr < base_addr || addr >= base_addr + mem_size) {
        throw out_of_range(format("Data memory access out of range: 0x{:08x}", addr));
    }

    uint32_t index{(addr - base_addr) / 4};
    mem[index] = value;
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

    /// TODO: is this necessary?
    // std::fill(begin(mem), end(mem), 0xFFFFFFFF);

    if (size > 0) {
        fin.read(reinterpret_cast<char *>(mem.data()), size);

        if constexpr (endian::native != endian::little) {
            for (size_t i{0}; i < static_cast<size_t>(size / sizeof(uint32_t)); i++) {
                mem[i] = byteswap(mem[i]);
            }
        }
    }
}

// ================= Simulator =================

void Simulator::init(string_view binary_file, string_view data_file) {
    inst_mem.load_file(binary_file);
    data_mem.load_file(data_file); // data load is skipped if data_file is empty
}

void Simulator::run() {
    size_t count;

    // while count < max_instructions && there's remaining instruction to execute
    while (count < max_instructions) {
        if (!step())
            break; // No more instruction to execute

        count++;
    }

    cpu.dump_registers();
}

bool Simulator::step() {
    // 1. Instruction Fetch (Check if there's remaining instruction to execute)
    uint32_t pc{cpu.get_pc()};
    if (!inst_mem.is_valid(pc)) [[unlikely]] {
        return false; // No more instruction to execute
    }
    uint32_t raw_inst{inst_mem.fetch(pc)};

    // 2. Instruction Decode
    Instruction inst{decode(raw_inst)};
    if (inst.type == InstType::UNKNOWN) [[unlikely]] {
        return false; // Invalid instruction!
    }

    // 3. Instruction Execute
    bool pc_changed{false};
    execute(inst, pc_changed);

    // 4. Update PC if branch/jump is not executed
    if (!pc_changed) [[likely]] {
        cpu.increase_pc();
    }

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
            return {opr, {.alu_op = 0b10, .reg_write = true}, rd, rs1, rs2, 0};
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
            //    type, ctrl, rd, rs1, rs2, imm
            return {opr, {.alu_op = 0b10, .alu_src = true, .reg_write = true}, rd, rs1, 0, imm};
        }
        else if (opcode == load) { // Only lw is valid in Project2
            if (funct3 == 0b010) [[likely]]
                return {InstType::LW, {0b00, false, true, false, true, true, true}, rd, rs1, 0, imm};
        }
        else if (opcode == jalr) {
            if (funct3 == 0b000) [[likely]] // Only funct3 == 0b000 is valid for jalr
                return {InstType::JALR, {.alu_op = 0b00, .alu_src = true, .reg_write = true}, rd, rs1, 0, imm};
        }
        break;
    }
    case store: { // S-format instructions: only sw is valid in Project2
        uint32_t funct3{extract<14, 12>(inst)};
        uint32_t rs1{extract<19, 15>(inst)}; // base register
        uint32_t rs2{extract<24, 20>(inst)}; // source register
        int32_t imm{extract_imm<store>(inst)};

        if (funct3 == 0b010) [[likely]] {
            return {InstType::SW, {.alu_op = 0b00, .mem_write = true, .alu_src = true}, 0, rs1, rs2, imm};
        }
        break;
    }
    case branch: { // SB-format instructions (beq, bne, blt, bge)
        uint32_t funct3{extract<14, 12>(inst)};
        uint32_t rs1{extract<19, 15>(inst)};
        uint32_t rs2{extract<24, 20>(inst)};
        int32_t imm{extract_imm<branch>(inst)};

        if (auto opr{branch_ops[funct3]}; opr != InstType::UNKNOWN) [[likely]] {
            return {opr, {.alu_op = 0b01, .branch = true}, 0, rs1, rs2, imm};
        }
        break;
    }
    case lui:
    case auipc: { // U-format instructions (lui, auipc)
        uint32_t rd{extract<11, 7>(inst)};
        int32_t imm{static_cast<int32_t>(inst & 0xFFFFF000)};

        InstType opr{opcode == lui ? InstType::LUI : InstType::AUIPC};
        return {opr, {.alu_op = 0b00, .alu_src = true, .reg_write = true}, rd, 0, 0, imm};
    }
    case jal: { // UJ-format instruction (jal)
        uint32_t rd{extract<11, 7>(inst)};
        int32_t imm{extract_imm<jal>(inst)};

        return {InstType::JAL, {.reg_write = true}, rd, 0, 0, imm};
    }
    default:
        break;
    }

    return {};
}

namespace {
    using alu_func_t = uint32_t (*)(uint32_t, uint32_t);
    auto add_ = [](uint32_t a, uint32_t b) { return a + b; };
    auto sub_ = [](uint32_t a, uint32_t b) { return a - b; };
    auto and_ = [](uint32_t a, uint32_t b) { return a & b; };
    auto or_ = [](uint32_t a, uint32_t b) { return a | b; };
    auto xor_ = [](uint32_t a, uint32_t b) { return a ^ b; };
    /// TODO: imm이 들어왔는데 b > 32면 오류 아닌가..
    auto sll_ = [](uint32_t a, uint32_t b) { return a << (b & 0x1F); };
    auto srl_ = [](uint32_t a, uint32_t b) { return a >> (b & 0x1F); };
    auto sra_ = [](uint32_t a, uint32_t b) { return static_cast<uint32_t>(static_cast<int32_t>(a) >> (b & 0x1F)); };
    auto slt_ = [](uint32_t a, uint32_t b) { return static_cast<int32_t>(a) < static_cast<int32_t>(b) ? 1u : 0u; };

    using branch_func_t = bool (*)(uint32_t, uint32_t);
    auto beq_ = [](uint32_t a, uint32_t b) { return a == b; };
    auto bne_ = [](uint32_t a, uint32_t b) { return a != b; };
    auto blt_ = [](uint32_t a, uint32_t b) { return static_cast<int32_t>(a) < static_cast<int32_t>(b); };
    auto bge_ = [](uint32_t a, uint32_t b) { return static_cast<int32_t>(a) >= static_cast<int32_t>(b); };
}

void Simulator::execute(const Instruction &inst, bool &pc_changed) {
    pc_changed = false;

    uint32_t operand1{cpu.get_reg(inst.rs1)};
    uint32_t operand2{cpu.get_reg(inst.rs2)};
    if (inst.ctrl.alu_src) {
        // ALU doesn't care about the sign
        operand2 = static_cast<uint32_t>(inst.imm);
    }

    if (inst.type <= InstType::SLTI) {
        // Arithmetic & Logics
        static array<alu_func_t, 18> alu_ops{add_, sub_, add_, and_, or_, xor_, and_, or_, xor_, sll_, srl_, sra_, sll_, srl_, sra_, slt_, slt_};
        cpu.set_reg(inst.rd, alu_ops[(int)inst.type](operand1, operand2));
        return;
    }
    if (inst.type >= InstType::BEQ && inst.type <= InstType::BGE) {
        // Branches
        static array<branch_func_t, 4> branch_ops{beq_, bne_, blt_, bge_};
        if (branch_ops[(int)inst.type - (int)InstType::BEQ](operand1, operand2)) {
            cpu.set_pc(cpu.get_pc() + static_cast<uint32_t>(inst.imm));
            pc_changed = true;
        }
        return;
    }
    switch (inst.type) {
    // Load immediates
    case InstType::AUIPC:
        cpu.set_reg(inst.rd, cpu.get_pc() + static_cast<uint32_t>(inst.imm));
        break;
    case InstType::LUI:
        cpu.set_reg(inst.rd, static_cast<uint32_t>(inst.imm));
        break;
    // Jumps
    case InstType::JAL:
        cpu.set_reg(inst.rd, cpu.get_pc() + 4);
        cpu.set_pc(cpu.get_pc() + static_cast<uint32_t>(inst.imm));
        pc_changed = true;
        break;
    case InstType::JALR: {
        uint32_t target_pc = (operand1 + static_cast<uint32_t>(inst.imm)) & ~1U; // Mask the LSB to 0
        cpu.set_reg(inst.rd, cpu.get_pc() + 4);
        cpu.set_pc(target_pc);
        pc_changed = true;
        break;
    }
    // Memory & stdio
    case InstType::LW: {
        uint32_t target{operand1 + static_cast<uint32_t>(inst.imm)};
        if (target == 0x20000000) { // stdin
            int32_t input_val{0};
            cin >> input_val;
            cpu.set_reg(inst.rd, static_cast<uint32_t>(input_val));
        }
        else {
            cpu.set_reg(inst.rd, data_mem.read(target));
        }
        break;
    }
    case InstType::SW: {
        uint32_t target{operand1 + static_cast<uint32_t>(inst.imm)};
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
