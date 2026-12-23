# RouteOpt build file.
#   make test       build and run all automated tests
#   make build      build the command-line tool and the benchmark runner
#   make reproduce  run every experiment and draw the figures (about 10 minutes)
#   make clean      delete compiled files
CXX      := clang++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra
BUILD    := build
HEADERS  := src/tsp.h src/generators.h

.PHONY: test build reproduce clean

test: $(BUILD)/test_tsp
	./$(BUILD)/test_tsp

build: $(BUILD)/routeopt $(BUILD)/benchmark

$(BUILD)/test_tsp: tests/test_tsp.cpp $(HEADERS)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD)/routeopt: src/main.cpp $(HEADERS)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BUILD)/benchmark: src/benchmark.cpp $(HEADERS)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

reproduce:
	sh scripts/reproduce.sh

clean:
	rm -rf $(BUILD)
