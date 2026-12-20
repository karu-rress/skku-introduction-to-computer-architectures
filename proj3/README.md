# Project 3 (10,000-Line Project): Spike RISC-V Simulator

**Goal 1:**  
Use the RISC-V simulator's cache simulation functionality to **find the best cache configuration** for the given applications.

**Goal 2:**  
Study the cache simulation in the Spike RISC-V instruction simulator, and **modify the simulator to implement the LRU replacement algorithm**.

## Building Spike RISC-V Simulator
Go to Project 3 directory
```bash
$ cd Project3
```

Create a "build" directory and go to it
```bash
$ mkdir build && cd build
```

Run configuration in the build directory
```bash
$ ../riscv-isa-sim/configure
```

Run compilation in the build directory
```bash
$ make
```

## Goal 1: Finding the Best Cache Configuration
- For Goal 1, use unmodified Spike v1.1.0 with a 16KiB data cache and 64-byte blocks.
- For EACH application, find the configuration with the lowest D-cache miss rate.
- Write the result in the text file named `goal1.txt`.
- Use the application order listed below.
  - `CCa`, `CCe`, `CCh`, `CCh_st`, `CCl`, `CCm`, `CF1`, `CRd`, `CRf`, `CRm`, `CS1`, `CS3`, `DP1d`, `DP1f`, `DPcvt`, `DPT`, `DPTd`, `ED1`, `EF`, `EI`, `EM1`, `EM5`, `M_Dyn`, `MC`, `MCS`, `MD`, `MI`, `MIM`, `MIM2`, `MIP`, `ML2`, `ML2_BW_ld`, `ML2_BW_ldst`, `ML2_BW_st`, `ML2_st`, `MM`, `MM_st`, `STc`, `STL2`, `STL2b`

## Goal 2: Modify the Cache Replacement Algorithm
- The current Spike simulator models a random replacement algorithm.
- Implement **true LRU** for all nine cache configurations.
- In addition to the modified source code, you need to measure how the cache behavior changed with the LRU replacement algorithm.
- Using LRU, repeat the same nine configurations for each of the 40 applications and record the best configuration and its miss rate.
  - Write the result in the text file named `goal2.txt` and include it in your submission.


## Notes
- `run.py` is a Python script that automates the execution of the Spike RISC-V simulator for various cache configurations and applications. It collects results and generates output files for analysis.
- The modified files in Project 3 are [`riscv-isa-sim/riscv/cachesim.cc`](./riscv-isa-sim/riscv/cachesim.cc) and [`riscv-isa-sim/riscv/cachesim.h`](./riscv-isa-sim/riscv/cachesim.h), where the LRU replacement algorithm is implemented.
