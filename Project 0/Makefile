# Makefile for Project 0
CXX=g++
CXXFLAGS=-std=c++20

SRCS=main.cpp

TARGET=proj0

OBJS := $(patsubst %.cpp,%.o,$(SRCS))

all: $(TARGET)

%.o:%.cpp
	$(CXX) $(CXXFLAGS) $< -c -o $@

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

.PHONY: clean
clean:
	rm -f $(OBJS) $(TARGET)

