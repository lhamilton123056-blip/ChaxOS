// StubFileSystem.h - SIMULACIÓN del Sistema de Archivos, solo para probar el PCB.
// NO es parte de este equipo. Lee el CSV del profe y, en el tick indicado (CreateTick), deja en la
// carpeta Ejecución un PCBInput.json (status NEW) por proceso.
#ifndef STUBFILESYSTEM_H
#define STUBFILESYSTEM_H

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "MiniJson.h"

class StubFileSystem {
public:
    StubFileSystem(const std::string& csvPath, const std::string& executionDir)
        : dir_(executionDir) {
        std::ifstream in(csvPath);
        std::string line;
        std::getline(in, line);                       // encabezado
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::vector<std::string> f;
            std::stringstream ss(line);
            std::string cell;
            while (std::getline(ss, cell, ',')) f.push_back(cell);
            if (f.size() < 7) continue;
            // ProcessName,Priority,RequiredMemoryMB,RequiredDiskMB,TicksRequired,InstallPath,CreateTick
            rows_.push_back({f[0], std::atoi(f[1].c_str()), std::atoi(f[2].c_str()),
                             std::atoi(f[4].c_str()), std::atoi(f[6].c_str()), false});
        }
    }

    // Suelta los procesos cuyo CreateTick <= now y que aún no se han soltado.
    void release(int now) {
        for (Row& r : rows_) {
            if (r.released || r.createTick > now) continue;
            JsonWriter w;
            w.add("name", r.name).add("requiredMemoryMB", r.memMB).add("priority", r.priority)
             .add("ticksRequired", r.ticks).add("status", "NEW");
            writeTextFile(dir_ + "/" + r.name + ".json", w.str());
            r.released = true;
        }
    }
    bool allReleased() const { for (const Row& r : rows_) if (!r.released) return false; return true; }
    std::size_t count() const { return rows_.size(); }

private:
    struct Row { std::string name; int priority, memMB, ticks, createTick; bool released; };
    std::string dir_;
    std::vector<Row> rows_;
};

#endif
