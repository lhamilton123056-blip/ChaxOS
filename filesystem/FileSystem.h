// FileSystem.h - Sistema de Archivos simulado (inicio del Flujo General de Proyecto).
//
//   Paso 1  El CSV (DatosEntrada.csv) se deja a mano en la carpeta "Archivos".
//   Paso 2  installFromCsv(): por cada fila crea la ruta (carpetas) dentro de "Almacenamiento",
//           reserva un inodo y bloques de disco, y guarda <app>_Inodo.json con toda la info.
//   Paso 3  release(tick): cuando llega el CreateTick de una app, deja en "Ejecución" su
//           PCBInput.json con status NEW. El archivo de Almacenamiento NO se borra: se queda
//           hasta que alguien llame remove() (los archivos permanecen hasta que se eliminen).
//
// Cada módulo toma de aquí solo lo que le sirve: el PCB lee name / requiredMemoryMB / priority /
// ticksRequired del PCBInput.json; el resto (inodo, bloques, permisos, fechas, disco) es del
// Sistema de Archivos y no viaja a Ejecución.
//
// Asignación de disco: el disco se divide en bloques de blockMB; a cada archivo se le dan los
// primeros bloques libres (first fit, pueden quedar separados) y se guardan en el inodo ("blocks").
#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

struct FsConfig {
    std::string csvPath;          // carpeta "Archivos": DatosEntrada.csv
    std::string storageDir;       // carpeta "Almacenamiento"
    std::string executionDir;     // carpeta "Ejecución"
    int diskMB  = 1000;           // capacidad del disco simulado
    int blockMB = 40;             // tamaño de un bloque de disco
    int firstInode = 101;         // primer número de inodo (igual que la muestra del profe)
    std::ostream* log = nullptr;  // bitácora; nullptr = silencioso
    std::function<std::string()> clock;   // "AAAA-MM-DD HH:MM:SS"; por defecto, la hora del sistema
};

// Inodo = lo que guarda <app>_Inodo.json (campos y orden de la muestra SistemaArchivos.json).
struct Inode {
    std::string name;             // chrome.app
    std::string path;             // /apps/chrome.app  (InstallPath + nombre)
    int requiredMemoryMB = 0;
    int requiredDiskMB = 0;
    int priority = 0;
    int ticksRequired = 0;
    std::string permissions = "rwx";
    int inode = 0;
    std::vector<int> blocks;
    std::string creationDate;
    std::string lastAccessDate;

    // Solo del flujo (no se guardan en el inodo)
    int  createTick = 0;
    bool released = false;        // ya se mandó a Ejecución
    std::string folder;           // carpeta del inodo dentro de Almacenamiento
    std::string inodeFile;        // ruta completa de <app>_Inodo.json
};

class FileSystem {
public:
    explicit FileSystem(const FsConfig& config);

    // Pasos 1-2. false si no se pudo leer el CSV o le faltan columnas (el motivo queda en errors()).
    // Las filas inválidas (datos mal escritos, duplicados, disco lleno) se rechazan una por una y
    // quedan en errors(); las demás se instalan.
    bool installFromCsv();

    // Paso 3. Manda a Ejecución las apps con createTick <= nowTick que aún no se enviaron.
    // Devuelve cuántas envió.
    int release(int nowTick);
    bool allReleased() const;

    // Elimina una app instalada: borra su carpeta e inodo de Almacenamiento y libera sus bloques.
    // false si no existe.
    bool remove(const std::string& name);

    const std::vector<Inode>& apps() const { return apps_; }
    const std::vector<std::string>& errors() const { return errors_; }
    const Inode* find(const std::string& name) const;
    int totalBlocks() const { return static_cast<int>(owner_.size()); }
    int freeBlocks() const;

private:
    void say(const std::string& text);
    void reject(int line, const std::string& why);
    std::string now() const;
    bool allocate(Inode& in, int blocksNeeded);
    bool writeInode(const Inode& in);

    FsConfig cfg_;
    std::vector<Inode> apps_;
    std::vector<int> owner_;       // por bloque: 0 = libre, si no número de inodo
    std::vector<std::string> errors_;
    int nextInode_;
};

#endif
