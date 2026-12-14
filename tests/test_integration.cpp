// test_integration.cpp - Prueba de INTEGRACION: los tres modulos del repositorio funcionando
// con los MISMOS 4 procesos del CSV (chrome, firefox, spotify, discord).
//
//   1) process/ : el PCB completo (flujo de 14 pasos, Round Robin, "Memory Pending")
//   2) cpu/     : SchedulerRR con el contrato comun (common/Process.h)
//   3) memory/  : MemoryManager (paginacion, First Fit, swapping FIFO)
//
// Como correrla:
//   - Con CMake (desde la raiz):   cmake --build build   y luego   build/test_integration
//   - Con make (desde process/):   make test_integracion && ./test_integracion
// Busca el CSV en process/data/ (si se corre desde la raiz) o en data/ (si se corre desde process/).
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include "common/Process.h"
#include "common/ProcessState.h"
#include "cpu/SchedulerRR.h"
#include "memory/MemoryManager.h"
#include "Pcb.h"
#include "StubFileSystem.h"
#include "StubMmu.h"

static int buenas = 0;
static int malas = 0;

#define PROBAR(descripcion, condicion) \
    do { \
        if (condicion) { ++buenas; std::cout << "[OK]   " << descripcion << "\n"; } \
        else           { ++malas;  std::cout << "[FAIL] " << descripcion << "\n"; } \
    } while (0)

typedef std::vector<int> Lista;

static bool existeArchivo(const std::string& ruta) {
    std::ifstream archivo(ruta);
    return archivo.good();
}

int main() {
    std::string rutaCsv = "data/DatosEntrada.csv";
    if (existeArchivo("process/data/DatosEntrada.csv")) rutaCsv = "process/data/DatosEntrada.csv";
    if (!existeArchivo(rutaCsv)) {
        std::cout << "[FAIL] no se encontro DatosEntrada.csv\n";
        return 1;
    }

    // Los 4 procesos del CSV: chrome 12 ticks/20 MB, firefox 10/25, spotify 6/10, discord 8/15
    const int ticks[4] = {12, 10, 6, 8};
    const int memoriaMB[4] = {20, 25, 10, 15};

    // ------------------------------------------------------------------
    std::cout << "== 1) PCB completo: Sistema de Archivos -> PCB -> MMU (simuladas) ==\n";
    {
        const std::string raiz = "test_tmp_integracion";
        std::filesystem::remove_all(raiz);

        std::ostringstream bitacora;   // guardamos lo que dice el PCB para poder revisarlo
        ConfigPcb config;
        config.carpetaEjecucion = raiz + "/Ejecucion";
        config.carpetaAsignacion = raiz + "/Asignacion";
        config.quantum = 3;
        config.bitacora = &bitacora;

        GestorPcb pcb(config);
        SistemaArchivosSimulado sistemaArchivos(rutaCsv, config.carpetaEjecucion);
        MmuSimulada mmu(config.carpetaEjecucion, config.carpetaAsignacion, 64, 4);

        PROBAR("el CSV trae 4 procesos", sistemaArchivos.cantidad() == 4);
        for (int vuelta = 0; vuelta < 500; ++vuelta) {
            sistemaArchivos.soltar(pcb.tickActual());
            pcb.tick();
            mmu.paso();
            if (sistemaArchivos.todosSoltados() && pcb.registro().estaVacio()) break;
        }

        const std::vector<Notificacion>& avisos = pcb.notificaciones();
        PROBAR("terminan los 4 procesos", avisos.size() == 4);
        PROBAR("orden de termino: spotify(4), chrome(2), firefox(3), discord(5)",
               avisos.size() == 4 && avisos[0].pid == 4 && avisos[1].pid == 2 &&
               avisos[2].pid == 3 && avisos[3].pid == 5);
        PROBAR("ticks de termino: 22, 25, 32 y 37",
               avisos.size() == 4 && avisos[0].tick == 22 && avisos[1].tick == 25 &&
               avisos[2].tick == 32 && avisos[3].tick == 37);
        PROBAR("discord espero por memoria ('Memory Pending')",
               bitacora.str().find("WAITING: Memory Pending") != std::string::npos);
        PROBAR("al final el registro esta vacio (paso 14: todos eliminados)", pcb.registro().estaVacio());

        int usoDeCpu = 0;
        for (std::size_t i = 0; i < pcb.historialCpu().size(); ++i) {
            if (pcb.historialCpu()[i] != 0) ++usoDeCpu;
        }
        PROBAR("la CPU ejecuto exactamente 36 ticks (12 + 10 + 6 + 8)", usoDeCpu == 36);
        PROBAR("la MMU libero toda la memoria (16 frames libres)", mmu.framesLibres() == 16);

        std::filesystem::remove_all(raiz);
    }

    // ------------------------------------------------------------------
    std::cout << "== 2) CPU: SchedulerRR con el contrato comun (common/Process.h) ==\n";
    {
        std::vector<Process> procesos(4);
        SchedulerRR planificador(3);
        for (int i = 0; i < 4; ++i) {
            procesos[i].pid = i + 2;
            procesos[i].totalTime = ticks[i];
            procesos[i].remainingTime = ticks[i];
            procesos[i].state = ProcessState::NEW;
            planificador.addReady(&procesos[i]);
        }
        int turnos = 0;
        while (planificador.hasReady() && turnos < 100) {
            planificador.runNextSlice();
            ++turnos;
        }
        bool todosTerminaron = true;
        for (int i = 0; i < 4; ++i) {
            if (procesos[i].state != ProcessState::FINISHED || procesos[i].remainingTime != 0) todosTerminaron = false;
        }
        PROBAR("los 4 procesos terminan (FINISHED, sin tiempo restante)", todosTerminaron);
        PROBAR("el reloj de CPU marca 36 (12 + 10 + 6 + 8)", planificador.currentTick() == 36);
        PROBAR("cola vacia al final", !planificador.hasReady());
    }

    // ------------------------------------------------------------------
    std::cout << "== 3) Memoria: MemoryManager (paginas de 4 MB, RAM de 64 MB, swap de 8 paginas) ==\n";
    {
        const std::size_t MB = 1024 * 1024;
        MemoryConfig config;
        config.ramBytes = 64 * MB;
        config.pageSize = 4 * MB;
        config.swapCapacity = 8;
        MemoryManager memoria(config);

        PROBAR("chrome (20 MB = 5 paginas) se asigna", memoria.allocateProcess(2, memoriaMB[0] * MB));
        PROBAR("firefox (25 MB = 7 paginas) se asigna", memoria.allocateProcess(3, memoriaMB[1] * MB));
        PROBAR("spotify (10 MB = 3 paginas) se asigna", memoria.allocateProcess(4, memoriaMB[2] * MB));
        PROBAR("las paginas de chrome estan en RAM", memoria.isResident(2, 0) && memoria.isResident(2, 4));
        PROBAR("calcularPaginas(25 MB) = 7 (redondeo hacia arriba)", memoria.calcularPaginas(25 * MB) == 7);

        memoria.liberarProceso(2);
        PROBAR("tras liberar chrome, sus paginas ya no estan en RAM", !memoria.isResident(2, 0));
        PROBAR("discord (15 MB = 4 paginas) se asigna", memoria.allocateProcess(5, memoriaMB[3] * MB));
        PROBAR("las paginas de discord estan en RAM", memoria.isResident(5, 0));
    }

    std::cout << "\nResultado: " << buenas << " OK, " << malas << " FAIL\n";
    return malas == 0 ? 0 : 1;
}
