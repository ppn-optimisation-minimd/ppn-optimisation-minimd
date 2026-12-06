CXX = g++
CXXFLAGS ?= -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
CXXFLAGS += -Wall -Wextra
LDFLAGS ?=

TARGET = sosieMD
SOURCES = main.cpp simulation.cpp
OBJECTS = $(SOURCES:.cpp=.o)
HEADERS = simulation.hpp

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $@ $(LDFLAGS)

%.o: %.cpp $(HEADERS)
	$(CXX) -std=c++17 $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJECTS) force_check
