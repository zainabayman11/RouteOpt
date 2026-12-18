# RouteOpt build file.
#   make test    build and run all automated tests
#   make clean   delete compiled files

CXX      := clang++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra
BUILD    := build

.PHONY: test clean

test: $(BUILD)/test_tsp
	./$(BUILD)/test_tsp

$(BUILD)/test_tsp: tests/test_tsp.cpp src/tsp.h
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -rf $(BUILD)
