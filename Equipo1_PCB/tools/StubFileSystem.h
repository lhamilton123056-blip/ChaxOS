// StubFileSystem.h - SISTEMA DE ARCHIVOS SIMULADO, solo para probar el PCB.
// NO es parte de este equipo.
//
// Lee el CSV del profe y, cuando llega el tick indicado en la columna CreateTick, deja en la
// carpeta Ejecucion un PCBInput.json (con status NEW) por cada proceso.
#ifndef STUBFILESYSTEM_H
#define STUBFILESYSTEM_H

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "MiniJson.h"

class SistemaArchivosSimulado {
public:
    SistemaArchivosSimulado(const std::string& rutaCsv, const std::string& carpetaEjecucion)
        : carpeta_(carpetaEjecucion) {
        std::ifstream archivo(rutaCsv);
        std::string linea;
        std::getline(archivo, linea);                 // la primera linea es el encabezado
        while (std::getline(archivo, linea)) {
            if (linea.empty()) continue;

            // Separa la linea por comas
            std::vector<std::string> campos;
            std::stringstream ss(linea);
            std::string celda;
            while (std::getline(ss, celda, ',')) campos.push_back(celda);
            if (campos.size() < 7) continue;

            // Columnas: ProcessName,Priority,RequiredMemoryMB,RequiredDiskMB,TicksRequired,InstallPath,CreateTick
            FilaCsv fila;
            fila.nombre = campos[0];
            fila.prioridad = std::atoi(campos[1].c_str());
            fila.memoriaMB = std::atoi(campos[2].c_str());
            fila.ticks = std::atoi(campos[4].c_str());
            fila.tickDeCreacion = std::atoi(campos[6].c_str());
            fila.soltado = false;
            filas_.push_back(fila);
        }
    }

    // Suelta los procesos cuyo CreateTick ya llego y que todavia no se habian soltado.
    void soltar(int tickActual) {
        for (std::size_t i = 0; i < filas_.size(); ++i) {
            FilaCsv& f = filas_[i];
            if (f.soltado || f.tickDeCreacion > tickActual) continue;

            EscritorJson w;
            w.agregar("name", f.nombre);
            w.agregar("requiredMemoryMB", f.memoriaMB);
            w.agregar("priority", f.prioridad);
            w.agregar("ticksRequired", f.ticks);
            w.agregar("status", "NEW");
            escribirArchivo(carpeta_ + "/" + f.nombre + ".json", w.texto());
            f.soltado = true;
        }
    }

    bool todosSoltados() const {
        for (std::size_t i = 0; i < filas_.size(); ++i) {
            if (!filas_[i].soltado) return false;
        }
        return true;
    }

    std::size_t cantidad() const { return filas_.size(); }

private:
    struct FilaCsv {
        std::string nombre;
        int  prioridad;
        int  memoriaMB;
        int  ticks;
        int  tickDeCreacion;
        bool soltado;
    };
    std::string           carpeta_;
    std::vector<FilaCsv>  filas_;
};

#endif
