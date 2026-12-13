CXX      = g++
CXXFLAGS = -Ofast -g -march=native -funroll-loops -fno-inline-functions -fno-omit-frame-pointer

OBJECTS = $(patsubst src/%.cpp,build/%.o,$(wildcard src/*.cpp))

sosieMD: $(OBJECTS)
	$(CXX) -std=c++17 $(CXXFLAGS) -o $@ $^

build/%.o: src/%.cpp Makefile
	@mkdir -p build
	$(CXX) -std=c++17 $(CXXFLAGS) -MMD -MP -c -o $@ $<

clean:
	rm -rf build sosieMD

.PHONY: clean
-include $(OBJECTS:.o=.d)
