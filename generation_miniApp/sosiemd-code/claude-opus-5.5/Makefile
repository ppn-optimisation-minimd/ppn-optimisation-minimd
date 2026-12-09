# sosieMD — `make` construit ./sosieMD, `make clean` nettoie.
# Les options d'optimisation se remplacent par : make CXXFLAGS="..."
# (après un `make clean`, les objets existants n'étant pas recompilés sinon).

CXX      = g++
CXXFLAGS = -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
BASEFLAGS = -std=c++17 -Wall -Wextra

SRC = $(wildcard src/*.cpp)
OBJ = $(SRC:src/%.cpp=build/%.o)

sosieMD: $(OBJ)
	$(CXX) $(CXXFLAGS) $(OBJ) -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(BASEFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build sosieMD

.PHONY: clean
-include $(OBJ:.o=.d)
