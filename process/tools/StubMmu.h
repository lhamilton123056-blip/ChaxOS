// StubMmu.h - MMU SIMULADA, solo para probar el PCB. NO es parte de este equipo.
// (La MMU de verdad la hace el otro subequipo. Esta es una version chiquita para poder probar.)
//
// Sigue los pasos 6, 7, 11, 12 y 13 del flujo del profe:
//   - lee la carpeta Asignacion y trata de dar memoria (paginacion: la memoria se reparte en
//     "frames" de tamano fijo)
//   - si no alcanza la memoria, deja el proceso en ESPERANDO ("Memory Pending")
//   - si un proceso tiene ticks = 0 y no esta TERMINADO, lo marca ZOMBIE
//   - libera la memoria en cuanto ve un proceso TERMINADO o ZOMBIE
#ifndef STUBMMU_H
#define STUBMMU_H

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include "PcbFiles.h"

class MmuSimulada {
public:
    // totalMB = memoria total, frameMB = tamano de cada frame
    MmuSimulada(const std::string& carpetaEjecucion, const std::string& carpetaAsignacion,
                int totalMB = 64, int frameMB = 4, std::ostream* bitacora = nullptr)
        : ejecucion_(carpetaEjecucion), asignacion_(carpetaAsignacion), frameMB_(frameMB),
          duenoDeFrame_(totalMB / frameMB, 0), bitacora_(bitacora) {}

    // Cuantos frames estan libres (un frame libre tiene dueno 0)
    int framesLibres() const {
        return static_cast<int>(std::count(duenoDeFrame_.begin(), duenoDeFrame_.end(), 0));
    }

    // Se llama una vez por tick, DESPUES de GestorPcb::tick().
    void paso() {
        // Pasos 11 y 13: liberar la memoria de los terminados y marcar zombies
        std::vector<ArchivoProceso> archivos = archivosDeEjecucion();
        for (std::size_t i = 0; i < archivos.size(); ++i) {
            Proceso p;
            if (!cargar(archivos[i].ruta, p)) continue;

            if (p.estado == Estado::TERMINADO || p.estado == Estado::ZOMBIE) {
                liberar(archivos[i].pid);
            } else if (p.ticksRestantes == 0 && p.estado != Estado::NUEVO) {
                p.estado = Estado::ZOMBIE;
                p.descripcion = "";
                guardar(archivos[i].ruta, p);
                liberar(archivos[i].pid);
                decir("PID " + std::to_string(archivos[i].pid) + " ZOMBIE (ticks = 0 sin TERMINATED)");
            }
        }

        // Paso 6: leer Asignacion, dar memoria (o dejar esperando) y borrar el archivo de Asignacion
        std::vector<std::filesystem::path> peticiones;
        std::error_code ec;
        for (const std::filesystem::directory_entry& e : std::filesystem::directory_iterator(asignacion_, ec)) {
            if (e.is_regular_file() && e.path().extension() == ".json") peticiones.push_back(e.path());
        }
        std::sort(peticiones.begin(), peticiones.end());

        archivos = archivosDeEjecucion();
        for (std::size_t i = 0; i < peticiones.size(); ++i) {
            std::string texto, error;
            JsonPlano json;
            int pid = 0;
            if (!leerArchivo(peticiones[i].string(), texto)) continue;
            if (!leerJsonPlano(texto, json, error)) continue;
            if (!json.obtenerEntero("pid", pid)) continue;

            std::filesystem::remove(peticiones[i], ec);   // la MMU borra el archivo de Asignacion

            const ArchivoProceso* archivo = buscarArchivo(archivos, pid);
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

    // Lista los archivos de control (los que tienen "pid") que hay en Ejecucion
    std::vector<ArchivoProceso> archivosDeEjecucion() const {
        std::vector<ArchivoProceso> resultado;
        std::error_code ec;
        for (const std::filesystem::directory_entry& e : std::filesystem::directory_iterator(ejecucion_, ec)) {
            if (!e.is_regular_file() || e.path().extension() != ".json") continue;
            std::string texto, error;
            JsonPlano json;
            int pid = 0;
            if (leerArchivo(e.path().string(), texto) && leerJsonPlano(texto, json, error) &&
                json.obtenerEntero("pid", pid)) {
                ArchivoProceso a;
                a.pid = pid;
                a.ruta = e.path().string();
                resultado.push_back(a);
            }
        }
        std::sort(resultado.begin(), resultado.end(), menorPid);   // ordenados por PID
        return resultado;
    }

    static bool menorPid(const ArchivoProceso& x, const ArchivoProceso& y) {
        return x.pid < y.pid;
    }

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

    // Intenta darle frames al proceso. Si no hay suficientes, queda ESPERANDO.
    void intentarAsignar(const std::string& ruta, Proceso& p) {
        int necesarios = (p.memoriaMB + frameMB_ - 1) / frameMB_;   // se redondea hacia arriba

        if (necesarios > framesLibres()) {
            if (p.estado != Estado::ESPERANDO) {
                decir("PID " + std::to_string(p.pid) + " " + p.nombre + " WAITING (Memory Pending)");
            }
            p.estado = Estado::ESPERANDO;
            p.descripcion = "Memory Pending";
            guardar(ruta, p);
            return;
        }

        // Hay memoria: se toman los primeros frames libres (First Fit)
        p.bloques.clear();
        for (std::size_t f = 0; f < duenoDeFrame_.size() && static_cast<int>(p.bloques.size()) < necesarios; ++f) {
            if (duenoDeFrame_[f] == 0) {
                duenoDeFrame_[f] = p.pid;
                p.bloques.push_back(static_cast<int>(f));
            }
        }
        p.estado = Estado::LISTO;
        p.descripcion = "";
        guardar(ruta, p);
        decir("PID " + std::to_string(p.pid) + " " + p.nombre + " READY con " +
              std::to_string(necesarios) + " frames");
    }

    // Libera todos los frames de un proceso
    void liberar(int pid) {
        for (std::size_t f = 0; f < duenoDeFrame_.size(); ++f) {
            if (duenoDeFrame_[f] == pid) duenoDeFrame_[f] = 0;
        }
    }

    void decir(const std::string& texto) {
        if (bitacora_ != nullptr) *bitacora_ << "    [MMU simulada] " << texto << "\n";
    }

    std::string      ejecucion_;
    std::string      asignacion_;
    int              frameMB_;
    std::vector<int> duenoDeFrame_;   // para cada frame: PID del dueno (0 = libre)
    std::ostream*    bitacora_;
};

#endif
