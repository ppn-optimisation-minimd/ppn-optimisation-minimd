CXX      ?= g++
CXXFLAGS ?= -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer
CXXFLAGS += -std=c++17 -Wall -Wextra

sosieMD: sosieMD.cpp
	$(CXX) $(CXXFLAGS) sosieMD.cpp -o sosieMD -lm

clean:
	rm -f sosieMD
