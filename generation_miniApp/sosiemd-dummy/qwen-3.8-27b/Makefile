# sosieMD — Lennard-Jones molecular dynamics (single thread, C++17)
CXX      ?= g++
# Optimization flags as specified; overridable via: make CXXFLAGS="..."
CXXFLAGS ?= -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
# Language standard + warnings (kept separate so CXXFLAGS stays the optimization flags)
CPPFLAGS += -std=c++17 -Wall -Wextra
LDFLAGS  +=

TARGET   := sosieMD
SRCS     := main.cpp Simulation.cpp
OBJS     := $(SRCS:.cpp=.o)
DEPS     := $(OBJS:.o=.d)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS) $(DEPS)

-include $(DEPS)
