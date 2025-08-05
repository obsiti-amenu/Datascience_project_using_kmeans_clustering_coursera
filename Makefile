# Simple Makefile for Drone Communication Example
# Make sure you have NS-3 installed and configured

# NS-3 installation path (modify this according to your setup)
NS3_PATH = /usr/local/include/ns3
NS3_LIB_PATH = /usr/local/lib

# Compiler settings
CXX = g++
CXXFLAGS = -Wall -O2 -std=c++17
INCLUDES = -I$(NS3_PATH) -I.
LIBS = -L$(NS3_LIB_PATH) -lns3-core -lns3-network -lns3-mobility -lns3-nr

# Target executable
TARGET = drone-communication-example
SOURCES = drone-communication-example.cc drone-node.cc

# Object files
OBJECTS = $(SOURCES:.cc=.o)

# Default target
all: $(TARGET)

# Build the executable
$(TARGET): $(OBJECTS)
	@echo "Linking $(TARGET)..."
	$(CXX) $(OBJECTS) $(LIBS) -o $(TARGET)
	@echo "Build complete!"

# Compile source files
%.o: %.cc
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Clean build files
clean:
	rm -f $(OBJECTS) $(TARGET)
	@echo "Clean complete!"

# Install dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install build-essential cmake git
	@echo "Dependencies installed!"

# Help target
help:
	@echo "Available targets:"
	@echo "  all          - Build the drone communication example"
	@echo "  clean        - Remove build files"
	@echo "  install-deps - Install required dependencies (Ubuntu/Debian)"
	@echo "  help         - Show this help message"

# Run the simulation with default parameters
run: $(TARGET)
	./$(TARGET) --numDrones=3 --simulationTime=60 --enableLogging=true

# Run with custom parameters
run-custom: $(TARGET)
	./$(TARGET) --numDrones=5 --simulationTime=120 --enableLogging=true

.PHONY: all clean install-deps help run run-custom