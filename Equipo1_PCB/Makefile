CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Isrc -Itools
LIB      = src/LinkedList.cpp src/PidQueue.cpp src/ProcessRegistry.cpp src/MiniJson.cpp src/PcbFiles.cpp src/Pcb.cpp

all: test_lista test_pcb ejemplo

test_lista: $(LIB) tests/test_lista.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

test_pcb: $(LIB) tests/test_pcb.cpp tools/StubMmu.h tools/StubFileSystem.h
	$(CXX) $(CXXFLAGS) $(LIB) tests/test_pcb.cpp -o $@

ejemplo: $(LIB) examples/ejemplo.cpp tools/StubMmu.h tools/StubFileSystem.h
	$(CXX) $(CXXFLAGS) $(LIB) examples/ejemplo.cpp -o $@

test: test_lista test_pcb
	./test_lista && ./test_pcb

clean:
	rm -rf test_lista test_pcb ejemplo sim test_tmp
