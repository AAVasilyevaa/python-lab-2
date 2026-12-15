CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -pedantic
TARGET = svg_lab
ifeq ($(OS),Windows_NT)
TARGET = svg_lab.exe
endif

$(TARGET): main.cpp svg.hpp
	$(CXX) $(CXXFLAGS) -std=c++17 main.cpp -o $@
