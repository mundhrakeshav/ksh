# Makefile for a C project with debug and release build modes

# ======== Basic Configuration ========

# Compiler
CC := gcc

# Executable name
# The final program will be named 'my_app' for release and 'my_app_debug' for debug
TARGET := app

# Source directory
# Place all your .c files in a 'src' directory
SRC_DIR := src

# Build directory
# Object files and other build artifacts will be stored here
BUILD_DIR := build

# ======== Source Files ========

# --- MODIFIED: Recursively find all .c files in the source directory ---
# This now searches through all subdirectories of 'src'
SRCS := $(shell find $(SRC_DIR) -name '*.c')

# Create a list of object files (.o) from the source files (.c)
# This replaces the 'src/' prefix with 'build/' and the '.c' suffix with '.o'
# For example, "src/utils/card.c" becomes "build/utils/card.o"
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

# ======== Compiler and Linker Flags ========

# Common flags for all builds
# -Wall: Enable all standard warnings
# -Wextra: Enable extra (but still useful) warnings
# -Iinclude: Tell the compiler to look for header files in an 'include' directory
CPPFLAGS := -Iinclude

# Linker flags
# -lm: Link against the math library (if you use functions from math.h)
LDFLAGS := -lm

# --- Build Mode Specific Flags ---

# Default build mode is 'debug'
# You can override this from the command line: make MODE=release
MODE ?= debug

# Flags for Release Mode (for production)
# -O2: Optimization level 2. Good balance of performance and compilation time.
# -DNDEBUG: Disables assert() calls and other debugging code.
CFLAGS_RELEASE := -O2 -DNDEBUG

# Flags for Debug Mode (for development)
# -g: Include debugging symbols (for use with GDB)
# -O0: No optimization, which makes debugging more predictable.
CFLAGS_DEBUG := -g -O0

# Select the flags based on the chosen MODE
ifeq ($(MODE),debug)
    CFLAGS := $(CFLAGS_DEBUG)
    TARGET_NAME := $(TARGET)_debug
else
    CFLAGS := $(CFLAGS_RELEASE)
    TARGET_NAME := $(TARGET)
endif

# Combine all compiler flags
CFLAGS += -Wall -Wextra

# ======== Build Rules ========

# The '.PHONY' directive tells make that these are not actual files.
# This prevents conflicts if a file with the same name as a target exists.
.PHONY: all clean debug release run

# The default target, executed when you just run 'make'
all: $(TARGET_NAME)

# Rule to build the release version
# Usage: make release
release:
	$(MAKE) all MODE=release

# Rule to build the debug version
# Usage: make debug
debug:
	$(MAKE) all MODE=debug

# Rule to link the final executable
# $@ is the target name (e.g., 'my_app')
# $^ is the list of all prerequisites (all .o files)
$(TARGET_NAME): $(OBJS)
	@echo "Linking executable: $@"
	$(CC) $(LDFLAGS) -o $@ $^

# Pattern rule to compile .c files into .o files
# $< is the first prerequisite (the .c file)
# $@ is the target name (the .o file)
# The command creates the build directory if it doesn't exist before compiling.
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	# --- MODIFIED: Create the target directory before compiling ---
	# This ensures subdirectories like 'build/utils' or 'build/svc' are created.
	@mkdir -p $(@D)
	@echo "Compiling: $< -> $@"
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Rule to run the application
# This depends on the 'all' target to ensure the program is built before running.
run: all
	@echo "Running application: ./$(TARGET_NAME)"
	./$(TARGET_NAME)

# Rule to clean up the project
# Removes the executable and the entire build directory
clean:
	@echo "Cleaning up project..."
	rm -f $(TARGET) $(TARGET)_debug
	rm -rf $(BUILD_DIR)

