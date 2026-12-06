CXX := g++
CXXFLAGS := -std=c++20 -O3 -Wall -Wextra
TARGET := build/nqueen
SOURCES := src/main.cpp src/nqueen.cpp

.PHONY: all verify benchmark clean

all: $(TARGET)

$(TARGET): $(SOURCES) src/nqueen.hpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) -Isrc $(SOURCES) -o $(TARGET)

verify: $(TARGET)
	./$(TARGET) --verify

benchmark: $(TARGET)
	mkdir -p results
	./$(TARGET) --all

clean:
	rm -rf build
