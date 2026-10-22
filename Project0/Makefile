# Makefile for Project 0

CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra

SRCS = main.cpp

TARGET = riscv-sim

OBJS := $(patsubst %.cpp,%.o,$(SRCS))

.PHONY: all clean

all: $(TARGET)

%.o:%.cpp
	$(CXX) $(CXXFLAGS) $< -c -o $@

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

clean:
	rm -f $(OBJS) $(TARGET)
