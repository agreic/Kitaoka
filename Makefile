# ==================== Compiler Configuration ====================
CXX = clang++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -O2 -march=native
CXXFLAGS_DEBUG = -std=c++20 -Wall -Wextra -Wpedantic -g -O0 -fsanitize=address
LDFLAGS = 

# ==================== Directory Configuration ====================
SRC_DIR = src
OBJ_DIR = obj
INCLUDE_DIR = include
TEST_DIR = tests
OUTPUT_DIR = output

# Include paths
INCLUDE = -I$(INCLUDE_DIR)

# Create directories if they don't exist
$(shell mkdir -p $(OBJ_DIR))
$(shell mkdir -p $(SRC_DIR))
$(shell mkdir -p $(INCLUDE_DIR))
$(shell mkdir -p $(TEST_DIR))
$(shell mkdir -p $(OUTPUT_DIR))

# ==================== Source Files ====================
# Main program sources
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)

# Test sources
TEST_MAIN = $(TEST_DIR)/test_main.cpp

# Header files (dependencies)
DEPS = $(wildcard $(INCLUDE_DIR)/*.h)

# ==================== Targets ====================
# Executable names
TARGET = kitaoka
TEST_TARGET = kitaoka_tests

# Default target
all: $(TARGET)

# Main program
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

# Compile source files into object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp $(DEPS)
	$(CXX) $(CXXFLAGS) $(INCLUDE) -c $< -o $@

# Test target
tests: $(TEST_TARGET)

$(TEST_TARGET): $(TEST_MAIN) $(DEPS)
	$(CXX) $(CXXFLAGS) $(INCLUDE) $(TEST_MAIN) -o $(TEST_TARGET) $(LDFLAGS)

# Debug build
debug: CXXFLAGS = $(CXXFLAGS_DEBUG)
debug: clean $(TARGET)

# ==================== Utility Targets ====================

# Clean up build files
clean:
	rm -rf $(OBJ_DIR)
	rm -f $(TARGET)
	rm -f $(TEST_TARGET)

# Deep clean including output
distclean: clean
	rm -rf $(OUTPUT_DIR)

# Run the main program
run: $(TARGET)
	./$(TARGET)

# Run with fast mode
run-fast: $(TARGET)
	./$(TARGET) -m fast -v

# Run with symmetric mode
run-symmetric: $(TARGET)
	./$(TARGET) -m symmetric -v

# Run with high resolution
run-highres: $(TARGET)
	./$(TARGET) -m highres -v

# Run tests
test: $(TEST_TARGET)
	./$(TEST_TARGET)

# Debug target - show all variables
info:
	@echo "=== Build Configuration ==="
	@echo "CXX: $(CXX)"
	@echo "CXXFLAGS: $(CXXFLAGS)"
	@echo "INCLUDE: $(INCLUDE)"
	@echo "LDFLAGS: $(LDFLAGS)"
	@echo ""
	@echo "=== Directories ==="
	@echo "SRC_DIR: $(SRC_DIR)"
	@echo "OBJ_DIR: $(OBJ_DIR)"
	@echo "INCLUDE_DIR: $(INCLUDE_DIR)"
	@echo "TEST_DIR: $(TEST_DIR)"
	@echo ""
	@echo "=== Files ==="
	@echo "SRCS: $(SRCS)"
	@echo "OBJS: $(OBJS)"
	@echo "DEPS: $(DEPS)"

# Help target
help:
	@echo "Kitaoka Airway Tree Model - Build Targets"
	@echo "=========================================="
	@echo ""
	@echo "  make              Build the main program"
	@echo "  make debug        Build with debug flags"
	@echo "  make tests        Build test suite"
	@echo "  make test         Build and run tests"
	@echo "  make run          Run the program (default mode)"
	@echo "  make run-fast     Run in fast mode (low res, min diam=0.1cm, max gen=15)"
	@echo "  make run-symmetric Run with symmetric branching (fixed r=0.5, Weibel-like)"
	@echo "  make run-highres  Run in high resolution mode (min diam=0.02cm, max gen=28)"
	@echo "  make clean        Clean build files"
	@echo "  make distclean    Clean build and output files"
	@echo "  make info         Show build configuration"
	@echo "  make help         Show this help message"
	@echo ""

# ==================== macOS Code Signing (Optional) ====================

# Signing configuration
DEVELOPER_ID = $(shell cat HIDDEN 2>/dev/null || echo "")
ENTITLEMENTS = Entitlements.plist

# Sign the binary (only if HIDDEN file exists)
sign-binary: $(TARGET)
	@if [ -f HIDDEN ]; then \
		echo "Signing binary with developer ID"; \
		codesign -s "$$(cat HIDDEN)" --entitlements $(ENTITLEMENTS) $(TARGET); \
		echo "Binary signed successfully"; \
		codesign -v $(TARGET); \
	else \
		echo "HIDDEN file not found, skipping code signing"; \
	fi

# ==================== Phony Targets ====================

.PHONY: all clean distclean run run-fast run-symmetric run-highres tests test debug info help sign-binary