// test_integration.cpp - Prueba de INTEGRACION: los tres modulos del repositorio funcionando
// con los MISMOS 4 procesos del CSV (chrome, firefox, spotify, discord).
//
//   1) process/ : el PCB completo (flujo de 14 pasos, Round Robin, "Memory Pending")
//                 1a) con la MMU simulada   1b) con la MMU REAL   1c) con la MMU real y mas swap
//   2) cpu/     : SchedulerRR con el contrato comun (common/Process.h)
//   3) memory/  : MemoryManager (paginacion, First Fit, swapping FIFO)
//
// Como correrla:
//   - Con CMake (desde la raiz):   cmake --build build   y luego   build/test_integration
//   - Con make (desde process/):   make test_integracion && ./test_integracion
// Busca el CSV en process/data/ (desde la raiz), ../process/data/ (desde build/) o data/ (desde process/).
// (Los mensajes [ALLOC], [FREE], [SWAP OUT]... los imprime MemoryManager por su cuenta.)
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
#include "MmuReal.h"

static int buenas = 0;
static int malas = 0;

#define PROBAR(descripcion, condicion) \
    do { \
        if (condicion) { ++buenas; std::cout << "[OK]   " << descripcion << "\n"; } \
        else           { ++malas;  std::cout << "[FAIL] " << descripcion << "\n"; } \
    } while (0)

static bool existeArchivo(const std::string& ruta) {
    std::ifstream archivo(ruta);
    return archivo.good();
}

// Lo que se anota de una corrida completa del flujo
struct Resultado {
    std::vector<Notificacion> avisos;   // terminados, en orden
    std::string bitacora;               // todo lo que dijo el PCB
    int ticksDeCpu = 0;                 // ticks en los que la CPU ejecuto algo
    bool registroVacio = false;         // paso 14: todos eliminados
    int framesLibresAlFinal = -1;       // memoria libre al terminar
    std::size_t bloquesDeChrome = 0;    // bloques que la MMU le dio a chrome (PID 2) al ponerlo LISTO
};

// Corre el flujo completo con los 4 procesos del CSV.
//   real = true  -> MMU real (MemoryManager);  false -> MMU simulada
//   swapPaginas  -> paginas de swap (solo para la MMU real)
static Resultado correrFlujo(const std::string& rutaCsv, const std::string& nombre,
                             bool real, int swapPaginas) {
    const std::string raiz = "test_tmp_integracion/" + nombre;
    std::filesystem::remove_all(raiz);

    std::ostringstream bitacora;   // guardamos lo que dice el PCB para poder revisarlo
    ConfigPcb config;
    config.carpetaEjecucion = raiz + "/Ejecucion";
    config.carpetaAsignacion = raiz + "/Asignacion";
    config.quantum = 3;
    config.bitacora = &bitacora;

    const std::size_t MB = 1024 * 1024;
    MemoryConfig memoriaConfig;
    memoriaConfig.ramBytes = 64 * MB;
    memoriaConfig.pageSize = 4 * MB;
    memoriaConfig.swapCapacity = static_cast<std::size_t>(swapPaginas);

    GestorPcb pcb(config);
    SistemaArchivosSimulado sistemaArchivos(rutaCsv, config.carpetaEjecucion);
    MmuSimulada mmuSimulada(config.carpetaEjecucion, config.carpetaAsignacion, 64, 4);
    MmuReal mmuReal(config.carpetaEjecucion, config.carpetaAsignacion, memoriaConfig);

    Resultado r;
    bool chromeRevisado = false;
    for (int vuelta = 0; vuelta < 500; ++vuelta) {
        sistemaArchivos.soltar(pcb.tickActual());
        pcb.tick();
        if (real) mmuReal.paso();
        else      mmuSimulada.paso();

        const Proceso* chrome = pcb.registro().buscar(2);
        if (!chromeRevisado && chrome != nullptr && chrome->estado == Estado::LISTO) {
            r.bloquesDeChrome = chrome->bloques.size();
            chromeRevisado = true;
        }
        if (sistemaArchivos.todosSoltados() && pcb.registro().estaVacio()) break;
    }

    r.avisos = pcb.notificaciones();
    r.bitacora = bitacora.str();
    for (std::size_t i = 0; i < pcb.historialCpu().size(); ++i) {
        if (pcb.historialCpu()[i] != 0) ++r.ticksDeCpu;
    }
    r.registroVacio = pcb.registro().estaVacio();
    r.framesLibresAlFinal = real ? mmuReal.framesLibres() : mmuSimulada.framesLibres();

    std::filesystem::remove_all(raiz);
    return r;
}

static bool terminaronEnOrden(const Resultado& r, int a, int b, int c, int d) {
    return r.avisos.size() == 4 && r.avisos[0].pid == a && r.avisos[1].pid == b &&
           r.avisos[2].pid == c && r.avisos[3].pid == d;
}

