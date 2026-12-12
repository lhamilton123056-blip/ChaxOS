// Process.h - Contrato común del subequipo PCB (procesos, estados y lista enlazada).
// Usado por MMU, Sistema de Archivos e integración. No modificar sin avisar a los otros equipos.
// Campos y estados tomados de las especificaciones del profesor (PCBInput / PCBProcessing / MMUInput).
#ifndef PROCESS_H
#define PROCESS_H

#include <cctype>
#include <string>
#include <vector>

// PID 1 está reservado para el "sistema" (padre de todos los procesos): los procesos
// de usuario empiezan en el PID 2 y su PPID es 1 (igual que en los JSON del profe).
constexpr int kInitPid = 1;

// NEW      : recién leído de la carpeta Ejecución (lo manda el Sistema de Archivos)
// READY    : MMU le asignó memoria; espera su turno de CPU (cola Round Robin)
// RUNNING  : tiene la CPU
// WAITING  : MMU no tuvo memoria suficiente ("Memory Pending")
// ZOMBIE   : ticksRemaining == 0 pero nadie lo marcó TERMINATED (lo marca MMU)
// TERMINATED: terminó; MMU libera su memoria y PCB borra su archivo un tick después
enum class ProcessState { NEW, READY, RUNNING, WAITING, ZOMBIE, TERMINATED };

// Datos que llegan en PCBInput.json (lo demás lo calcula el PCB).
struct ProcessSpec {
    std::string name;
    int priority;          // Round Robin NO la usa para planificar; se conserva y se pasa tal cual
    int ticksRequired;
    int requiredMemoryMB;
};

// Contenido de PCBProcessing.json (archivo de control del PCB en la carpeta Ejecución).
struct Process {
    int              pid;
    int              ppid;
    std::string      name;
    int              priority;
    int              ticksRequired;
    int              ticksRemaining;          // empieza igual a ticksRequired
    int              requiredMemoryMB;
    std::vector<int> memoryAssignedBlocks;    // los escribe la MMU
    ProcessState     state;
    std::string      statusDescription;       // p. ej. "Memory Pending" cuando WAITING
    int              quantumRemaining;        // propio de Round Robin (0 si no está corriendo)
};

// Texto que se escribe en el campo "status" del JSON.
inline const char* stateToString(ProcessState s) {
    switch (s) {
        case ProcessState::NEW:        return "NEW";
        case ProcessState::READY:      return "READY";
        case ProcessState::RUNNING:    return "RUNNING";
        case ProcessState::WAITING:    return "WAITING_MEMORY";  // igual que PCBProcessing.json del profe
        case ProcessState::ZOMBIE:     return "ZOMBIE";
        case ProcessState::TERMINATED: return "TERMINATED";
    }
    return "UNKNOWN";
}

// Lee un status del JSON (sin distinguir mayúsculas). Acepta los nombres del PDF y del JSON de muestra.
inline bool parseState(const std::string& text, ProcessState& out) {
    std::string t;
    for (char c : text) t += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (t == "NEW")                                   { out = ProcessState::NEW;        return true; }
    if (t == "READY")                                 { out = ProcessState::READY;      return true; }
    if (t == "RUNNING")                               { out = ProcessState::RUNNING;    return true; }
    if (t == "WAITING" || t == "WAITING_MEMORY")      { out = ProcessState::WAITING;    return true; }
    if (t == "ZOMBIE")                                { out = ProcessState::ZOMBIE;     return true; }
    if (t == "TERMINATED" || t == "TERMINADO")        { out = ProcessState::TERMINATED; return true; }
    return false;
}

// Descripción que acompaña al estado (el PDF pide "Memory Pending" para Waiting).
inline const char* defaultDescription(ProcessState s) {
    return s == ProcessState::WAITING ? "Memory Pending" : "";
}

// Reglas de cambio de estado (flujo del profe):
//   NEW -> READY | WAITING                 (MMU, pasos 6-7)
//   WAITING -> READY                       (MMU cuando hay memoria, paso 12)
//   READY -> RUNNING                       (PCB, paso 8)
//   RUNNING -> READY (fin de quantum) | TERMINATED (ticks == 0, PCB)
//   READY | RUNNING | WAITING -> ZOMBIE    (MMU, paso 11)
//   ZOMBIE -> TERMINATED                   (PCB lo "recoge")
//   TERMINATED es terminal. Mismo estado -> no es transición.
inline bool isValidTransition(ProcessState from, ProcessState to) {
    switch (from) {
        case ProcessState::NEW:        return to == ProcessState::READY || to == ProcessState::WAITING;
        case ProcessState::WAITING:    return to == ProcessState::READY || to == ProcessState::ZOMBIE;
        case ProcessState::READY:      return to == ProcessState::RUNNING || to == ProcessState::ZOMBIE;
        case ProcessState::RUNNING:    return to == ProcessState::READY || to == ProcessState::TERMINATED ||
                                              to == ProcessState::ZOMBIE;
        case ProcessState::ZOMBIE:     return to == ProcessState::TERMINATED;
        case ProcessState::TERMINATED: return false;
    }
    return false;
}

#endif
