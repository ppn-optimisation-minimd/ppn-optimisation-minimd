CXX = g++
CXXFLAGS = -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer -std=c++17 -Wall -Wextra
LDFLAGS =

TARGET = sosieMD
SOURCES = src/main.cpp src/config.cpp src/simulation.cpp
OBJECTS = $(SOURCES:.cpp=.o)
DEPS = $(OBJECTS:.o=.d)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $@ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(TARGET) $(OBJECTS) $(DEPS)
