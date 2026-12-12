// Pruebas de MemoryManager (marcos, First Fit, swap) y de la MMU (protocolo por archivos).
// Ejecutar desde la raíz del repo: make test_memory && ./test_memory
#include <filesystem>
#include <iostream>
#include <sstream>
#include "MemoryManager.h"
#include "Mmu.h"
#include "PcbFiles.h"

namespace fs = std::filesystem;
static int passed = 0, failed = 0;
#define CHECK(desc, cond) do { if (cond) { ++passed; std::cout << "[OK]   " << desc << "\n"; } \
    else { ++failed; std::cout << "[FAIL] " << desc << "\n"; } } while (0)
using V = std::vector<int>;

static const std::string T = "test_tmp";

// ---- utilidades para simular al PCB ----
struct Env {
    MmuConfig cfg;
    explicit Env(const std::string& n, int ramMB = 16, int frameMB = 4) {
        fs::remove_all(T + "/" + n);
        cfg.executionDir = T + "/" + n + "/Ejecucion";
        cfg.allocationDir = T + "/" + n + "/Asignacion";
        cfg.ramMB = ramMB; cfg.frameMB = frameMB;
    }
    std::string execPath(const Process& p) const { return cfg.executionDir + "/" + executionFileName(p); }
    std::string allocPath(const Process& p) const { return cfg.allocationDir + "/" + allocationFileName(p); }

    // Lo que hace el PCB al admitir un proceso: archivo de control en Ejecución + MMUInput en Asignación.
    Process admit(int pid, const std::string& name, int memMB, int ticks = 5) {
        Process p{};
        p.pid = pid; p.ppid = 1; p.name = name; p.priority = 1; p.ticksRequired = ticks; p.ticksRemaining = ticks;
        p.requiredMemoryMB = memMB; p.state = ProcessState::NEW; p.quantumRemaining = 0;
        fs::create_directories(cfg.executionDir); fs::create_directories(cfg.allocationDir);
        writeTextFile(execPath(p), toPcbProcessingJson(p));
        writeTextFile(allocPath(p), toMmuInputJson(p));
        return p;
    }
    Process read(const Process& p) const {
        std::string text, err; FlatJson j; Process out{};
        readTextFile(execPath(p), text); parseFlatJson(text, j, err); parsePcbProcessing(j, out, err);
        return out;
    }
    void write(const Process& p) const { writeTextFile(execPath(p), toPcbProcessingJson(p)); }
};

