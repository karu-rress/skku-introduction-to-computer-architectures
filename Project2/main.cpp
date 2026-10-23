/**
 *
 * SWE3005
 * Introduction to Computer Architectures
 *
 * Project 2: RISC-V Simulator
 *
 * @file main.cpp
 * @note This project uses C++20 standard
 *
 */

#include <format>
#include <iostream>
#include <string>

#include "proj2.hpp"
#include "simulator.h"

using namespace std;

int main(int argc, char *argv[]) {
    if (argc < 3 || argc > 4) { // Check the command-line argument
        cerr << format("Usage: {} <inst_file> [data_file] <max_insts>", argv[0]) << endl;
        return 1;
    }

    size_t max_instructions; // Maximum number of instructions to execute

    try {
        max_instructions = stoull(argv[argc - 1]);
        DEBUG_PRINT(format("Max instructions: {}", max_instructions));

        Simulator sim{max_instructions};
        if (argc == 3)
            sim.init(argv[1]);
        else if (argc == 4)
            sim.init(argv[1], argv[2]);

        sim.run();
    }
    catch (const exception &e) {
        cerr << format("Error: {}", e.what()) << endl;
        return 1;
    }
    catch (...) {
        cerr << "Error: Unknown exception" << endl;
        return 1;
    }

    return 0;
}
