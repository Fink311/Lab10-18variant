CC ?= gcc
CPPFLAGS ?= -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2

SRC := src/main.c src/maze_io.c src/bfs.c src/move.c src/render.c
OBJ := $(SRC:.c=.o)

ifeq ($(OS),Windows_NT)
TARGET := maze.exe
else
TARGET := maze
endif

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@

src/%.o: src/%.c include/maze.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	$(RM) $(TARGET) $(OBJ)
