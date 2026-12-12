// ProcessRegistry.h - Registro central de procesos.
// POLÍTICA DE PROPIEDAD: el registro es el ÚNICO dueño de los Process.
// Los demás módulos guardan PIDs (int) o punteros no propietarios obtenidos con
// findByPid(); nunca deben hacer delete ni conservar el puntero tras remove().
#ifndef PROCESSREGISTRY_H
#define PROCESSREGISTRY_H

#include <functional>
#include <iosfwd>
#include <string>
#include <vector>
#include "LinkedList.h"

enum class UpdateResult { OK, NOT_FOUND, INVALID_TRANSITION };

class ProcessRegistry {
public:
    ProcessRegistry() : nextPid_(kInitPid + 1) {}

    // Crea un proceso NEW con PID único autoincremental (desde 2; el 1 es el sistema).
    // ticksRemaining = ticksRequired. Devuelve el PID.
    int create(const ProcessSpec& spec, int ppid = kInitPid);

    Process*       findByPid(int pid)       { return list_.findByPid(pid); }
    const Process* findByPid(int pid) const { return list_.findByPid(pid); }

    bool remove(int pid) { return list_.removeByPid(pid); }

    // Cambia estado respetando isValidTransition(); ajusta statusDescription
    // ("Memory Pending" en WAITING, vacía en los demás).
    UpdateResult updateState(int pid, ProcessState newState);

    // Actualiza ticks restantes (mínimo 0). false si no existe el pid.
    bool setTicksRemaining(int pid, int remaining);

    // Bloques de memoria asignados (los escribe la MMU). false si no existe el pid.
    bool setAssignedBlocks(int pid, const std::vector<int>& blocks);

    std::vector<int> pids() const;   // PIDs en orden de creación (útil para iterar mientras se elimina)
    void traverse(const std::function<void(const Process&)>& fn) const { list_.traverse(fn); }
    void print(std::ostream& os) const;

    std::size_t size() const { return list_.size(); }
    bool empty() const { return list_.empty(); }

private:
    LinkedList list_;
    int        nextPid_;
};

#endif
