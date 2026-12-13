// Pcb.h - El PCB (Process Control Block) con planificacion ROUND ROBIN.
//
// Implementa la parte del PCB del "Flujo General de Proyecto" del profe (pasos 4, 5, 8, 9, 10
// y 14) y reacciona a lo que escribe la MMU (pasos 6, 7, 11, 12 y 13) leyendo la carpeta
// Ejecucion.
//
// Que es Round Robin: los procesos listos esperan en una fila. El primero usa la CPU hasta
// gastar su "quantum" (su turno, medido en ticks). Si todavia le falta trabajo, se va al final
// de la fila y pasa el siguiente. La prioridad NO se usa.
//
// Cada vez que se llama a tick() el PCB hace, en este orden:
//   1. (paso 14)  borra de Ejecucion los procesos TERMINADOS detectados en el tick anterior
//   2. (pasos 4-5) lee los PCBInput.json nuevos (status NEW) de Ejecucion, les asigna PID y PPID,
//                  crea su PCBProcessing.json y escribe en Asignacion el MMUInput.json para la MMU
//   3. lee lo que cambio la MMU en Ejecucion: LISTO / ESPERANDO / ZOMBIE y los bloques de memoria
//   4. (paso 8)   Round Robin: elige el siguiente proceso LISTO (uno por tick) y ejecuta 1 tick
//   5. (paso 9)   si ticksRestantes llega a 0 -> TERMINADO + notificacion (su archivo se borra en
//                 el tick siguiente); si se acabo su quantum -> vuelve a LISTO al final de la fila
//   6. (paso 10)  escribe ticks restantes y estado en Ejecucion (y en Asignacion si el archivo existe)
#ifndef PCB_H
#define PCB_H

#include <iosfwd>
#include <string>
#include <vector>
#include "PidQueue.h"
#include "ProcessRegistry.h"

// Configuracion del PCB
struct ConfigPcb {
    std::string carpetaEjecucion;    // carpeta "Ejecucion"
    std::string carpetaAsignacion;   // carpeta "Asignacion"
    int quantum = 4;                 // ticks seguidos que un proceso puede usar la CPU (minimo 1)
    std::ostream* bitacora = nullptr;   // donde se escribe lo que pasa en cada tick (nullptr = nada)
};

// Aviso de que un proceso termino (paso 9: "manda notificacion del PID con nombre")
struct Notificacion {
    int         tick;
    int         pid;
    std::string nombre;
    std::string texto;
};

class GestorPcb {
public:
    explicit GestorPcb(const ConfigPcb& config);

    // Avanza la simulacion UN tick (hace los pasos de arriba).
    void tick();

    int  tickActual() const { return tick_; }
    int  pidEnCpu() const { return enCpu_; }                                   // 0 = CPU libre
    const std::vector<int>& historialCpu() const { return historial_; }        // PID que uso la CPU en cada tick (0 = nadie)
    const std::vector<Notificacion>& notificaciones() const { return notificaciones_; }
    std::vector<int> colaListos() const { return listos_.copia(); }            // PIDs que esperan turno

    RegistroProcesos&       registro()       { return registro_; }
    const RegistroProcesos& registro() const { return registro_; }

private:
    // Los pasos de tick(), cada uno en su propia funcion:
    void borrarTerminados();       // paso 14
    void admitirNuevos();          // pasos 4 y 5
    void leerCambiosDeMmu();       // pasos 6, 7, 11, 12 (lo que hizo la MMU)
    void ejecutarUnTick();         // pasos 8 y 9 (Round Robin)
    void guardarArchivos();        // paso 10

    void notificar(const Proceso& p, const std::string& texto);
    void decir(const std::string& texto);                     // escribe en la bitacora
    std::string rutaEjecucion(const Proceso& p) const;
    std::string rutaAsignacion(const Proceso& p) const;

    ConfigPcb         config_;
    RegistroProcesos  registro_;
    ColaPids          listos_;       // la fila de Round Robin (lista enlazada de PIDs)
    ColaPids          porBorrar_;    // TERMINADOS cuyo archivo se borra en el tick siguiente
    int               enCpu_;        // PID que tiene la CPU ahora (0 = nadie)
    int               tick_;
    std::vector<int>          historial_;
    std::vector<Notificacion> notificaciones_;
};

#endif
