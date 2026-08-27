CC = gcc
CFLAGS = -Wall -Wextra -g -ggdb -gdwarf-4 -O0
TEST_CFLAGS = $(CFLAGS) -DUNIT_TEST
LIBS = -lcmocka

all: input_main test_input

# Compile input.c normally for input_main
input_main.o: input.c
	$(CC) $(CFLAGS) -c input.c -o input_main.o

# Compile input.c with UNIT_TEST defined for test_input
input.o: input.c
	$(CC) $(TEST_CFLAGS) -c input.c -o input.o

# Compile test_input.c
test_input.o: test_input.c
	$(CC) $(CFLAGS) -c test_input.c -o test_input.o

# Build input_main executable
input_main: input_main.o
	$(CC) -o input_main input_main.o

# Build test_input executable
test_input: test_input.o input.o
	$(CC) -o test_input test_input.o input.o $(LIBS)

# Run tests
test: test_input
	@echo "\nRunning tests..."
	./test_input

# Clean rule
clean:
	@echo "Cleaning up..."
	rm -fv input_main test_input *.o

.PHONY: all clean test
