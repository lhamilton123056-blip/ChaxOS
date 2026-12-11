// Simulación completa del flujo del profe con el CSV (sistema de archivos y MMU simulados).
// Uso: ./ejemplo [ruta_csv] [quantum]      (por defecto data/DatosEntrada.csv y quantum 3)
#include <filesystem>
#include <iostream>
#include "Pcb.h"
#include "StubFileSystem.h"
#include "StubMmu.h"

int main(int argc, char** argv) {
    std::string csv = argc > 1 ? argv[1] : "data/DatosEntrada.csv";
    int quantum = argc > 2 ? std::atoi(argv[2]) : 3;
    const std::string root = "sim";
    std::filesystem::remove_all(root);

    PcbConfig cfg;
    cfg.executionDir = root + "/Ejecucion";
    cfg.allocationDir = root + "/Asignacion";
    cfg.quantum = quantum;
    cfg.log = &std::cout;

    PcbManager pcb(cfg);
    StubFileSystem fsys(csv, cfg.executionDir);
    StubMmu mmu(cfg.executionDir, cfg.allocationDir, /*totalMB*/ 64, /*frameMB*/ 4, &std::cout);
    if (fsys.count() == 0) { std::cerr << "No se pudo leer " << csv << "\n"; return 1; }

    std::cout << "Round Robin, quantum = " << quantum << "\n\n";
    for (int guard = 0; guard < 500; ++guard) {
        fsys.release(pcb.currentTick());   // el Sistema de Archivos deja los NEW segun CreateTick
        pcb.tick();
        mmu.step();
        if (fsys.allReleased() && pcb.registry().empty()) break;
    }
    std::cout << "\nOrden de ejecucion por tick (0 = CPU ociosa):\n";
    for (std::size_t t = 0; t < pcb.runTrace().size(); ++t)
        std::cout << pcb.runTrace()[t] << (t + 1 < pcb.runTrace().size() ? " " : "\n");
    std::cout << "\nNotificaciones de terminados:\n";
    for (const auto& n : pcb.notifications())
        std::cout << "  tick " << n.tick << ": PID " << n.pid << " (" << n.name << ") " << n.text << "\n";
}
