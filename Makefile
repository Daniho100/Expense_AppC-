# Compiler
CXX = g++
CXXFLAGS = -std=c++17 -Wall -g -Ithird_party
LDFLAGS = -lsqlite3 -lssl -lcrypto -lsodium

# Folders
SRC_DIR = src
BIN_DIR = bin

# Output executable
TARGET = $(BIN_DIR)/expense_tracker.exe

# Source and object files
SRC_FILES = $(wildcard $(SRC_DIR)/*.cpp)
OBJ_FILES = $(SRC_FILES:$(SRC_DIR)/%.cpp=$(BIN_DIR)/%.o)

# --- Rules ---
all: $(TARGET)

$(TARGET): $(OBJ_FILES)
	@echo Linking...
	@$(CXX) $(OBJ_FILES) -o $(TARGET) $(LDFLAGS)
	@echo Build complete: $(TARGET)

$(BIN_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(BIN_DIR)
	@echo Compiling $<
	@$(CXX) $(CXXFLAGS) -c $< -o $@

# --- Clean build files ---
clean:
	@echo Cleaning up...
	@rm -f $(BIN_DIR)/*.o $(TARGET)
	@echo Done.

# --- Smart Dependency Setup ---
setup:
	@echo "Checking & installing dependencies for MSYS2 UCRT64..."
	@deps=( \
		mingw-w64-ucrt-x86_64-gcc \
		mingw-w64-ucrt-x86_64-sqlite3 \
		mingw-w64-ucrt-x86_64-libsodium \
		mingw-w64-ucrt-x86_64-openssl \
		make \
	)
	@for dep in $${deps[@]}; do \
		if pacman -Qi $$dep >/dev/null 2>&1; then \
			echo "$$dep already installed"; \
		else \
			echo "Installing $$dep..."; \
			pacman -S --noconfirm --needed $$dep; \
		fi \
	done
	@echo "All dependencies are installed and up to date!"

# --- Run the app ---
run: all
	@echo "Running Expense Tracker..."
	@./$(TARGET)

# --- Rebuild everything cleanly ---
rebuild: clean all
