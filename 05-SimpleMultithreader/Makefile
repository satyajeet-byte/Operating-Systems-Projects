CXX = g++
CXXFLAGS = -O3 -std=c++11 -Wall -Wextra -Wpedantic
EXE = vector matrix

.PHONY: all run-vector run-matrix clean

all: $(EXE)

%: %.cpp simple-multithreader.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -pthread $(LDFLAGS) -o $@ $< $(LDLIBS)

run-vector: vector
	./vector 4 1000000

run-matrix: matrix
	./matrix 4 128

clean:
	rm -f $(EXE)
