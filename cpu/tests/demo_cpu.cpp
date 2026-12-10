// Demo en consola del planificador (para capturas de evidencia).
// Uso: demo_cpu [quantum]     (por defecto 2)
//   g++ -std=c++17 -I. cpu/SchedulerRR.cpp cpu/tests/demo_cpu.cpp -o demo_cpu
#include <cstdlib>
#include <iostream>
#include <vector>

#include "cpu/SchedulerRR.h"

static Process makeProcess(int pid, int time) {
    Process p;
    p.pid = pid;
    p.name = "P" + std::to_string(pid);
    p.totalTime = time;
    p.remainingTime = time;
    p.state = ProcessState::NEW;
    p.memoryBytes = 0;
    return p;
}

int main(int argc, char** argv) {
    int quantum = (argc > 1) ? std::atoi(argv[1]) : 2;
    if (quantum <= 0) {
        std::cerr << "El quantum debe ser un entero mayor que 0\n";
        return 1;
    }

    std::vector<Process> procs = {makeProcess(1, 5), makeProcess(2, 3), makeProcess(3, 7)};
    SchedulerRR sched(quantum);
    for (Process& p : procs) sched.addReady(&p);

    std::cout << "=== Round Robin ===\n";
    sched.printStatus(std::cout);
    std::cout << "\n";
    while (sched.hasReady()) {
        sched.runNextSlice();
        sched.printLastEvent(std::cout);
        sched.printReadyQueue(std::cout);
    }
    std::cout << "\n";
    sched.printFinished(std::cout);
    return 0;
}
