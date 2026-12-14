// ProcessRegistry.h - REGISTRO de procesos: aqui viven todos los procesos del PCB.
//
// REGLA IMPORTANTE: el registro es el unico dueno de los procesos. Los demas modulos solo
// guardan PIDs (numeros) o punteros prestados que obtienen con buscar(). Nunca hay que
// hacer delete sobre esos punteros ni usarlos despues de llamar a eliminar().
#ifndef PROCESSREGISTRY_H
#define PROCESSREGISTRY_H

#include <iosfwd>
#include <string>
#include <vector>
#include "LinkedList.h"

// Resultado de intentar cambiar el estado de un proceso
enum class ResultadoCambio { OK, NO_EXISTE, CAMBIO_INVALIDO };

class RegistroProcesos {
public:
    RegistroProcesos() : siguientePid_(PID_SISTEMA + 1) {}

    // Crea un proceso en estado NUEVO con un PID que no se repite (2, 3, 4...).
    // ticksRestantes empieza igual a ticksRequeridos. Devuelve el PID nuevo.
    int crear(const DatosEntrada& datos, int ppid = PID_SISTEMA);

    Proceso*       buscar(int pid)       { return lista_.buscarPorPid(pid); }
    const Proceso* buscar(int pid) const { return lista_.buscarPorPid(pid); }

    bool eliminar(int pid) { return lista_.eliminarPorPid(pid); }

    // Cambia el estado solo si el cambio esta permitido (ver transicionValida en Process.h).
    // Tambien actualiza la descripcion ("Memory Pending" si pasa a ESPERANDO).
    ResultadoCambio cambiarEstado(int pid, Estado nuevoEstado);

    // Pone los ticks restantes (nunca menos de 0). false si el PID no existe.
    bool ponerTicksRestantes(int pid, int ticks);

    // Guarda los bloques de memoria asignados (los decide la MMU). false si el PID no existe.
    bool ponerBloques(int pid, const std::vector<int>& bloques);

    std::vector<int> pids() const { return lista_.pids(); }   // PIDs en orden de creacion
    void recorrer(void (*accion)(const Proceso&)) const { lista_.recorrer(accion); }   // aplica una funcion a cada proceso
    void imprimir(std::ostream& salida) const;                // tabla de procesos en pantalla

    std::size_t tamano() const { return lista_.tamano(); }
    bool estaVacio() const { return lista_.estaVacia(); }

private:
    ListaEnlazada lista_;
    int           siguientePid_;
};

#endif
