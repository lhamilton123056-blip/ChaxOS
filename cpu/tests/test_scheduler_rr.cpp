// Pruebas del planificador Round Robin (Equipo 1). Sin librerías externas.
// Compilar (desde la raíz del repo):
//   g++ -std=c++17 -I. cpu/SchedulerRR.cpp cpu/tests/test_scheduler_rr.cpp -o test_scheduler_rr
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "cpu/SchedulerRR.h"

static int g_fail = 0, g_total = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_total;                                                               \
        if (!(cond)) { ++g_fail; std::cout << "  FALLO linea " << __LINE__       \
                                           << ": " #cond "\n"; }                 \
    } while (0)

// Único lugar que construye Process: si el contrato común cambia, se ajusta aquí.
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

// Corre hasta vaciar la cola y devuelve el orden de pids de cada turno.
static std::vector<int> runAll(SchedulerRR& s) {
    std::vector<int> order;
    while (s.hasReady()) order.push_back(s.runNextSlice()->pid);
    return order;
}

static void testAlternanciaP1P2P3() {
    std::cout << "[1] P1=5, P2=3, P3=7, quantum=2\n";
    Process a = makeProcess(1, 5), b = makeProcess(2, 3), c = makeProcess(3, 7);
    SchedulerRR s(2);
    s.addReady(&a); s.addReady(&b); s.addReady(&c);
    std::vector<int> esperado = {1, 2, 3, 1, 2, 3, 1, 3, 3};
    CHECK(runAll(s) == esperado);
    CHECK(a.state == ProcessState::FINISHED && b.state == ProcessState::FINISHED &&
          c.state == ProcessState::FINISHED);
    CHECK(s.currentTick() == 15);
    // Orden de término: P2, P1, P3
    CHECK(s.finishedProcesses().size() == 3);
    CHECK(s.finishedProcesses()[0]->pid == 2);
    CHECK(s.finishedProcesses()[1]->pid == 1);
    CHECK(s.finishedProcesses()[2]->pid == 3);
    // espera = termino - ejecucion (todos llegaron en t=0)
    CHECK(s.statsOf(1)->waitingTime == 7 && s.statsOf(1)->finishTick == 12);
    CHECK(s.statsOf(2)->waitingTime == 6 && s.statsOf(2)->finishTick == 9);
    CHECK(s.statsOf(3)->waitingTime == 8 && s.statsOf(3)->finishTick == 15);
    CHECK(s.statsOf(1)->executionTime == 5 && s.statsOf(3)->executionTime == 7);
}

static void testTerminaDentroDelQuantum() {
    std::cout << "[2] duracion 1, quantum 3: termina en un turno\n";
    Process a = makeProcess(1, 1);
    SchedulerRR s(3);
    s.addReady(&a);
    Process* r = s.runNextSlice();
    CHECK(r == &a);
    CHECK(a.remainingTime == 0);
    CHECK(a.state == ProcessState::FINISHED);
    CHECK(s.lastEvent().executed == 1);      // consumio min(3, 1)
    CHECK(s.lastEvent().finished);
    CHECK(!s.hasReady());                    // no se reinserto
}

static void testQuantumUno() {
    std::cout << "[3] quantum=1: alternan cada unidad\n";
    Process a = makeProcess(1, 3), b = makeProcess(2, 2);
    SchedulerRR s(1);
    s.addReady(&a); s.addReady(&b);
    std::vector<int> esperado = {1, 2, 1, 2, 1};
    CHECK(runAll(s) == esperado);
}

static void testColaVacia() {
    std::cout << "[4] cola vacia: no falla\n";
    SchedulerRR s(2);
    CHECK(!s.hasReady());
    CHECK(s.runNextSlice() == nullptr);
    CHECK(s.readyCount() == 0);
    CHECK(s.currentTick() == 0);
    std::ostringstream out;
    s.printReadyQueue(out);
    s.printStatus(out);
    s.printLastEvent(out);
    s.printFinished(out);
    CHECK(out.str().find("vacia") != std::string::npos);
}

