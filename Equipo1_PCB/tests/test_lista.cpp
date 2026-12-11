// Pruebas de consola. Compilar con: make test
#include <iostream>
#include <vector>
#include "LinkedList.h"
#include "PidQueue.h"
#include "ProcessRegistry.h"

static int passed = 0, failed = 0;
#define CHECK(desc, cond) do { if (cond) { ++passed; std::cout << "[OK]   " << desc << "\n"; } \
    else { ++failed; std::cout << "[FAIL] " << desc << "\n"; } } while (0)

static Process mk(int pid) {
    Process p;
    p.pid = pid; p.ppid = 1; p.name = "p" + std::to_string(pid); p.priority = 1;
    p.ticksRequired = 10; p.ticksRemaining = 10; p.requiredMemoryMB = 16;
    p.state = ProcessState::NEW; p.quantumRemaining = 0;
    return p;
}
static ProcessSpec spec(const char* n, int ticks, int mb) { return ProcessSpec{n, 1, ticks, mb}; }

static std::vector<int> pids(const LinkedList& l) {
    std::vector<int> v;
    l.traverse([&v](const Process& p) { v.push_back(p.pid); });
    return v;
}
using V = std::vector<int>;

int main() {
    std::cout << "== Lista vacia ==\n";
    { LinkedList l;
      CHECK("lista nueva vacia, tamano 0", l.empty() && l.size() == 0);
      CHECK("eliminar en lista vacia devuelve false sin error", !l.removeByPid(1));
      CHECK("buscar en lista vacia devuelve nullptr", l.findByPid(1) == nullptr);
      Process o; CHECK("popFront en lista vacia devuelve false", !l.popFront(o));
      l.clear(); CHECK("clear en lista vacia es seguro", l.size() == 0); }

    std::cout << "== Insercion y recorrido ==\n";
    { LinkedList l;
      l.pushBack(mk(1)); l.pushBack(mk(2)); l.pushBack(mk(3));
      CHECK("recorrido en orden 1,2,3", pids(l) == V({1,2,3}));
      l.pushFront(mk(0)); CHECK("pushFront -> 0,1,2,3", pids(l) == V({0,1,2,3}));
      CHECK("insertAt medio -> 0,1,9,2,3", l.insertAt(2, mk(9)) && pids(l) == V({0,1,9,2,3}));
      CHECK("insertAt indice invalido falla", !l.insertAt(99, mk(50)));
      CHECK("tamano 5", l.size() == 5); }

    std::cout << "== Busqueda ==\n";
    { LinkedList l; l.pushBack(mk(1)); l.pushBack(mk(2));
      CHECK("PID existente encontrado", l.findByPid(2) && l.findByPid(2)->name == "p2");
      CHECK("PID inexistente -> nullptr", l.findByPid(77) == nullptr); }

    std::cout << "== PID duplicado ==\n";
    { LinkedList l; l.pushBack(mk(1));
      CHECK("pushBack duplicado rechazado", !l.pushBack(mk(1)));
      CHECK("pushFront duplicado rechazado", !l.pushFront(mk(1)));
      CHECK("insertAt duplicado rechazado", !l.insertAt(1, mk(1)));
      CHECK("tamano sigue en 1", l.size() == 1); }

    std::cout << "== Eliminacion ==\n";
    { LinkedList l; for (int i = 1; i <= 4; ++i) l.pushBack(mk(i));
      CHECK("eliminar primero", l.removeByPid(1) && pids(l) == V({2,3,4}));
      CHECK("eliminar intermedio", l.removeByPid(3) && pids(l) == V({2,4}));
      CHECK("eliminar ultimo", l.removeByPid(4) && pids(l) == V({2}));
      CHECK("pushBack tras eliminar ultimo enlaza bien (tail)", l.pushBack(mk(5)) && pids(l) == V({2,5}));
      CHECK("eliminar elemento unico hasta vaciar", l.removeByPid(2) && l.removeByPid(5) && l.empty());
      CHECK("lista usable tras vaciarse", l.pushBack(mk(8)) && pids(l) == V({8}));
      CHECK("eliminar inexistente -> false", !l.removeByPid(1234)); }

    std::cout << "== popFront / clear ==\n";
    { LinkedList l; l.pushBack(mk(1)); l.pushBack(mk(2));
      Process o; CHECK("popFront devuelve cabeza", l.popFront(o) && o.pid == 1 && l.size() == 1);
      l.clear(); CHECK("clear deja lista vacia", l.empty()); }

    std::cout << "== Registro, PIDs y estados ==\n";
    { ProcessRegistry r;
      int a = r.create(spec("A", 5, 100)), b = r.create(spec("B", 3, 200));
      CHECK("primer PID es 2 (el 1 es el sistema) y PPID = 1", a == 2 && r.findByPid(a)->ppid == 1);
      CHECK("PIDs unicos y distintos", a != b && r.size() == 2);
      CHECK("proceso nuevo en NEW con ticksRemaining == ticksRequired",
            r.findByPid(a)->state == ProcessState::NEW && r.findByPid(a)->ticksRemaining == 5);
      CHECK("NEW->READY OK", r.updateState(a, ProcessState::READY) == UpdateResult::OK);
      CHECK("registro refleja READY", r.findByPid(a)->state == ProcessState::READY);
      CHECK("READY->RUNNING OK", r.updateState(a, ProcessState::RUNNING) == UpdateResult::OK);
      CHECK("RUNNING->READY OK (fin de quantum)", r.updateState(a, ProcessState::READY) == UpdateResult::OK);
      CHECK("READY->TERMINATED invalido", r.updateState(a, ProcessState::TERMINATED) == UpdateResult::INVALID_TRANSITION);
      CHECK("estado no cambia tras transicion invalida", r.findByPid(a)->state == ProcessState::READY);
      CHECK("NEW->WAITING agrega 'Memory Pending'",
            r.updateState(b, ProcessState::WAITING) == UpdateResult::OK &&
            r.findByPid(b)->statusDescription == "Memory Pending");
      CHECK("WAITING->READY limpia la descripcion",
            r.updateState(b, ProcessState::READY) == UpdateResult::OK && r.findByPid(b)->statusDescription.empty());
      CHECK("NEW->RUNNING invalido", r.updateState(r.create(spec("N", 1, 1)), ProcessState::RUNNING) == UpdateResult::INVALID_TRANSITION);
      CHECK("ZOMBIE->TERMINATED OK",
            r.updateState(a, ProcessState::RUNNING) == UpdateResult::OK &&
            r.updateState(a, ProcessState::ZOMBIE) == UpdateResult::OK &&
            r.updateState(a, ProcessState::TERMINATED) == UpdateResult::OK);
      CHECK("TERMINATED es terminal", r.updateState(a, ProcessState::READY) == UpdateResult::INVALID_TRANSITION);
      CHECK("updateState PID inexistente -> NOT_FOUND", r.updateState(999, ProcessState::READY) == UpdateResult::NOT_FOUND);
      CHECK("setTicksRemaining no baja de 0", r.setTicksRemaining(b, -4) && r.findByPid(b)->ticksRemaining == 0);
      CHECK("setAssignedBlocks guarda los bloques", r.setAssignedBlocks(b, {0, 1, 2}) && r.findByPid(b)->memoryAssignedBlocks.size() == 3);
      CHECK("remove existente", r.remove(a));
      int c = r.create(spec("C", 1, 1));
      CHECK("PID no se reutiliza tras eliminar", c != a && c != b); }

    std::cout << "== PidQueue (cola de listos) ==\n";
    { PidQueue q; int x;
      CHECK("cola vacia: pop falla", !q.pop(x) && q.empty());
      q.push(5); q.push(6); q.push(7);
      CHECK("FIFO: sale 5", q.pop(x) && x == 5);
      CHECK("remove del medio", q.remove(6) && q.snapshot() == V({7}));
      CHECK("remove inexistente -> false", !q.remove(99));
      q.push(8);
      CHECK("push tras remove enlaza bien", q.snapshot() == V({7, 8}) && q.contains(8));
      q.clear(); CHECK("clear", q.empty()); }

    std::cout << "\nResultado: " << passed << " OK, " << failed << " FAIL\n";
    return failed == 0 ? 0 : 1;
}
