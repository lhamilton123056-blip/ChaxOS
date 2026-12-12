# ChaxOS - compilacion con make (alternativa a CMake). Requiere g++ con C++17.
#   make            compila el simulador (./chaxos)
#   make test       compila y corre todas las pruebas (desde la raiz del repo)
#   make run        corre la simulacion con los valores por defecto
#   make clean
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Icommon -Icpu -Iprocess -Imemory -Ifilesystem -I.

COMMON = common/MiniJson.cpp common/PcbFiles.cpp common/PidQueue.cpp
CPU    = cpu/RoundRobin.cpp
PROC   = process/LinkedList.cpp process/ProcessRegistry.cpp process/Pcb.cpp
MEM    = memory/MemoryManager.cpp memory/Mmu.cpp
FSYS   = filesystem/FileSystem.cpp
SIM    = Simulator.cpp
ALL    = $(COMMON) $(CPU) $(PROC) $(MEM) $(FSYS) $(SIM)

TESTS  = test_lista test_pcb test_round_robin test_memory test_memory_manager test_memory_manager_json test_filesystem test_integration

all: chaxos

chaxos: main.cpp $(ALL)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_lista: process/tests/test_lista.cpp $(COMMON) $(PROC) $(CPU)
	$(CXX) $(CXXFLAGS) -Iprocess/tests/stubs $^ -o $@
test_pcb: process/tests/test_pcb.cpp process/tests/stubs/StubMmu.h $(COMMON) $(PROC) $(CPU)
	$(CXX) $(CXXFLAGS) -Iprocess/tests/stubs $(filter %.cpp,$^) -o $@
test_round_robin: cpu/tests/test_round_robin.cpp $(COMMON) $(CPU)
	$(CXX) $(CXXFLAGS) $^ -o $@
test_memory: memory/tests/test_memory.cpp $(COMMON) $(MEM)
	$(CXX) $(CXXFLAGS) $^ -o $@
test_memory_manager: memory/tests/test_memory_manager.cpp memory/MemoryManager.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@
test_memory_manager_json: memory/tests/test_memory_manager_json.cpp memory/MemoryManager.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@
test_filesystem: filesystem/tests/test_filesystem.cpp $(COMMON) $(FSYS)
	$(CXX) $(CXXFLAGS) $^ -o $@
test_integration: tests/test_integration.cpp $(ALL)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(TESTS)
	./test_lista && ./test_pcb && ./test_round_robin && ./test_memory && ./test_memory_manager > /dev/null && ./test_memory_manager_json > /dev/null && ./test_filesystem && ./test_integration

run: chaxos
	./chaxos

clean:
	rm -rf chaxos $(TESTS) test_tmp
