#include "ProcessRegistry.h"
#include <iostream>

int RegistroProcesos::crear(const DatosEntrada& datos, int ppid) {
    Proceso p;
    p.pid = siguientePid_;
    ++siguientePid_;                         // el siguiente proceso tendra otro PID
    p.ppid = ppid;
    p.nombre = datos.nombre;
    p.prioridad = datos.prioridad;
    p.ticksRequeridos = datos.ticksRequeridos;
    p.ticksRestantes = datos.ticksRequeridos;
    p.memoriaMB = datos.memoriaMB;
    p.estado = Estado::NUEVO;
    p.descripcion = descripcionDelEstado(Estado::NUEVO);
    p.quantumRestante = 0;

    lista_.agregarAlFinal(p);                // no puede fallar: el PID es nuevo
    return p.pid;
}

ResultadoCambio RegistroProcesos::cambiarEstado(int pid, Estado nuevoEstado) {
    Proceso* p = lista_.buscarPorPid(pid);
    if (p == nullptr) return ResultadoCambio::NO_EXISTE;
    if (!transicionValida(p->estado, nuevoEstado)) return ResultadoCambio::CAMBIO_INVALIDO;

    p->estado = nuevoEstado;
    p->descripcion = descripcionDelEstado(nuevoEstado);
    return ResultadoCambio::OK;
}

bool RegistroProcesos::ponerTicksRestantes(int pid, int ticks) {
    Proceso* p = lista_.buscarPorPid(pid);
    if (p == nullptr) return false;
    if (ticks < 0) ticks = 0;
    p->ticksRestantes = ticks;
    return true;
}

bool RegistroProcesos::ponerBloques(int pid, const std::vector<int>& bloques) {
    Proceso* p = lista_.buscarPorPid(pid);
    if (p == nullptr) return false;
    p->bloques = bloques;
    return true;
}

void RegistroProcesos::imprimir(std::ostream& salida) const {
    salida << "PID  PPID  NOMBRE        TICKS(rest/req)  MEM(MB)  ESTADO\n";
    for (std::size_t i = 0; i < lista_.tamano(); ++i) {
        const Proceso* p = lista_.obtenerEn(i);
        salida << p->pid << "    " << p->ppid << "     " << p->nombre << "    "
               << p->ticksRestantes << "/" << p->ticksRequeridos << "    "
               << p->memoriaMB << "    " << estadoATexto(p->estado);
        if (!p->descripcion.empty()) salida << " (" << p->descripcion << ")";
        salida << "\n";
    }
}
