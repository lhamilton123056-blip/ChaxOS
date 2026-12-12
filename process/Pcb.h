// Pcb.h - Motor del PCB (la política Round Robin está en cpu/RoundRobin). Implementa la parte del PCB del
// "Flujo General de Proyecto" (pasos 4, 5, 8, 9, 10 y 14) y reacciona a lo que escribe la MMU
// (pasos 6, 7, 11, 12, 13) leyendo la carpeta Ejecución.
//
// Cada llamada a tick() hace, en este orden:
//   1. (paso 14) borra de Ejecución los procesos TERMINATED detectados en el tick anterior
//   2. (pasos 4-5) lee de Ejecución los PCBInput.json nuevos (status NEW), asigna PID/PPID,
//      crea su PCBProcessing.json y escribe en Asignación el MMUInput.json para la MMU
//   3. lee lo que cambió la MMU en Ejecución: READY/WAITING/ZOMBIE y bloques de memoria
//   4. (paso 8) Round Robin: elige el siguiente READY (uno por tick) -> RUNNING y ejecuta 1 tick
//   5. (paso 9) si ticksRemaining == 0 -> TERMINATED + notificación (el archivo se borra en el
//      siguiente tick); si se acabó el quantum -> READY al final de la cola
//   6. (paso 10) escribe ticks restantes y estado en Ejecución (y en Asignación si el archivo existe)
#ifndef PCB_H
#define PCB_H

#include <iosfwd>
#include <string>
#include <vector>
#include "PidQueue.h"
#include "ProcessRegistry.h"
#include "RoundRobin.h"

struct PcbConfig {
    std::string executionDir;    // carpeta "Ejecución"
    std::string allocationDir;   // carpeta "Asignación"
    int quantum = 4;             // ticks consecutivos que un proceso puede usar la CPU (>= 1)
    std::ostream* log = nullptr; // bitácora de cada tick; nullptr = silencioso
};

struct Notification {
    int         tick;
    int         pid;
    std::string name;
    std::string text;
};

class PcbManager {
public:
    explicit PcbManager(const PcbConfig& config);

    void tick();

    int  currentTick() const { return tick_; }
    int  runningPid() const { return sched_.running(); }           // 0 = CPU libre
    const std::vector<int>& runTrace() const { return trace_; }    // PID que ejecutó cada tick (0 = ocioso)
    const std::vector<Notification>& notifications() const { return notifications_; }
    std::vector<int> readySnapshot() const { return sched_.readyQueue(); }

    ProcessRegistry&       registry()       { return registry_; }
    const ProcessRegistry& registry() const { return registry_; }

private:
    void removeTerminated();
    void admitNewProcesses();
    void syncFromMmu();
    void runOneTick();
    void flushFiles();

    void notify(const Process& p, const std::string& text);
    void say(const std::string& text);
    std::string executionPath(const Process& p) const;
    std::string allocationPath(const Process& p) const;

    PcbConfig       cfg_;
    ProcessRegistry registry_;
    RoundRobinScheduler sched_;    // política Round Robin (cpu/): cola de listos y quantum
    PidQueue        toRemove_;     // TERMINATED detectados; su archivo se borra el tick siguiente
    int             tick_;
    std::vector<int>          trace_;
    std::vector<Notification> notifications_;
};

#endif
