# Makefile de process/ - se usa DESDE la carpeta process/  (cd process)
#   make test             compila y corre las pruebas del PCB (lista, registro y PCB)
#   make test_integracion compila y corre la prueba de integracion (PCB + CPU + memoria)
#   make chaxos           compila el programa completo (../main.cpp) -> ./chaxos
#   make clean            borra lo compilado
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -I. -Itools -I..
LIB      = LinkedList.cpp PidQueue.cpp ProcessRegistry.cpp MiniJson.cpp PcbFiles.cpp Pcb.cpp
OTROS    = ../cpu/SchedulerRR.cpp ../memory/MemoryManager.cpp

all: test_linked_list test_process_registry test_pcb test_integracion chaxos

test_linked_list: $(LIB) tests/test_linked_list.cpp
	$(CXX) $(CXXFLAGS) $(LIB) tests/test_linked_list.cpp -o $@

test_process_registry: $(LIB) tests/test_process_registry.cpp
	$(CXX) $(CXXFLAGS) $(LIB) tests/test_process_registry.cpp -o $@

test_pcb: $(LIB) tests/test_pcb.cpp tools/StubMmu.h tools/StubFileSystem.h tools/MmuReal.h
	$(CXX) $(CXXFLAGS) $(LIB) tests/test_pcb.cpp -o $@

test_integracion: $(LIB) $(OTROS) ../tests/test_integration.cpp tools/StubMmu.h tools/StubFileSystem.h tools/MmuReal.h
	$(CXX) $(CXXFLAGS) $(LIB) $(OTROS) ../tests/test_integration.cpp -o $@

chaxos: $(LIB) $(OTROS) ../main.cpp tools/StubMmu.h tools/StubFileSystem.h tools/MmuReal.h
	$(CXX) $(CXXFLAGS) $(LIB) $(OTROS) ../main.cpp -o $@

test: test_linked_list test_process_registry test_pcb
	./test_linked_list && ./test_process_registry && ./test_pcb

test_todo: test test_integracion
	./test_integracion

clean:
	rm -rf test_linked_list test_process_registry test_pcb test_integracion chaxos sim test_tmp test_tmp_integracion
