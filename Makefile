CC = gcc
FLAGS = -Wall -Wextra -pedantic -ggdb -I./include/ -std=c11
TARGET = main
BUILD_DIR = build

.PHONY: all clear

all: $(BUILD_DIR) $(TARGET)

$(BUILD_DIR):
	mkdir -p $@

$(TARGET): main.c
	$(CC) $(FLAGS) $^ -o $(BUILD_DIR)/$@

clear:
	rm -rf $(BUILD_DIR)

test:
	./test.sh
