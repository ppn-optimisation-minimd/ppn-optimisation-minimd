CXX      := g++
# Options imposées par la spécification ; remplaçables par `make CXXFLAGS=...`
CXXFLAGS ?= -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
# Le code doit compiler sans avertissement avec -Wall -Wextra
WARNFLAGS  = -Wall -Wextra

SRCS := main.cpp md.cpp
OBJS := $(SRCS:.cpp=.o)

.PHONY: all clean

all: sosieMD

sosieMD: $(OBJS)
	$(CXX) $(CXXFLAGS) $(WARNFLAGS) -o $@ $(OBJS)

%.o: %.cpp md.h
	$(CXX) $(CXXFLAGS) $(WARNFLAGS) -c $< -o $@

clean:
	rm -f sosieMD $(OBJS)
