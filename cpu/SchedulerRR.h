#pragma once
// Equipo 1 — Planificador Round Robin.
// Solo usa de Process: pid, remainingTime y state (contrato común, docs/contrato_comun.md).
// No crea ni destruye Process: pertenecen al registro de procesos (Equipo 3).
// No administra memoria (Equipo 2).

#include <deque>
#include <functional>
#include <iosfwd>
#include <map>
#include <vector>

#include "common/Process.h"
#include "common/ProcessState.h"

// Qué pasó en el último turno de CPU (la lógica no imprime; la presentación lo hace aparte).
struct SliceEvent {
    int pid = -1;
    int startTick = 0;          // reloj al iniciar el turno
    int endTick = 0;            // reloj al terminar el turno
    int executed = 0;           // unidades de tiempo consumidas: min(quantum, tiempo restante)
    int remainingAfter = 0;     // tiempo restante del proceso después del turno
    bool finished = false;      // true si terminó y NO se reinsertó en la cola
};

// Contadores por proceso, llevados por el planificador.
struct SchedulerStats {
    int waitingTime = 0;        // unidades que pasó en READY esperando CPU
    int executionTime = 0;      // unidades que estuvo en CPU
    int arrivalTick = 0;        // reloj en que entró a la cola de listos
    int finishTick = -1;        // reloj en que terminó (-1 si aún no termina)
};

class SchedulerRR {
public:
    // Se llama cada vez que cambia el estado de un proceso (para avisar al registro).
    using StateChangeCallback =
        std::function<void(Process&, ProcessState oldState, ProcessState newState)>;

    explicit SchedulerRR(int quantum);   // lanza std::invalid_argument si quantum <= 0

    // Mete un proceso al final de la cola y lo marca READY.
    // Devuelve false (y no hace nada) si p es nullptr, si ya está en la cola,
    // o si no tiene tiempo restante.
    bool addReady(Process* p);

    // Ejecuta UN turno: toma el primero de la cola, lo pone RUNNING, consume
    // min(quantum, tiempoRestante) y lo deja FINISHED (no se reinserta) o READY (al final).
    // Devuelve el proceso ya actualizado, o nullptr si la cola está vacía.
    Process* runNextSlice();

    bool hasReady() const;
    int readyCount() const;

    void setQuantum(int quantum);        // lanza std::invalid_argument si quantum <= 0
    int getQuantum() const;
    int currentTick() const;             // reloj total de CPU

    void setStateChangeCallback(StateChangeCallback cb);

    // Consulta (sin efectos secundarios)
    const SliceEvent& lastEvent() const;
    const std::vector<Process*>& finishedProcesses() const;   // en orden de término
    const SchedulerStats* statsOf(int pid) const;             // nullptr si no lo conoce

    // Presentación (consola); reciben el flujo para poder probarlas
    void printReadyQueue(std::ostream& out) const;
    void printLastEvent(std::ostream& out) const;
    void printFinished(std::ostream& out) const;
    void printStatus(std::ostream& out) const;     // quantum + reloj + cola
    void printReadyQueue() const;                  // atajos a std::cout
    void printStatus() const;

private:
    void changeState(Process& p, ProcessState newState);
    bool isQueued(int pid) const;

    int quantum_;
    int tick_ = 0;
    std::deque<Process*> ready_;                 // la cola NO es dueña de los Process
    std::vector<Process*> finished_;
    std::map<int, SchedulerStats> stats_;        // por pid
    SliceEvent last_;
    StateChangeCallback onStateChange_;
};
