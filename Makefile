CXX ?= g++
OUT ?= build
CXXFLAGS ?= -O2
FLAGS = -std=c++20 -Iinclude -Wall -Wextra -Wpedantic -Wconversion $(CXXFLAGS)
LIB = $(OUT)/libhne.a
OBJS = $(OUT)/contract.o $(OUT)/engine.o $(OUT)/journal.o $(OUT)/mind.o
.PHONY: all test demo bench sanitize clean
all: $(OUT)/contract_demo $(OUT)/hne_contract $(OUT)/hne_compare $(OUT)/hne_observer $(OUT)/hne_demo $(OUT)/hne_tests $(OUT)/hne_bench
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
test: $(OUT)/hne_tests $(OUT)/hne_observer $(OUT)/hne_contract $(OUT)/hne_compare
	$<
	$(OUT)/hne_observer
	$(OUT)/hne_contract
	$(OUT)/hne_compare
demo: $(OUT)/contract_demo $(OUT)/hne_demo
	$<
	$(OUT)/hne_demo
bench: $(OUT)/hne_bench
	$<
sanitize:
	$(MAKE) OUT=build/san CXXFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie" test
clean:
	rm -rf build

$(OUT)/hne_compare: experiments/compare.cpp examples/cases.hpp $(LIB)
	$(CXX) $(FLAGS) $< $(LIB) -o $@
$(OUT)/hne_contract: tests/contract.cpp $(LIB)
	$(CXX) $(FLAGS) $< $(LIB) -o $@
$(OUT)/original_%: experiments/original/%.cpp examples/cases.hpp $(LIB)
	$(CXX) $(FLAGS) -I. $< $(LIB) -o $@
.PHONY: reproduce compare
compare: $(OUT)/hne_compare
	$<
reproduce: $(OUT)/original_swap $(OUT)/original_rewards $(OUT)/hne_compare
	$(OUT)/original_swap > $(OUT)/original_swap.csv
	diff -u experiments/original/swap.csv $(OUT)/original_swap.csv
	$(OUT)/original_rewards > $(OUT)/original_rewards.csv
	diff -u experiments/original/rewards.csv $(OUT)/original_rewards.csv
	$(OUT)/hne_compare --swap > $(OUT)/swap.csv
	$(OUT)/hne_compare --rewards > $(OUT)/rewards.csv
	diff -u experiments/swap.csv $(OUT)/swap.csv
	diff -u experiments/rewards.csv $(OUT)/rewards.csv
$(OUT)/contract_demo: examples/contract_demo.cpp $(LIB)
	$(CXX) $(FLAGS) $< $(LIB) -o $@
