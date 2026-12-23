# SPDX-License-Identifier: GPL-3.0-or-later
#
# TOM - Talking Output Machine
# Copyright (C) 2026 <Alan Crispin>
#
# Build file for the TOM text-to-speech synthesizer.
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -O2 -pthread
TARGET = tom
SOURCES = src/main.cpp src/scheduler.cpp src/wave_generator.cpp src/text_frontend.cpp
HDR := src/dictionary.hpp src/lookup_tables.hpp src/scheduler.hpp src/wave_generator.hpp
OBJECTS = $(SOURCES:.cpp=.o)


# Default target
all: $(TARGET)

# Link object files into executable
$(TARGET): $(OBJECTS) $(HDR)
	$(CXX) $(OBJECTS) -o $(TARGET) -lm

# Compile source files to object files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(OBJECTS) $(TARGET) *.wav

.PHONY: clean