int main() {
    std::cout << "== MemoryManager: marcos y First Fit ==\n";
    { MemoryConfig c; c.ramBytes = 16; c.pageSize = 4; c.swapCapacity = 0;       // 4 marcos
      MemoryManager m(c); m.setOutput(nullptr);
      CHECK("RAM de 16 con paginas de 4 = 4 marcos, todos libres", m.totalFrames() == 4 && m.freeFrames() == 4);
      CHECK("redondeo hacia arriba: 5 bytes = 2 paginas", m.calcularPaginas(5) == 2 && m.calcularPaginas(0) == 0);
      CHECK("A (8 bytes = 2 marcos) usa los primeros: 0 y 1", m.allocateProcess(1, 8) && m.framesOf(1) == V({0, 1}));
      CHECK("B (8 bytes) usa 2 y 3", m.allocateProcess(2, 8) && m.framesOf(2) == V({2, 3}) && m.freeFrames() == 0);
      m.liberarProceso(1);
      CHECK("liberar A deja los marcos 0 y 1 libres", m.freeFrames() == 2 && m.framesOf(1).empty());
      CHECK("First Fit: C (4 bytes) toma el primer hueco, el marco 0", m.allocateProcess(3, 4) && m.framesOf(3) == V({0}));
      CHECK("sin swap y sin marcos libres, asignar falla sin corromper", !m.allocateProcess(4, 12) && m.framesOf(4).empty() && m.freeFrames() == 1);
      CHECK("0 bytes no se asigna", !m.allocateProcess(5, 0)); }

    std::cout << "== MemoryManager: swapping FIFO (opcional, apagado en el flujo del profe) ==\n";
    // Limitacion conocida (ver memory/README.md): con RAM y swap llenos a la vez, accessPage() no puede
    // traer una pagina de vuelta. Aqui el swap tiene un slot de sobra.
    { MemoryConfig c; c.ramBytes = 8; c.pageSize = 4; c.swapCapacity = 3;        // 2 marcos + 3 slots
      MemoryManager m(c); m.setOutput(nullptr);
      CHECK("P1 llena la RAM", m.allocateProcess(1, 8));
      CHECK("P2 cabe gracias al swap (desaloja las paginas mas viejas)", m.allocateProcess(2, 8));
      CHECK("las paginas de P1 salieron de RAM", !m.isResident(1, 0) && !m.isResident(1, 1) && m.isResident(2, 0));
      CHECK("accessPage trae una pagina de vuelta (swap in)", m.accessPage(1, 0) && m.isResident(1, 0)); }

    std::cout << "== Mmu: argumentos invalidos ==\n";
    { bool a = false, b = false; MmuConfig c; c.executionDir = T + "/x/E"; c.allocationDir = T + "/x/A";
      c.frameMB = 0; try { Mmu m(c); } catch (const std::invalid_argument&) { a = true; }
      c.frameMB = 8; c.ramMB = 4; try { Mmu m(c); } catch (const std::invalid_argument&) { b = true; }
      CHECK("frameMB 0 lanza invalid_argument", a);
      CHECK("RAM menor que un marco lanza invalid_argument", b); }

    std::cout << "== Mmu: pasos 6 y 7 (asignar, borrar Asignacion, escribir READY) ==\n";
    { Env e("asigna"); Process p = e.admit(2, "chrome.app", 10);       // 10 MB / 4 = 3 marcos
      Mmu mmu(e.cfg);
      mmu.step();
      Process r = e.read(p);
      CHECK("pasa de NEW a READY", r.state == ProcessState::READY);
      CHECK("memoryAssignedBlocks = marcos 0,1,2", r.memoryAssignedBlocks == V({0, 1, 2}));
      CHECK("la MMU borra el archivo de Asignacion", !fs::exists(e.allocPath(p)));
      CHECK("quedan 1 de 4 marcos libres", mmu.freeFrames() == 1 && mmu.totalFrames() == 4); }

    std::cout << "== Mmu: memoria insuficiente -> WAITING (Memory Pending) y reintento (paso 12) ==\n";
    { Env e("waiting"); Process a = e.admit(2, "A", 12);               // 3 marcos
      Process b = e.admit(3, "B", 8);                                  // 2 marcos: no caben (queda 1)
      Mmu mmu(e.cfg); mmu.step();
      Process rb = e.read(b);
      CHECK("A queda READY", e.read(a).state == ProcessState::READY);
      CHECK("B queda WAITING con 'Memory Pending'", rb.state == ProcessState::WAITING && rb.statusDescription == "Memory Pending");
      CHECK("tambien se borro el archivo de Asignacion de B", !fs::exists(e.allocPath(b)));
      mmu.step();
      CHECK("sigue esperando mientras no haya memoria", e.read(b).state == ProcessState::WAITING);
      Process ta = e.read(a); ta.state = ProcessState::TERMINATED; ta.ticksRemaining = 0; e.write(ta);   // paso 13
      mmu.step();
      CHECK("paso 13: TERMINATED libera su memoria de inmediato", e.read(b).state == ProcessState::READY);
      CHECK("B recibe los marcos que A dejo libres (First Fit: 0 y 1)", e.read(b).memoryAssignedBlocks == V({0, 1}));
      CHECK("A libero 3 marcos y B tomo 2: quedan 2 libres", mmu.freeFrames() == 2); }

    std::cout << "== Mmu: paso 11 (ticks = 0 sin TERMINATED -> ZOMBIE) ==\n";
    { Env e("zombie"); Process p = e.admit(2, "Z", 8);
      Mmu mmu(e.cfg); mmu.step();
      Process z = e.read(p); z.state = ProcessState::RUNNING; z.ticksRemaining = 0; e.write(z);
      mmu.step();
      CHECK("la MMU lo marca ZOMBIE", e.read(p).state == ProcessState::ZOMBIE);
      CHECK("y libera su memoria", mmu.freeFrames() == 4); }

    std::cout << "== Mmu: casos limite ==\n";
    { Env e("limite", 8, 4);                                           // 2 marcos
      Process cero = e.admit(2, "Cero", 0);
      Process enorme = e.admit(3, "Enorme", 100);
      Mmu mmu(e.cfg); mmu.step();
      CHECK("proceso de 0 MB: READY sin marcos", e.read(cero).state == ProcessState::READY && e.read(cero).memoryAssignedBlocks.empty());
      Process r = e.read(enorme);
      CHECK("proceso mayor que toda la RAM: WAITING y se avisa", r.state == ProcessState::WAITING &&
            r.statusDescription.find("Memory Pending") == 0 && r.statusDescription != "Memory Pending");
      writeTextFile(e.cfg.allocationDir + "/roto.mmu.json", "{ esto no es json");
      mmu.step();
      CHECK("archivo ilegible en Asignacion se aparta como .error", fs::exists(e.cfg.allocationDir + "/roto.mmu.json.error"));
      Process fantasma = e.admit(9, "Fantasma", 4); fs::remove(e.execPath(fantasma));
      mmu.step();
      CHECK("solicitud de un PID que ya no existe se descarta", !fs::exists(e.allocPath(fantasma))); }

    std::cout << "== Mmu: bitacora ==\n";
    { Env e("log"); std::ostringstream log; e.cfg.log = &log;
      e.admit(2, "L", 8); Mmu mmu(e.cfg); mmu.step();
      CHECK("escribe lo que hizo", log.str().find("READY") != std::string::npos); }

    std::cout << "\nResultado: " << passed << " OK, " << failed << " FAIL\n";
    fs::remove_all(T);
    return failed == 0 ? 0 : 1;
}
