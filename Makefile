CXX ?= g++
OUT ?= build
CXXFLAGS ?= -O2
FLAGS = -std=c++20 -Iinclude -Wall -Wextra -Wpedantic -Wconversion $(CXXFLAGS)
LIB = $(OUT)/libhne.a
OBJS = $(OUT)/engine.o $(OUT)/journal.o $(OUT)/mind.o
.PHONY: all test demo bench sanitize clean
all: $(OUT)/hne_observer $(OUT)/hne_demo $(OUT)/hne_tests $(OUT)/hne_bench
$(OUT):
	mkdir -p $@
$(OUT)/%.o: src/%.cpp include/hne/engine.hpp | $(OUT)
	$(CXX) $(FLAGS) -c $< -o $@
$(LIB): $(OBJS)
	ar rcs $@ $^
$(OUT)/hne_demo: examples/demo.cpp examples/cases.hpp $(LIB)
	$(CXX) $(FLAGS) $< $(LIB) -o $@
$(OUT)/hne_tests: tests/test.cpp examples/cases.hpp $(LIB)
	$(CXX) $(FLAGS) $< $(LIB) -o $@
$(OUT)/hne_bench: tests/bench.cpp $(LIB)
	$(CXX) $(FLAGS) $< $(LIB) -o $@
$(OUT)/hne_observer: tests/observer.cpp $(LIB)
	$(CXX) $(FLAGS) $< $(LIB) -o $@
test: $(OUT)/hne_tests $(OUT)/hne_observer
	$<
	$(OUT)/hne_observer
demo: $(OUT)/hne_demo
	$<
bench: $(OUT)/hne_bench
	$<
sanitize:
	$(MAKE) OUT=build/san CXXFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie" test
clean:
	rm -rf build
