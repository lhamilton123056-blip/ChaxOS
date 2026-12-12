// Pruebas de integración: Sistema de Archivos + PCB (Round Robin) + MMU juntos, con el flujo completo.
// Ejecutar desde la raíz del repo: make test_integration && ./test_integration
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include "Simulator.h"

namespace fs = std::filesystem;
static int passed = 0, failed = 0;
#define CHECK(desc, cond) do { if (cond) { ++passed; std::cout << "[OK]   " << desc << "\n"; } \
    else { ++failed; std::cout << "[FAIL] " << desc << "\n"; } } while (0)
using V = std::vector<int>;

static const std::string T = "test_tmp/integracion";
static const char* kHeader = "ProcessName,Priority,RequiredMemoryMB,RequiredDiskMB,TicksRequired,InstallPath,CreateTick\r\n";

static SimConfig makeConfig(const std::string& name, const std::string& csvBody) {
    SimConfig c;
    c.root = T + "/" + name;
    fs::remove_all(c.root);
    fs::create_directories(c.root + "/Archivos");
    std::ofstream(c.root + "/Archivos/DatosEntrada.csv", std::ios::binary) << kHeader << csvBody;
    return c;
}

static int countFiles(const std::string& dir) {
    int n = 0; std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, ec); it != fs::recursive_directory_iterator(); it.increment(ec))
        if (it->is_regular_file()) ++n;
    return n;
}
static int busyTicks(const V& trace) { return static_cast<int>(std::count_if(trace.begin(), trace.end(), [](int p) { return p != 0; })); }

static const char* kProfe =
    "chrome.app,3,20,150,12,/apps,0\r\n"
    "firefox.app,2,25,120,10,/apps,3\r\n"
    "spotify.app,4,10,50,6,/apps,5\r\n"
    "discord.app,5,15,70,8,/apps,10\r\n";