int main() {
    std::string rutaCsv = "data/DatosEntrada.csv";
    if (existeArchivo("process/data/DatosEntrada.csv")) rutaCsv = "process/data/DatosEntrada.csv";
    if (existeArchivo("../process/data/DatosEntrada.csv")) rutaCsv = "../process/data/DatosEntrada.csv";  // desde build/
    if (!existeArchivo(rutaCsv)) {
        std::cout << "[FAIL] no se encontro DatosEntrada.csv\n";
        return 1;
    }

    // Los 4 procesos del CSV: chrome 12 ticks/20 MB, firefox 10/25, spotify 6/10, discord 8/15
    const int ticks[4] = {12, 10, 6, 8};
    const int memoriaMB[4] = {20, 25, 10, 15};

    // ------------------------------------------------------------------
    std::cout << "== 1a) PCB completo con la MMU SIMULADA ==\n";
    {
        Resultado r = correrFlujo(rutaCsv, "simulada", false, 0);
        PROBAR("terminan los 4 procesos", r.avisos.size() == 4);
        PROBAR("orden de termino: spotify(4), chrome(2), firefox(3), discord(5)", terminaronEnOrden(r, 4, 2, 3, 5));
        PROBAR("ticks de termino: 22, 25, 32 y 37",
               r.avisos.size() == 4 && r.avisos[0].tick == 22 && r.avisos[1].tick == 25 &&
               r.avisos[2].tick == 32 && r.avisos[3].tick == 37);
        PROBAR("discord espero por memoria ('Memory Pending')",
               r.bitacora.find("WAITING: Memory Pending") != std::string::npos);
        PROBAR("al final el registro esta vacio (paso 14: todos eliminados)", r.registroVacio);
        PROBAR("la CPU ejecuto exactamente 36 ticks (12 + 10 + 6 + 8)", r.ticksDeCpu == 36);
        PROBAR("la MMU libero toda la memoria (16 frames libres)", r.framesLibresAlFinal == 16);
    }

    // ------------------------------------------------------------------
    std::cout << "== 1b) PCB completo con la MMU REAL (MemoryManager, RAM 64 MB, swap 2 paginas) ==\n";
    {
        Resultado r = correrFlujo(rutaCsv, "real", true, 2);
        PROBAR("terminan los 4 procesos", r.avisos.size() == 4);
        PROBAR("orden de termino: spotify(4), chrome(2), firefox(3), discord(5)", terminaronEnOrden(r, 4, 2, 3, 5));
        PROBAR("discord espera por memoria ('Memory Pending'): no cabe en RAM + swap",
               r.bitacora.find("WAITING: Memory Pending") != std::string::npos);
        PROBAR("la MMU le dio a chrome 5 bloques (20 MB / paginas de 4 MB)", r.bloquesDeChrome == 5);
        PROBAR("al final el registro esta vacio (paso 14: todos eliminados)", r.registroVacio);
        PROBAR("la CPU ejecuto exactamente 36 ticks", r.ticksDeCpu == 36);
        PROBAR("MemoryManager libero toda la memoria (16 marcos libres)", r.framesLibresAlFinal == 16);
    }

    // ------------------------------------------------------------------
    std::cout << "== 1c) PCB completo con la MMU REAL y mas swap (4 paginas): discord ya cabe, con swapping ==\n";
    {
        Resultado r = correrFlujo(rutaCsv, "real_swap", true, 4);
        PROBAR("terminan los 4 procesos", r.avisos.size() == 4);
        PROBAR("ya no hay 'Memory Pending': el swapping da lugar a discord",
               r.bitacora.find("WAITING: Memory Pending") == std::string::npos);
        PROBAR("la CPU ejecuto exactamente 36 ticks", r.ticksDeCpu == 36);
        PROBAR("MemoryManager libero toda la memoria (16 marcos libres)", r.framesLibresAlFinal == 16);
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
        PROBAR("marcosDeProceso(chrome) devuelve 5 marcos", memoria.marcosDeProceso(2).size() == 5);
        PROBAR("quedan 1 marco libre de 16 (5 + 7 + 3 = 15 usados)", memoria.framesLibres() == 1);

        memoria.liberarProceso(2);
        PROBAR("tras liberar chrome, sus paginas ya no estan en RAM", !memoria.isResident(2, 0));
        PROBAR("tras liberar chrome, marcosDeProceso queda vacio y hay 6 marcos libres",
               memoria.marcosDeProceso(2).empty() && memoria.framesLibres() == 6);
        PROBAR("discord (15 MB = 4 paginas) se asigna", memoria.allocateProcess(5, memoriaMB[3] * MB));
        PROBAR("las paginas de discord estan en RAM", memoria.isResident(5, 0));
    }

    std::filesystem::remove_all("test_tmp_integracion");
    std::cout << "\nResultado: " << buenas << " OK, " << malas << " FAIL\n";
    return malas == 0 ? 0 : 1;
}
