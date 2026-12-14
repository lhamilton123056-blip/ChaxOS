// main.cpp - Punto de entrada de ChaxOS. Solo integra: la logica esta en cada modulo.
//
// Corre la simulacion del "Flujo General de Proyecto" del profe:
//   Sistema de Archivos -> carpeta Ejecucion -> PCB (Round Robin) <-> MMU (carpeta Asignacion)
//
// - El PCB es el modulo real de process/ (lista enlazada, registro de procesos y Round Robin).
// - El Sistema de Archivos y la MMU son SIMULADOS (process/tools/), porque la MMU real del
//   equipo de memoria todavia no lee ni escribe los JSON de las carpetas Ejecucion y Asignacion.
//
// Uso:  chaxos [ruta_csv] [quantum]
// Por defecto usa process/data/DatosEntrada.csv y quantum 3.
// Los archivos de la simulacion se crean en la carpeta "sim" (se borra y se crea cada vez).
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "Pcb.h"
#include "StubFileSystem.h"
#include "StubMmu.h"

// Dice si se puede abrir un archivo
static bool existeArchivo(const std::string& ruta) {
    std::ifstream archivo(ruta);
    return archivo.good();
}

int main(int argc, char** argv) {
    // 1) Datos de entrada: el CSV y el quantum
    std::string rutaCsv;
    if (argc > 1) {
        rutaCsv = argv[1];
    } else if (existeArchivo("process/data/DatosEntrada.csv")) {
        rutaCsv = "process/data/DatosEntrada.csv";   // si se corre desde la raiz del repositorio
    } else {
        rutaCsv = "data/DatosEntrada.csv";           // si se corre desde la carpeta process/
    }
    int quantum = 3;
    if (argc > 2) quantum = std::atoi(argv[2]);

    // 2) Carpetas de la simulacion
    const std::string raiz = "sim";
    std::filesystem::remove_all(raiz);

    ConfigPcb config;
    config.carpetaEjecucion = raiz + "/Ejecucion";
    config.carpetaAsignacion = raiz + "/Asignacion";
    config.quantum = quantum;
    config.bitacora = &std::cout;   // que el PCB escriba en pantalla lo que va haciendo

    // 3) Los tres modulos del flujo
    GestorPcb pcb(config);
    SistemaArchivosSimulado sistemaArchivos(rutaCsv, config.carpetaEjecucion);
    MmuSimulada mmu(config.carpetaEjecucion, config.carpetaAsignacion, 64, 4, &std::cout);

    if (sistemaArchivos.cantidad() == 0) {
        std::cerr << "No se pudo leer " << rutaCsv << "\n";
        return 1;
    }

    std::cout << "ChaxOS - simulacion del flujo general (PCB con Round Robin)\n";
    std::cout << "CSV: " << rutaCsv << "   quantum = " << quantum << "\n\n";

    // 4) Cada vuelta es un tick. El limite de 500 vueltas evita que se cicle por error.
    for (int vuelta = 0; vuelta < 500; ++vuelta) {
        sistemaArchivos.soltar(pcb.tickActual());   // el Sistema de Archivos deja los NEW segun CreateTick
        pcb.tick();                                 // trabaja el PCB
        mmu.paso();                                 // trabaja la MMU
        if (sistemaArchivos.todosSoltados() && pcb.registro().estaVacio()) break;
    }

    // 5) Resumen
    std::cout << "\nOrden de ejecucion por tick (0 = CPU ociosa):\n";
    const std::vector<int>& historial = pcb.historialCpu();
    for (std::size_t t = 0; t < historial.size(); ++t) {
        std::cout << historial[t];
        std::cout << (t + 1 < historial.size() ? " " : "\n");
    }

    std::cout << "\nNotificaciones de terminados:\n";
    const std::vector<Notificacion>& avisos = pcb.notificaciones();
    for (std::size_t i = 0; i < avisos.size(); ++i) {
        std::cout << "  tick " << avisos[i].tick << ": PID " << avisos[i].pid
                  << " (" << avisos[i].nombre << ") " << avisos[i].texto << "\n";
    }
    return 0;
}