int main() {
    std::cout << "== CSV del profe, quantum 3, RAM 64 MB ==\n";
    { SimConfig c = makeConfig("profe", kProfe); SimResult r = runSimulation(c, nullptr);
      CHECK("la simulacion termina bien", r.ok && r.error.empty() && !r.stalled && !r.maxTicksReached);
      CHECK("instala las 4 apps", r.installed == 4 && r.fsErrors.empty());
      CHECK("orden de CPU por tick (identico al del equipo de procesos con sus simulaciones)",
            r.trace == V({0,2,2,2,2,2,2,3,3,3,4,4,4,2,2,2,3,3,3,4,4,4,2,2,2,3,3,3,5,5,5,3,5,5,5,5,5,0}));
      CHECK("38 ticks", r.ticks == 38);
      CHECK("terminan en orden spotify, chrome, firefox, discord",
            r.notifications.size() == 4 && r.notifications[0].name == "spotify.app" && r.notifications[1].name == "chrome.app" &&
            r.notifications[2].name == "firefox.app" && r.notifications[3].name == "discord.app");
      CHECK("ticks de terminacion 22, 25, 32, 37", r.notifications[0].tick == 22 && r.notifications[1].tick == 25 &&
            r.notifications[2].tick == 32 && r.notifications[3].tick == 37);
      CHECK("la CPU trabajo exactamente 12 + 10 + 6 + 8 = 36 ticks", busyTicks(r.trace) == 36);
      CHECK("se libera toda la memoria", r.freeFramesAtEnd == r.totalFrames && r.totalFrames == 16);
      CHECK("paso 14: Ejecucion y Asignacion quedan vacias", countFiles(c.root + "/Ejecucion") == 0 && countFiles(c.root + "/Asignacion") == 0);
      CHECK("los archivos de Almacenamiento permanecen (4 inodos)", countFiles(c.root + "/Almacenamiento") == 4);
      CHECK("la carpeta Archivos no se toca", fs::exists(c.root + "/Archivos/DatosEntrada.csv")); }

    std::cout << "== La prioridad no cambia nada en Round Robin ==\n";
    { SimConfig a = makeConfig("prio_a", kProfe);
      SimConfig b = makeConfig("prio_b",
          "chrome.app,9,20,150,12,/apps,0\r\nfirefox.app,1,25,120,10,/apps,3\r\n"
          "spotify.app,1,10,50,6,/apps,5\r\ndiscord.app,0,15,70,8,/apps,10\r\n");
      CHECK("mismo orden con prioridades totalmente distintas", runSimulation(a, nullptr).trace == runSimulation(b, nullptr).trace); }

    std::cout << "== Quantum configurable ==\n";
    for (int q : {1, 2, 5, 100}) {
        SimConfig c = makeConfig("q" + std::to_string(q), kProfe); c.quantum = q;
        SimResult r = runSimulation(c, nullptr);
        CHECK("quantum " + std::to_string(q) + ": todos terminan y la CPU trabaja 36 ticks",
              r.ok && r.notifications.size() == 4 && busyTicks(r.trace) == 36 && r.freeFramesAtEnd == r.totalFrames);
    }
    { SimConfig c = makeConfig("q1b", "A,1,8,10,3,/apps,0\r\nB,1,8,10,3,/apps,0\r\n"); c.quantum = 1;
      SimResult r = runSimulation(c, nullptr);
      CHECK("quantum 1: A y B se alternan cada tick", r.ok && r.trace == V({0, 2, 3, 2, 3, 2, 3, 0})); }

    std::cout << "== Memoria: WAITING hasta que otro libere ==\n";
    { SimConfig c = makeConfig("espera", "Grande,1,40,50,4,/apps,0\r\nOtro,1,40,50,4,/apps,0\r\n"); c.quantum = 2;
      SimResult r = runSimulation(c, nullptr);
      CHECK("el segundo espera a que el primero libere la RAM y despues termina", r.ok && r.notifications.size() == 2 &&
            r.notifications[0].name == "Grande" && r.notifications[1].name == "Otro");
      CHECK("nunca corren juntos: Grande termina antes de que Otro use la CPU",
            std::find(r.trace.begin(), r.trace.end(), 3) > std::find(r.trace.begin(), r.trace.end(), 2) &&
            std::count(r.trace.begin(), r.trace.end(), 2) == 4 && std::count(r.trace.begin(), r.trace.end(), 3) == 4); }

    std::cout << "== Procesos que nunca caben ==\n";
    { SimConfig c = makeConfig("nocabe", "Enorme,1,500,50,4,/apps,0\r\n"); SimResult r = runSimulation(c, nullptr);
      CHECK("se detecta que la espera nunca termina y no cuelga", !r.ok && r.stalled && !r.maxTicksReached && r.ticks < 50); }
    { SimConfig c = makeConfig("nocabe2", "Enorme,1,500,50,4,/apps,0\r\nChico,1,8,50,4,/apps,0\r\n");
      SimResult r = runSimulation(c, nullptr);
      CHECK("uno enorme no impide que el chico termine, pero la simulacion avisa", !r.ok && r.stalled && r.notifications.size() == 1 && r.notifications[0].name == "Chico"); }

    std::cout << "== Disco y CSV con errores ==\n";
    { SimConfig c = makeConfig("disco", "A,1,8,150,3,/apps,0\r\nB,1,8,150,3,/apps,0\r\nC,1,8,40,3,/apps,0\r\n");
      c.diskMB = 200; SimResult r = runSimulation(c, nullptr);
      CHECK("B no cabe en disco: se rechaza y el resto corre", r.ok && r.installed == 2 && r.fsErrors.size() == 1 && r.notifications.size() == 2); }
    { SimConfig c = makeConfig("filasmalas", "A,1,8,10,3,/apps,0\r\nmala,x,8,10,3,/apps,0\r\nB,1,8,10,3,/apps,1\r\n");
      SimResult r = runSimulation(c, nullptr);
      CHECK("fila mala se reporta y no detiene la simulacion", r.ok && r.installed == 2 && r.fsErrors.size() == 1); }
    { SimConfig c = makeConfig("sinfilas", ""); SimResult r = runSimulation(c, nullptr);
      CHECK("CSV sin procesos termina enseguida", r.ok && r.installed == 0 && r.trace.size() <= 1); }
    { SimConfig c; c.root = T + "/sincsv"; fs::remove_all(c.root); SimResult r = runSimulation(c, nullptr);
      CHECK("sin CSV: error claro y no arranca", !r.ok && !r.error.empty()); }

    std::cout << "== Parametros invalidos y tope de ticks ==\n";
    { SimConfig c = makeConfig("param", kProfe); c.quantum = 0;
      CHECK("quantum 0 se rechaza", !runSimulation(c, nullptr).error.empty());
      c.quantum = 3; c.frameMB = 128;
      CHECK("marco mayor que la RAM se rechaza", !runSimulation(c, nullptr).error.empty());
      c.frameMB = 4; c.maxTicks = 5; SimResult r = runSimulation(c, nullptr);
      CHECK("maxTicks corta la simulacion y lo informa", !r.ok && r.maxTicksReached && r.ticks == 5); }

    std::cout << "== Se puede repetir sin basura de la corrida anterior ==\n";
    { SimConfig c = makeConfig("repite", kProfe); SimResult a = runSimulation(c, nullptr); SimResult b = runSimulation(c, nullptr);
      CHECK("dos corridas seguidas dan lo mismo", a.trace == b.trace && b.ok && countFiles(c.root + "/Almacenamiento") == 4); }

    std::cout << "== Bitacora ==\n";
    { SimConfig c = makeConfig("log", kProfe); std::ostringstream log; runSimulation(c, &log);
      const std::string s = log.str();
      CHECK("muestra el paso de cada modulo", s.find("[FS] instalado") != std::string::npos && s.find("[tick 1] NEW pid=2") != std::string::npos &&
            s.find("[MMU]") != std::string::npos && s.find("Memory Pending") != std::string::npos && s.find("NOTIFICACION PID 4 (spotify.app)") != std::string::npos); }

    std::cout << "\nResultado: " << passed << " OK, " << failed << " FAIL\n";
    fs::remove_all("test_tmp");
    return failed == 0 ? 0 : 1;
}
