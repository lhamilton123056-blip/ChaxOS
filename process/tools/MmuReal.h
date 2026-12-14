// MmuReal.h - La MMU del flujo del profe, hecha con el MemoryManager REAL del equipo de memoria.
//
// MemoryManager (memory/) sabe repartir la memoria (paginacion, First Fit y swapping FIFO) pero
// no sabe nada de las carpetas ni de los JSON. Esta clase es el "puente": hace lo que el PDF
// del profe le pide a la MMU y deja el reparto de memoria en manos de MemoryManager.
//
// Pasos del PDF que cumple (se llama una vez por tick, DESPUES de GestorPcb::tick()):
//   6  : lee la carpeta Asignacion, trata de asignar memoria y borra el archivo de Asignacion.
//        Si no hay memoria suficiente (RAM + swap) el proceso queda ESPERANDO ("Memory Pending").
//   7  : escribe en Ejecucion el estado LISTO y los bloques de memoria asignados
//   11 : si ticksRestantes = 0 y el proceso no esta TERMINADO, lo marca ZOMBIE y libera su memoria
//   12 : reintenta asignar memoria a los procesos que estaban ESPERANDO
//   13 : libera la memoria de inmediato si el estado es TERMINADO
//
// Equivalencias: 1 pagina = 1 marco (frame). Los MB que pide el proceso se pasan a bytes y
// MemoryManager los redondea hacia arriba a paginas completas.
#ifndef MMUREAL_H
#define MMUREAL_H

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <set>
#include <string>
#include <vector>
#include "PcbFiles.h"
#include "memory/MemoryManager.h"

class MmuReal {
public:
    MmuReal(const std::string& carpetaEjecucion, const std::string& carpetaAsignacion,
            const MemoryConfig& config, std::ostream* bitacora = nullptr)
        : ejecucion_(carpetaEjecucion), asignacion_(carpetaAsignacion),
          memoria_(config), bitacora_(bitacora) {}

    int framesLibres() const { return static_cast<int>(memoria_.framesLibres()); }
    const MemoryManager& memoria() const { return memoria_; }

    // Se llama una vez por tick, DESPUES de GestorPcb::tick().
    void paso() {
        // Pasos 11 y 13: liberar la memoria de los terminados y marcar zombies
        std::vector<ArchivoProceso> archivos = archivosDeEjecucion();
        for (std::size_t i = 0; i < archivos.size(); ++i) {
            Proceso p;
            if (!cargar(archivos[i].ruta, p)) continue;

            if (p.estado == Estado::TERMINADO || p.estado == Estado::ZOMBIE) {
                liberar(p.pid);
            } else if (p.ticksRestantes == 0 && p.estado != Estado::NUEVO) {
                p.estado = Estado::ZOMBIE;
                p.descripcion = "";
                guardar(archivos[i].ruta, p);
                liberar(p.pid);
                decir("PID " + std::to_string(p.pid) + " ZOMBIE (ticks = 0 sin TERMINATED)");
            } else if (asignados_.count(p.pid) > 0) {
                // Si el swapping movio paginas de este proceso, se actualiza su lista de bloques
                std::vector<int> actuales = memoria_.marcosDeProceso(p.pid);
                if (p.bloques != actuales) {
                    p.bloques = actuales;
                    guardar(archivos[i].ruta, p);
                }
            }
        }

        // Paso 6: leer Asignacion, asignar memoria (o dejar esperando) y borrar el archivo de Asignacion
        std::vector<ArchivoProceso> peticiones = archivosDeAsignacion();
        archivos = archivosDeEjecucion();
        for (std::size_t i = 0; i < peticiones.size(); ++i) {
            std::error_code ec;
            std::filesystem::remove(peticiones[i].ruta, ec);   // la MMU borra el archivo de Asignacion

            const ArchivoProceso* archivo = buscarArchivo(archivos, peticiones[i].pid);
            if (archivo == nullptr) continue;
            Proceso p;
            if (!cargar(archivo->ruta, p) || p.estado != Estado::NUEVO) continue;
            intentarAsignar(archivo->ruta, p);
        }

        // Paso 12: reintentar con los que estan esperando memoria
        archivos = archivosDeEjecucion();
        for (std::size_t i = 0; i < archivos.size(); ++i) {
            Proceso p;
            if (cargar(archivos[i].ruta, p) && p.estado == Estado::ESPERANDO) {
                intentarAsignar(archivos[i].ruta, p);
            }
        }
    }

private:
    struct ArchivoProceso {
        int         pid;
        std::string ruta;
    };

