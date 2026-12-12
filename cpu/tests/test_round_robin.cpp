// Pruebas de la política Round Robin (cpu/RoundRobin). Casos mínimos de la guía del equipo CPU,
// ahora a nivel de tick. Ejecutar desde la raíz del repo: make test_round_robin && ./test_round_robin
#include <iostream>
#include <map>
#include <stdexcept>
#include <vector>
#include "RoundRobin.h"

static int passed = 0, failed = 0;
#define CHECK(desc, cond) do { if (cond) { ++passed; std::cout << "[OK]   " << desc << "\n"; } \
    else { ++failed; std::cout << "[FAIL] " << desc << "\n"; } } while (0)
using V = std::vector<int>;
using R = RoundRobinScheduler::TickResult;

// Mini simulación: cada proceso tiene ticks restantes; se corre hasta que no quede nadie.
struct Sim {
    RoundRobinScheduler rr;
    std::map<int, int> left;
    V trace, finishOrder;
    explicit Sim(int q) : rr(q) {}
    void add(int pid, int ticks) { left[pid] = ticks; rr.admit(pid); }
    void run(int maxTicks = 1000) {
        for (int t = 0; t < maxTicks; ++t) {
            auto d = rr.dispatch([&](int pid) { return left.count(pid) && left[pid] > 0; });
            if (d.pid == 0) break;
            trace.push_back(d.pid);
            bool fin = --left[d.pid] <= 0;
            if (rr.endTick(fin) == R::FINISHED) finishOrder.push_back(d.pid);
        }
    }
};

int main() {
    std::cout << "== P1=5, P2=3, P3=7, quantum=2 ==\n";
    { Sim s(2); s.add(1, 5); s.add(2, 3); s.add(3, 7); s.run();
      CHECK("alternancia y orden de reingreso", s.trace == V({1,1,2,2,3,3,1,1,2,3,3,1,3,3,3}));
      CHECK("orden de termino: P2, P1, P3", s.finishOrder == V({2, 1, 3}));
      CHECK("total de ticks = 5 + 3 + 7", s.trace.size() == 15);
      CHECK("la cola queda vacia", !s.rr.hasReady() && s.rr.running() == 0); }

    std::cout << "== Duracion 1 con quantum 3 ==\n";
    { Sim s(3); s.add(1, 1); s.add(2, 2); s.run();
      CHECK("termina en su primer tick sin gastar el quantum", s.trace == V({1, 2, 2}) && s.finishOrder == V({1, 2}));
      RoundRobinScheduler rr(3); rr.admit(1);
      auto d = rr.dispatch([](int) { return true; });
      CHECK("endTick(finished) -> FINISHED y no se reinserta", rr.endTick(true) == R::FINISHED && !rr.hasReady() && d.pid == 1); }

    std::cout << "== Quantum 1 ==\n";
    { Sim s(1); s.add(1, 3); s.add(2, 2); s.run();
      CHECK("alternan cada tick", s.trace == V({1, 2, 1, 2, 1})); }

    std::cout << "== Quantum mayor que todas las duraciones (se comporta como FCFS) ==\n";
    { Sim s(100); s.add(1, 4); s.add(2, 2); s.add(3, 3); s.run();
      CHECK("cada proceso corre completo y en orden", s.trace == V({1,1,1,1,2,2,3,3,3})); }

    std::cout << "== Cola vacia ==\n";
    { RoundRobinScheduler rr(2);
      auto d = rr.dispatch([](int) { return true; });
      CHECK("dispatch devuelve 0 (CPU ociosa) y no falla", d.pid == 0 && !d.switched);
      CHECK("endTick sin nadie en CPU es IDLE", rr.endTick(false) == R::IDLE);
      CHECK("remove de un PID desconocido devuelve false", !rr.remove(7)); }

    std::cout << "== Conserva la CPU y fin de quantum ==\n";
    { RoundRobinScheduler rr(3); rr.admit(1); rr.admit(2);
      auto a = rr.dispatch([](int) { return true; });
      CHECK("primer despacho: P1, es cambio de proceso", a.pid == 1 && a.switched && rr.quantumRemaining() == 3);
      CHECK("endTick 1 -> CONTINUE", rr.endTick(false) == R::CONTINUE && rr.quantumRemaining() == 2);
      auto b = rr.dispatch([](int) { return true; });
      CHECK("sigue P1 y ya no es 'switched'", b.pid == 1 && !b.switched);
      rr.endTick(false);
      auto c = rr.dispatch([](int) { return true; });
      CHECK("tercer tick: sigue P1", c.pid == 1);
      CHECK("endTick 3 -> QUANTUM_EXPIRED", rr.endTick(false) == R::QUANTUM_EXPIRED && rr.running() == 0);
      CHECK("P1 quedo al final de la cola: [2, 1]", rr.readyQueue() == V({2, 1}));
      auto e = rr.dispatch([](int) { return true; });
      CHECK("sigue P2 con quantum completo", e.pid == 2 && e.switched && rr.quantumRemaining() == 3); }

    std::cout << "== PIDs que ya no estan READY se descartan ==\n";
    { RoundRobinScheduler rr(2); rr.admit(1); rr.admit(2); rr.admit(3);
      auto d = rr.dispatch([](int pid) { return pid == 3; });
      CHECK("salta a P3 y descarta P1 y P2", d.pid == 3 && !rr.hasReady()); }

    std::cout << "== Entradas invalidas ==\n";
    { bool threw = false;
      try { RoundRobinScheduler bad(0); } catch (const std::invalid_argument&) { threw = true; }
      CHECK("quantum 0 lanza invalid_argument", threw);
      RoundRobinScheduler rr(2);
      CHECK("PID 0 o negativo no se admite", !rr.admit(0) && !rr.admit(-4));
      CHECK("admit nuevo = true, duplicado = false", rr.admit(5) && !rr.admit(5) && rr.readyCount() == 1);
      rr.dispatch([](int) { return true; });
      CHECK("el que esta corriendo no se vuelve a admitir", !rr.admit(5)); }

    std::cout << "== remove / releaseCpu ==\n";
    { RoundRobinScheduler rr(4); rr.admit(1); rr.admit(2);
      CHECK("remove de uno en cola", rr.remove(2) && rr.readyQueue() == V({1}));
      rr.dispatch([](int) { return true; });
      CHECK("remove del que corre libera la CPU sin reinsertarlo", rr.remove(1) && rr.running() == 0 && !rr.hasReady());
      rr.admit(3); rr.dispatch([](int) { return true; }); rr.releaseCpu();
      CHECK("releaseCpu deja la CPU libre y sin quantum", rr.running() == 0 && rr.quantumRemaining() == 0); }

    std::cout << "\nResultado: " << passed << " OK, " << failed << " FAIL\n";
    return failed == 0 ? 0 : 1;
}
