# Compiler and flags
CXX = g++
CXXFLAGS = -g -std=c++11 -Wall
OBJ_DIR = obj
BIN_DIR = bin

SRCS = $(wildcard *.cpp)
OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))
HEADERS = $(wildcard *.h)

TARGET = $(BIN_DIR)/outbreak

IO = io
ARGS = $(IO)/config.txt $(IO)/network.txt $(IO)/people.txt $(IO)/commands.txt \
       $(IO)/log.txt $(IO)/current_network.txt $(IO)/current_triage.txt

all: $(TARGET)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

$(OBJ_DIR)/%.o: %.cpp $(HEADERS) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: all
	./$(TARGET) $(ARGS)

# Compare your outputs with the expected sample outputs
check: run
	diff $(IO)/log.txt $(IO)/expected/log.txt && \
	diff $(IO)/current_network.txt $(IO)/expected/current_network.txt && \
	diff $(IO)/current_triage.txt $(IO)/expected/current_triage.txt && \
	echo "All sample outputs match."

mem: all
	valgrind --leak-check=full --track-origins=yes ./$(TARGET) $(ARGS)

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

.PHONY: all run check mem clean
