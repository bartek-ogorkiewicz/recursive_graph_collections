CC = gcc
CXX = g++
CFLAGS = -Wall -Wextra -O2 -std=c23 -Isolution
CXXFLAGS = -Wall -Wextra -O2 -std=c++23 -Isolution

SRC = solution/recursive_graph_collections.cpp
HDR = solution/recursive_graph_collections.h
B = build

PROGS = $(B)/example_1 $(B)/example_2_a $(B)/example_2_b \
        $(B)/test_levels_4 $(B)/test_levels_16 \
        $(B)/test_functions_c_4 $(B)/test_functions_c_16 \
        $(B)/test_functions_cpp_4 $(B)/test_functions_cpp_16

.PHONY: all test valgrind clean

all: $(PROGS)

$(B):
	mkdir -p $@

$(B)/rgc_%.o: $(SRC) $(HDR) | $(B)
	$(CXX) $(CXXFLAGS) -DLEVEL_MAX=$* -c $< -o $@

$(B)/test_levels_%.o: tests/test_levels.c $(HDR) | $(B)
	$(CC) $(CFLAGS) -DLEVEL_MAX=$* -c $< -o $@

$(B)/test_functions_c_%.o: tests/test_functions.c $(HDR) | $(B)
	$(CC) $(CFLAGS) -DLEVEL_MAX=$* -c $< -o $@

$(B)/test_functions_cpp_%.o: tests/test_functions.cpp $(HDR) | $(B)
	$(CXX) $(CXXFLAGS) -DLEVEL_MAX=$* -c $< -o $@

$(B)/example_1.o: tests/recursive_graph_collections_example_1.c $(HDR) | $(B)
	$(CC) $(CFLAGS) -c $< -o $@

$(B)/example_2.o: tests/recursive_graph_collections_example_2.cpp $(HDR) | $(B)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(B)/example_1: $(B)/example_1.o $(B)/rgc_4.o
	$(CXX) $^ -o $@

$(B)/example_2_a: $(B)/example_2.o $(B)/rgc_16.o
	$(CXX) $^ -o $@

$(B)/example_2_b: $(B)/rgc_16.o $(B)/example_2.o
	$(CXX) $^ -o $@

$(B)/test_levels_4: $(B)/test_levels_4.o $(B)/rgc_4.o
	$(CXX) $^ -o $@

$(B)/test_levels_16: $(B)/test_levels_16.o $(B)/rgc_16.o
	$(CXX) $^ -o $@

$(B)/test_functions_c_4: $(B)/test_functions_c_4.o $(B)/rgc_4.o
	$(CXX) $^ -o $@

$(B)/test_functions_c_16: $(B)/test_functions_c_16.o $(B)/rgc_16.o
	$(CXX) $^ -o $@

$(B)/test_functions_cpp_4: $(B)/test_functions_cpp_4.o $(B)/rgc_4.o
	$(CXX) $^ -o $@

$(B)/test_functions_cpp_16: $(B)/rgc_16.o $(B)/test_functions_cpp_16.o
	$(CXX) $^ -o $@

test: all
	./$(B)/example_1
	./$(B)/example_2_a
	./$(B)/example_2_b
	./$(B)/test_levels_4
	./$(B)/test_levels_16
	./$(B)/test_functions_c_4
	./$(B)/test_functions_c_16
	./$(B)/test_functions_cpp_4
	./$(B)/test_functions_cpp_16
	@echo OK

valgrind: all
	valgrind -q --leak-check=full --error-exitcode=1 ./$(B)/example_2_a
	valgrind -q --leak-check=full --error-exitcode=1 ./$(B)/test_functions_c_4
	valgrind -q --leak-check=full --error-exitcode=1 ./$(B)/test_functions_cpp_4

clean:
	rm -rf $(B)
