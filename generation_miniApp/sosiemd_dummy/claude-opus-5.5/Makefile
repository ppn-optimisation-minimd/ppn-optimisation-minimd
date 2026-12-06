# sosieMD — dynamique moléculaire Lennard-Jones séquentielle
CXX       = g++
CXXFLAGS  = -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
STDFLAGS  = -std=c++17
WARN      = -Wall -Wextra

LIB_SRC = src/params.cpp src/atoms.cpp src/neighbor.cpp src/force.cpp src/simulation.cpp
LIB_OBJ = $(LIB_SRC:.cpp=.o)
HEADERS = $(wildcard src/*.hpp)

sosieMD: $(LIB_OBJ) src/main.o
	$(CXX) $(STDFLAGS) $(CXXFLAGS) -o $@ $^

# Programme de contrôle des forces (utilisé par valider.sh)
check_forces: $(LIB_OBJ) tests/check_forces.o
	$(CXX) $(STDFLAGS) $(CXXFLAGS) -o $@ $^

%.o: %.cpp $(HEADERS)
	$(CXX) $(STDFLAGS) $(WARN) $(CXXFLAGS) -Isrc -c $< -o $@

clean:
	rm -f src/*.o tests/*.o sosieMD check_forces

.PHONY: clean
