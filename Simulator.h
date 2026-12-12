// Simulator.h - Integración: conecta Sistema de Archivos -> PCB (con Round Robin) -> MMU
// siguiendo el "Flujo General de Proyecto". Aquí no hay lógica de ningún módulo, solo el orden
// en que se ejecutan y la preparación de las cuatro carpetas de trabajo.
//
//   <root>/Archivos         CSV de entrada (se deja a mano)         lee: Sistema de Archivos
//   <root>/Almacenamiento   inodos de las apps instaladas            escribe: Sistema de Archivos
//   <root>/Ejecucion        PCBInput / PCBProcessing de cada proceso escriben: FS (NEW), PCB, MMU
//   <root>/Asignacion       MMUInput.json que el PCB le pide a la MMU escribe: PCB   borra: MMU
#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <iosfwd>
#include <string>
#include <vector>
#include "Pcb.h"

struct SimConfig {
    std::string root = "simulacion";
    std::string csv;              // vacío = <root>/Archivos/DatosEntrada.csv
    int quantum  = 3;             // ticks consecutivos por turno (Round Robin)
    int ramMB    = 64;
    int frameMB  = 4;
    int diskMB   = 1000;
    int blockMB  = 40;            // tamaño de bloque de disco
    int maxTicks = 500;           // tope de seguridad
};

struct SimResult {
    bool ok = false;                  // la simulación pudo arrancar y todos los procesos terminaron
    std::string error;                // motivo si no pudo arrancar
    bool stalled = false;             // quedaron procesos esperando una memoria que nunca va a haber
    bool maxTicksReached = false;
    int  ticks = 0;
    int  installed = 0;               // apps instaladas por el Sistema de Archivos
    int  totalFrames = 0;
    int  freeFramesAtEnd = 0;
    std::vector<std::string> fsErrors;       // filas del CSV rechazadas
    std::vector<int> trace;                  // PID que usó la CPU en cada tick (0 = ociosa)
    std::vector<Notification> notifications; // procesos terminados, en orden
};

// Ejecuta la simulación completa. `log` (puede ser nullptr) recibe la bitácora de todos los módulos.
// Borra y vuelve a crear Almacenamiento, Ejecucion y Asignacion bajo `root`; Archivos no se toca.
SimResult runSimulation(const SimConfig& cfg, std::ostream* log);

#endif
