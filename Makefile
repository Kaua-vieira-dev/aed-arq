CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -std=c11 -Iinclude -O2

CORE_SRCS = src/ula.c src/microcode.c src/parser.c src/cpu.c
SIM_SRCS  = $(CORE_SRCS) src/main.c
TEST_SRCS = $(CORE_SRCS) tests/test_cpu.c

TARGET    = cpu_sim
TEST_BIN  = test_cpu

.PHONY: all run demo test clean

all: $(TARGET)

$(TARGET): $(SIM_SRCS) include/cpu.h
	$(CC) $(CFLAGS) $(SIM_SRCS) -o $(TARGET)

$(TEST_BIN): $(TEST_SRCS) include/cpu.h
	$(CC) $(CFLAGS) $(TEST_SRCS) -o $(TEST_BIN)

run: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	./$(TARGET) --run examples/exemplo.asm

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(TARGET) $(TEST_BIN)
