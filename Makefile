# ==========================================
# Smart Parking System - Makefile
# ==========================================
# Usage:
#   make          - Build the project
#   make run      - Build and run
#   make clean    - Remove build artifacts
# ==========================================

CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iinclude
LDFLAGS = -lraylib -lm
SRC = src/main.c
TARGET = build/smart_parking

# Platform detection
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    # macOS specific
    LDFLAGS += -framework CoreVideo -framework IOKit -framework Cocoa
endif

# Default target
.PHONY: all
all: $(TARGET)

# Build target
$(TARGET): $(SRC)
	@mkdir -p build
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)
	@echo "✓ Build successful: $(TARGET)"

# Run target
.PHONY: run
run: $(TARGET)
	./$(TARGET)

# Clean target
.PHONY: clean
clean:
	rm -rf build/
	rm -f *.o
	@echo "✓ Cleaned build artifacts"

# Help target
.PHONY: help
help:
	@echo "Smart Parking System - Build Help"
	@echo "=================================="
	@echo "make          - Build the project"
	@echo "make run      - Build and run"
	@echo "make clean    - Remove build artifacts"
	@echo "make help     - Show this message"