// Mmu.h - MMU (Memory Management Unit) del flujo general. Equipo de Memoria.
//
// Habla con el PCB únicamente por archivos JSON (carpetas Asignación y Ejecución). La asignación de
// marcos (paginación + First Fit) la hace MemoryManager.
//
// Cada llamada a step() (una por tick, después de PcbManager::tick()) hace, en este orden:
//   Pasos 11 y 13: revisa los archivos de Ejecución. Si el estado es TERMINATED o ZOMBIE libera su
//                  memoria de inmediato. Si ticksRemaining == 0 y NO está terminado ni es NEW,
//                  lo marca ZOMBIE en Ejecución y libera sus recursos.
//   Paso 6:        lee Asignación (MMUInput.json), intenta asignar memoria y BORRA ese archivo.
//                  Con memoria insuficiente el proceso queda WAITING con "Memory Pending".
//   Paso 7:        escribe en Ejecución el nuevo estado: READY (+ memoryAssignedBlocks) o WAITING.
//   Paso 12:       reintenta asignar a los procesos que estaban WAITING.
//
// memoryAssignedBlocks = números de marco (frame) de RAM. Un marco mide frameMB.
// En este flujo NO hay swapping: sin marcos libres el proceso espera (ver docs/politica_reemplazo.md).
#ifndef MMU_H
#define MMU_H

#include <iosfwd>
#include <string>
#include "MemoryManager.h"
#include "Process.h"

struct MmuConfig {
    std::string executionDir;     // carpeta "Ejecución"
    std::string allocationDir;    // carpeta "Asignación"
    int ramMB   = 64;             // RAM total
    int frameMB = 4;              // tamaño de marco/página
    std::ostream* log = nullptr;  // bitácora; nullptr = silencioso
};

class Mmu {
public:
    // Lanza std::invalid_argument si frameMB < 1 o ramMB < frameMB.
    explicit Mmu(const MmuConfig& config);

    void step();

    int totalFrames() const { return static_cast<int>(memory_.totalFrames()); }
    int freeFrames() const { return static_cast<int>(memory_.freeFrames()); }
    const MemoryManager& memory() const { return memory_; }

private:
    void say(const std::string& text);
    void releaseFinished();
    void readAllocationRequests();
    void retryWaiting();
    bool tryAssign(const std::string& path, Process& p);
    void release(int pid);

    MmuConfig     cfg_;
    MemoryManager memory_;
};

#endif
