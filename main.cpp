// main.cpp - Punto de entrada de ChaxOS. Solo integra: la logica esta en cada modulo.
//
// Corre la simulacion del "Flujo General de Proyecto" del profe:
//   Sistema de Archivos -> carpeta Ejecucion -> PCB (Round Robin) <-> MMU (carpeta Asignacion)
//
// - PCB (process/): lista enlazada, registro de procesos y Round Robin. Es el modulo real.
// - MMU: por defecto es la REAL (process/tools/MmuReal.h), que reparte la memoria con el
//   MemoryManager del equipo de memoria (paginacion, First Fit y swapping FIFO).
//   Con la opcion "simulada" se usa en su lugar una MMU de juguete (process/tools/StubMmu.h).
// - Sistema de Archivos: SIMULADO (process/tools/StubFileSystem.h): lee el CSV del profe y
//   deja los archivos PCBInput.json en la carpeta Ejecucion.
//
// Uso:  chaxos [ruta_csv] [quantum] [simulada]
//   ruta_csv : por defecto process/data/DatosEntrada.csv
//   quantum  : por defecto el de config/simulation_config.json (y si no existe, 3)
//   simulada : usa la MMU simulada en vez de la real
// Los parametros (quantum, RAM, pagina y swap) se leen de config/simulation_config.json.
// Los archivos de la simulacion se crean en la carpeta "sim" (se borra y se crea cada vez).
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "Pcb.h"
#include "StubFileSystem.h"
#include "StubMmu.h"
#include "MmuReal.h"

// Parametros de la simulacion (los valores de aqui son los de respaldo)
struct Parametros {
    int quantum = 3;       // ticks seguidos de CPU por turno
    int ramMB = 64;        // memoria RAM total
    int paginaMB = 4;      // tamano de pagina (y de marco)
    int swapPaginas = 2;   // paginas que caben en el area de swap
};

// Devuelve la primera ruta que exista (o la ultima si ninguna existe)
static std::string primeraQueExista(const std::string& a, const std::string& b, const std::string& c) {
    std::ifstream archivoA(a);
    if (archivoA.good()) return a;
    std::ifstream archivoB(b);
    return archivoB.good() ? b : c;
}

// Lee config/simulation_config.json. Si no existe o esta incompleto, quedan los valores de respaldo.
static void leerConfiguracion(Parametros& parametros) {
    const std::string ruta = primeraQueExista("config/simulation_config.json",
                                              "../config/simulation_config.json",
                                              "../../config/simulation_config.json");
    std::string texto, error;
    JsonPlano json;
    if (!leerArchivo(ruta, texto) || !leerJsonPlano(texto, json, error)) return;
    json.obtenerEntero("quantum", parametros.quantum);
    json.obtenerEntero("ramMB", parametros.ramMB);
    json.obtenerEntero("paginaMB", parametros.paginaMB);
    json.obtenerEntero("swapPaginas", parametros.swapPaginas);
}

int main(int argc, char** argv) {
    // 1) Parametros: archivo de configuracion y argumentos
    Parametros parametros;
    leerConfiguracion(parametros);

    std::string rutaCsv = primeraQueExista("process/data/DatosEntrada.csv", "data/DatosEntrada.csv",
                                           "../process/data/DatosEntrada.csv");
    bool usarSimulada = false;
    if (argc > 1) rutaCsv = argv[1];
    if (argc > 2) parametros.quantum = std::atoi(argv[2]);
    if (argc > 3 && std::string(argv[3]) == "simulada") usarSimulada = true;
    if (parametros.paginaMB < 1) parametros.paginaMB = 1;

    // 2) Carpetas de la simulacion
    const std::string raiz = "sim";
    std::filesystem::remove_all(raiz);

    ConfigPcb config;
    config.carpetaEjecucion = raiz + "/Ejecucion";
    config.carpetaAsignacion = raiz + "/Asignacion";
    config.quantum = parametros.quantum;
    config.bitacora = &std::cout;   // que el PCB escriba en pantalla lo que va haciendo

    // 3) Los modulos del flujo
    GestorPcb pcb(config);
    SistemaArchivosSimulado sistemaArchivos(rutaCsv, config.carpetaEjecucion);

    const std::size_t MB = 1024 * 1024;
    MemoryConfig memoriaConfig;
    memoriaConfig.ramBytes = static_cast<std::size_t>(parametros.ramMB) * MB;
    memoriaConfig.pageSize = static_cast<std::size_t>(parametros.paginaMB) * MB;
    memoriaConfig.swapCapacity = static_cast<std::size_t>(parametros.swapPaginas);
    MmuReal mmuReal(config.carpetaEjecucion, config.carpetaAsignacion, memoriaConfig, &std::cout);
    MmuSimulada mmuSimulada(config.carpetaEjecucion, config.carpetaAsignacion,
                            parametros.ramMB, parametros.paginaMB, &std::cout);

    if (sistemaArchivos.cantidad() == 0) {
        std::cerr << "No se pudo leer " << rutaCsv << "\n";
        return 1;
    }

    std::cout << "ChaxOS - simulacion del flujo general (PCB con Round Robin)\n";
    std::cout << "CSV: " << rutaCsv << "\n";
    std::cout << "quantum = " << parametros.quantum << ", RAM = " << parametros.ramMB
              << " MB, pagina = " << parametros.paginaMB << " MB, swap = " << parametros.swapPaginas
              << " paginas, MMU " << (usarSimulada ? "simulada" : "real (MemoryManager)") << "\n\n";

    // 4) Cada vuelta es un tick. El limite de 500 vueltas evita que se cicle por error.
    for (int vuelta = 0; vuelta < 500; ++vuelta) {
        sistemaArchivos.soltar(pcb.tickActual());   // el Sistema de Archivos deja los NEW segun CreateTick
        pcb.tick();                                 // trabaja el PCB
        const std::string copia = "sim/copias/tick_" + std::to_string(pcb.tickActual());

        //se guardan los archivos
        std::filesystem::create_directories(copia);
        std::filesystem::copy(config.carpetaEjecucion, copia + "/Ejecucion");
        std::filesystem::copy(config.carpetaAsignacion, copia + "/Asignacion");
        if (usarSimulada) mmuSimulada.paso();       // trabaja la MMU
        else              mmuReal.paso();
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