    static bool menorPid(const ArchivoProceso& x, const ArchivoProceso& y) {
        return x.pid < y.pid;
    }

    // Lee el PID de un archivo JSON (devuelve false si no es un archivo valido con "pid")
    static bool leerPid(const std::string& ruta, int& pid) {
        std::string texto, error;
        JsonPlano json;
        return leerArchivo(ruta, texto) && leerJsonPlano(texto, json, error) &&
               json.obtenerEntero("pid", pid);
    }

    // Lista los archivos .json de una carpeta que tienen "pid", ordenados por PID
    static std::vector<ArchivoProceso> archivosConPid(const std::string& carpeta) {
        std::vector<ArchivoProceso> resultado;
        std::error_code ec;
        for (const std::filesystem::directory_entry& e : std::filesystem::directory_iterator(carpeta, ec)) {
            if (!e.is_regular_file() || e.path().extension() != ".json") continue;
            ArchivoProceso a;
            a.ruta = e.path().string();
            if (leerPid(a.ruta, a.pid)) resultado.push_back(a);
        }
        std::sort(resultado.begin(), resultado.end(), menorPid);
        return resultado;
    }

    std::vector<ArchivoProceso> archivosDeEjecucion() const { return archivosConPid(ejecucion_); }
    std::vector<ArchivoProceso> archivosDeAsignacion() const { return archivosConPid(asignacion_); }

    static const ArchivoProceso* buscarArchivo(const std::vector<ArchivoProceso>& archivos, int pid) {
        for (std::size_t i = 0; i < archivos.size(); ++i) {
            if (archivos[i].pid == pid) return &archivos[i];
        }
        return nullptr;
    }

    static bool cargar(const std::string& ruta, Proceso& p) {
        std::string texto, error;
        JsonPlano json;
        return leerArchivo(ruta, texto) && leerJsonPlano(texto, json, error) &&
               leerPcbProcessing(json, p, error);
    }

    static void guardar(const std::string& ruta, const Proceso& p) {
        escribirArchivo(ruta, crearJsonProcessing(p));
    }

    // Le pide la memoria a MemoryManager. Si alcanza: LISTO con sus bloques. Si no: ESPERANDO.
    void intentarAsignar(const std::string& ruta, Proceso& p) {
        const std::size_t bytes = static_cast<std::size_t>(p.memoriaMB) * 1024 * 1024;

        bool hayMemoria = true;
        if (bytes > 0) {
            hayMemoria = memoria_.allocateProcess(p.pid, bytes);   // First Fit; si hace falta, swap FIFO
        }

        if (!hayMemoria) {
            if (p.estado != Estado::ESPERANDO) {
                decir("PID " + std::to_string(p.pid) + " " + p.nombre + " WAITING (Memory Pending)");
            }
            p.estado = Estado::ESPERANDO;
            p.descripcion = "Memory Pending";
            guardar(ruta, p);
            return;
        }

        if (bytes > 0) asignados_.insert(p.pid);
        p.bloques = memoria_.marcosDeProceso(p.pid);   // los marcos de RAM que le toco
        p.estado = Estado::LISTO;
        p.descripcion = "";
        guardar(ruta, p);
        decir("PID " + std::to_string(p.pid) + " " + p.nombre + " READY con " +
              std::to_string(p.bloques.size()) + " marcos en RAM");
    }

    // Libera la memoria de un proceso (solo si de verdad tenia memoria asignada)
    void liberar(int pid) {
        if (asignados_.erase(pid) > 0) {
            memoria_.liberarProceso(pid);
        }
    }

    void decir(const std::string& texto) {
        if (bitacora_ != nullptr) *bitacora_ << "    [MMU real] " << texto << "\n";
    }

    std::string        ejecucion_;
    std::string        asignacion_;
    MemoryManager      memoria_;
    std::set<int>      asignados_;   // PIDs que tienen memoria asignada en MemoryManager
    std::ostream*      bitacora_;
};

#endif