static void testTerminadoNoSeReinserta() {
    std::cout << "[5] proceso terminado no vuelve a READY\n";
    Process a = makeProcess(1, 2), b = makeProcess(2, 4);
    SchedulerRR s(2);
    s.addReady(&a); s.addReady(&b);
    s.runNextSlice();                        // P1 termina
    CHECK(a.state == ProcessState::FINISHED);
    CHECK(s.readyCount() == 1);              // solo queda P2
    s.runNextSlice();                        // P2 sigue (resta 2) y se reinserta
    CHECK(b.state == ProcessState::READY && s.readyCount() == 1);
    s.runNextSlice();                        // P2 termina
    CHECK(s.readyCount() == 0);
    CHECK(s.runNextSlice() == nullptr);
}

static void testEntradasInvalidas() {
    std::cout << "[6] entradas invalidas\n";
    SchedulerRR s(2);
    Process a = makeProcess(1, 3), cero = makeProcess(2, 0);
    CHECK(!s.addReady(nullptr));
    CHECK(s.addReady(&a));
    CHECK(!s.addReady(&a));                  // duplicado en la cola
    CHECK(!s.addReady(&cero));               // sin tiempo restante
    CHECK(s.readyCount() == 1);
    bool lanzo = false;
    try { SchedulerRR bad(0); } catch (const std::invalid_argument&) { lanzo = true; }
    CHECK(lanzo);
    lanzo = false;
    try { s.setQuantum(-1); } catch (const std::invalid_argument&) { lanzo = true; }
    CHECK(lanzo);
    CHECK(s.getQuantum() == 2);              // no cambio
}

static void testQuantumGrande() {
    std::cout << "[7] quantum mayor que todas las duraciones: se vuelve FCFS\n";
    Process a = makeProcess(1, 4), b = makeProcess(2, 2), c = makeProcess(3, 3);
    SchedulerRR s(100);
    s.addReady(&a); s.addReady(&b); s.addReady(&c);
    std::vector<int> esperado = {1, 2, 3};
    CHECK(runAll(s) == esperado);
}

static void testCambiosDeEstado() {
    std::cout << "[8] aviso de cambios de estado\n";
    Process a = makeProcess(1, 3);
    SchedulerRR s(2);
    std::vector<std::string> log;
    s.setStateChangeCallback([&](Process& p, ProcessState from, ProcessState to) {
        log.push_back("P" + std::to_string(p.pid) + ":" + std::to_string((int)from) + ">" +
                      std::to_string((int)to));
    });
    s.addReady(&a);          // NEW(0)->READY(1)
    s.runNextSlice();        // READY->RUNNING(2), RUNNING->READY
    s.runNextSlice();        // READY->RUNNING, RUNNING->FINISHED(4)
    std::vector<std::string> esperado = {"P1:0>1", "P1:1>2", "P1:2>1", "P1:1>2", "P1:2>4"};
    CHECK(log == esperado);
}

static void testLlegadaTardia() {
    std::cout << "[9] proceso que llega con la CPU ya en marcha\n";
    Process a = makeProcess(1, 4), b = makeProcess(2, 2);
    SchedulerRR s(2);
    s.addReady(&a);
    s.runNextSlice();                        // t=2, P1 resta 2, vuelve a la cola
    s.addReady(&b);                          // llega en t=2
    CHECK(s.statsOf(2)->arrivalTick == 2);
    s.runNextSlice();                        // P1 termina (t=4); P2 espero 2
    s.runNextSlice();                        // P2 termina (t=6)
    CHECK(s.statsOf(2)->waitingTime == 2);
    CHECK(s.statsOf(2)->finishTick == 6);
}

int main() {
    testAlternanciaP1P2P3();
    testTerminaDentroDelQuantum();
    testQuantumUno();
    testColaVacia();
    testTerminadoNoSeReinserta();
    testEntradasInvalidas();
    testQuantumGrande();
    testCambiosDeEstado();
    testLlegadaTardia();
    std::cout << "\n" << (g_total - g_fail) << "/" << g_total << " verificaciones correctas\n";
    return g_fail == 0 ? 0 : 1;
}
