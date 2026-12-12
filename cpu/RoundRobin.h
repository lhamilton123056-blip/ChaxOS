// RoundRobin.h - Política de planificación Round Robin (Equipo CPU).
//
// Decide QUIÉN usa la CPU en cada tick; no lee ni escribe archivos, no cambia estados de
// proceso y no administra memoria. El PCB (process/Pcb.*) la usa dentro de cada tick:
//
//     auto d = sched.dispatch(esReady);       // ¿quién corre este tick?  (0 = CPU ociosa)
//     ... el PCB consume 1 tick del proceso d.pid ...
//     auto r = sched.endTick(terminó);        // ¿sigue, se acabó el quantum o terminó?
//
// Reglas (Flujo General de Proyecto, pasos 8 y 9):
//   - La cola de listos es una lista enlazada de PIDs (common/PidQueue) y es FIFO.
//   - Un proceso conserva la CPU hasta agotar su quantum; entonces vuelve al final de la cola.
//   - Un proceso que termina NO se reinserta.
//   - La prioridad NO interviene: este módulo ni siquiera la conoce (solo maneja PIDs).
#ifndef ROUNDROBIN_H
#define ROUNDROBIN_H

#include <functional>
#include <vector>
#include "PidQueue.h"

class RoundRobinScheduler {
public:
    enum class TickResult {
        IDLE,             // nadie tenía la CPU
        CONTINUE,         // el mismo proceso sigue en el siguiente tick (le queda quantum)
        QUANTUM_EXPIRED,  // se acabó el quantum: volvió al final de la cola de listos
        FINISHED          // terminó: sale de la CPU y NO se reinserta
    };

    struct Dispatch {
        int  pid = 0;           // 0 = CPU ociosa (no hay nadie READY)
        bool switched = false;  // true si es un proceso nuevo en CPU (hay que pasarlo a RUNNING)
    };

    // quantum >= 1 (ticks consecutivos permitidos). Lanza std::invalid_argument si quantum < 1.
    explicit RoundRobinScheduler(int quantum);

    int quantum() const { return quantum_; }

    // Mete un PID al final de la cola de listos. false si ya estaba en la cola o ya corre.
    bool admit(int pid);

    // Saca un PID de la cola; si es el que corre, libera la CPU sin reinsertarlo.
    // false si no estaba ni en la cola ni en la CPU.
    bool remove(int pid);

    // Libera la CPU (sin reinsertar) si alguien la tenía. Úsese si el proceso dejó de ser RUNNING.
    void releaseCpu();

    // Elige el proceso de este tick. Si alguien conserva la CPU, sigue él; si no, saca de la cola
    // el primer PID para el que isReady(pid) sea true (los demás se descartan: ya no están listos).
    Dispatch dispatch(const std::function<bool(int)>& isReady);

    // Se llama después de ejecutar 1 tick del proceso en CPU. `finished` = ya no le quedan ticks.
    TickResult endTick(bool finished);

    int  running() const { return running_; }                  // 0 = ninguno
    int  quantumRemaining() const { return quantumLeft_; }
    bool hasReady() const { return !ready_.empty(); }
    std::size_t readyCount() const { return ready_.size(); }
    std::vector<int> readyQueue() const { return ready_.snapshot(); }

private:
    int      quantum_;
    int      running_;
    int      quantumLeft_;
    PidQueue ready_;
};

#endif
