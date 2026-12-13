// ejemplo.cpp - Simulacion completa del flujo del profe usando el CSV
// (el Sistema de Archivos y la MMU son simulados).
//
// Uso:  ./ejemplo [ruta_csv] [quantum]
// Por defecto usa data/DatosEntrada.csv y quantum 3.
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include "Pcb.h"
#include "StubFileSystem.h"
#include "StubMmu.h"

int main(int argc, char** argv) {
    std::string rutaCsv = "data/DatosEntrada.csv";
    int quantum = 3;
    if (argc > 1) rutaCsv = argv[1];
    if (argc > 2) quantum = std::atoi(argv[2]);

    // La simulacion trabaja en la carpeta "sim" (se borra y se crea de nuevo cada vez)
    const std::string raiz = "sim";
    std::filesystem::remove_all(raiz);

    ConfigPcb config;
    config.carpetaEjecucion = raiz + "/Ejecucion";
    config.carpetaAsignacion = raiz + "/Asignacion";
    config.quantum = quantum;
    config.bitacora = &std::cout;   // que el PCB escriba en pantalla lo que va haciendo

    GestorPcb pcb(config);
    SistemaArchivosSimulado sistemaArchivos(rutaCsv, config.carpetaEjecucion);
    MmuSimulada mmu(config.carpetaEjecucion, config.carpetaAsignacion, 64, 4, &std::cout);

    if (sistemaArchivos.cantidad() == 0) {
        std::cerr << "No se pudo leer " << rutaCsv << "\n";
        return 1;
    }

    std::cout << "Round Robin, quantum = " << quantum << "\n\n";

    // Cada vuelta es un tick. El limite de 500 vueltas evita que se cicle por error.
    for (int vuelta = 0; vuelta < 500; ++vuelta) {
        sistemaArchivos.soltar(pcb.tickActual());   // el Sistema de Archivos deja los NEW segun CreateTick
        pcb.tick();                                 // trabaja el PCB
        mmu.paso();                                 // trabaja la MMU
        if (sistemaArchivos.todosSoltados() && pcb.registro().estaVacio()) break;
    }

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
