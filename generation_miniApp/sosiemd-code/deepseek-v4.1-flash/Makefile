CXX ?= g++
CXXFLAGS ?= -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
CXXSTD = -std=c++17 -Wall -Wextra
LDFLAGS ?=

OBJ = main.o md.o

all: sosieMD

sosieMD: $(OBJ)
	$(CXX) $(CXXFLAGS) $(CXXSTD) $(OBJ) $(LDFLAGS) -o $@

main.o: main.cpp md.hpp
	$(CXX) $(CXXFLAGS) $(CXXSTD) -c main.cpp -o $@

md.o: md.cpp md.hpp
	$(CXX) $(CXXFLAGS) $(CXXSTD) -c md.cpp -o $@

clean:
	rm -f $(OBJ) sosieMD

.PHONY: all clean
