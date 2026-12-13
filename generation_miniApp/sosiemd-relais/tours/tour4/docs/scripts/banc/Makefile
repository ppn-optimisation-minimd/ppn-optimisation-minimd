# Banc de la boucle de forces : SRC désigne l'arbre source à tester (défaut : code/).
SRC ?= $(HOME)/sosieMD/code/src
CXXFLAGS ?= -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
OUT ?= banc
$(OUT): banc.cpp $(SRC)/force.cpp $(SRC)/neighbor.cpp $(SRC)/system.cpp $(SRC)/parameters.cpp
	g++ -std=c++17 $(CXXFLAGS) -I$(SRC) -o $@ $^
