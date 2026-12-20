# Makefile for project 2

# Compliation flags (Using C++20)
CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++20

# Debug flag. To use this, run `make DEBUG=1` to enable debug mode.
ifeq ($(DEBUG), 1)
    CXXFLAGS += -DDEBUG
endif

# Executable file
TARGET = riscv-sim

# Source files and object files
SRCS = $(wildcard *.cpp)
OBJS = $(SRCS:.cpp=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

main.o: main.cpp proj2.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

simulator.o: simulator.cpp proj2.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
