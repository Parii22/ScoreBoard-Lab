CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic
TARGET := scoreboard_lab

all: $(TARGET)

$(TARGET): main.cpp Student.h Scoreboard.h SortingApproach.h HeapApproach.h FrequencyArray.h Benchmark.h TestCases.h
	$(CXX) $(CXXFLAGS) main.cpp -o $(TARGET)

test: $(TARGET)
	./$(TARGET) --test

benchmark: $(TARGET)
	./$(TARGET) --benchmark

clean:
	rm -f $(TARGET)

.PHONY: all test benchmark clean
