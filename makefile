# Compiler: Use g++-13 explicitly
CXX = g++-13

# Compiler flags: Enable warnings and C++11 standard
CXXFLAGS = -Wall -Wextra -std=c++11

# Output executable name
TARGET = myshell

# Source files (add more later if needed)
SOURCES = main.cpp builtinengine.cpp externals.cpp pinfo.cpp search.cpp redirection.cpp pipelineexec.cpp AutoTrie.cpp Autocomplete.cpp historyengine.cpp


# Object files (automatically derived from SOURCES)
OBJECTS = $(SOURCES:.cpp=.o)

# Default target: build the shell
$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJECTS)

# Rule to compile .cpp files into .o files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean: Remove object files and binary
clean:
	rm -f $(OBJECTS) $(TARGET)

# Distclean: Clean everything including history file
distclean: clean
	rm -f $(TARGET) .shell_history

# Phony targets (not files)
.PHONY: clean distclean