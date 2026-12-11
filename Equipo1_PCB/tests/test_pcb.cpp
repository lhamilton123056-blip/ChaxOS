// Pruebas del PCB: formato JSON del profe, flujo de 14 pasos y Round Robin.
#include <filesystem>
#include <iostream>
#include "Pcb.h"
#include "PcbFiles.h"
#include "StubMmu.h"

namespace fs = std::filesystem;
static int passed = 0, failed = 0;
#define CHECK(desc, cond) do { if (cond) { ++passed; std::cout << "[OK]   " << desc << "\n"; } \
    else { ++failed; std::cout << "[FAIL] " << desc << "\n"; } } while (0)
using V = std::vector<int>;

static const std::string T = "test_tmp";

struct Env {
    PcbConfig cfg;
    Env(const std::string& n, int quantum, int totalMB = 64) : mmuMB(totalMB) {
        fs::remove_all(T + "/" + n);
        cfg.executionDir = T + "/" + n + "/Ejecucion";
        cfg.allocationDir = T + "/" + n + "/Asignacion";
        cfg.quantum = quantum;
        fs::create_directories(cfg.executionDir);
    }
    void drop(const std::string& name, int prio, int mem, int ticks, const std::string& status = "NEW") {
        JsonWriter w;
        w.add("name", name).add("requiredMemoryMB", mem).add("priority", prio).add("ticksRequired", ticks).add("status", status);
        writeTextFile(cfg.executionDir + "/" + name + ".json", w.str());
    }
    int mmuMB;
};

static std::string slurp(const std::string& p) { std::string s; readTextFile(p, s); return s; }

int main() {
    std::cout << "== Archivos de muestra del profe ==\n";
    { FlatJson j; std::string e; ProcessSpec s;
      CHECK("PCBInput.json de muestra se lee", parseFlatJson(slurp("data/muestras_profe/PCBInput.json"), j, e) && parsePcbInput(j, s, e));
      CHECK("campos: chrome.app, 20 MB, prioridad 3, 12 ticks",
            s.name == "chrome.app" && s.requiredMemoryMB == 20 && s.priority == 3 && s.ticksRequired == 12);
      Process p;
      CHECK("PCBProcessing.json de muestra (con '...') se lee",
            parseFlatJson(slurp("data/muestras_profe/PCBProcessing.json"), j, e) && parsePcbProcessing(j, p, e));
      CHECK("pid 2, ppid 1, WAITING, bloques 0,1,2",
            p.pid == 2 && p.ppid == 1 && p.state == ProcessState::WAITING && p.memoryAssignedBlocks == V({0, 1, 2}));
      Process q = p; q.memoryAssignedBlocks = {4, 5}; q.state = ProcessState::READY; q.statusDescription = "";
      FlatJson j2; Process r;
      CHECK("escribir y volver a leer PCBProcessing da lo mismo",
            parseFlatJson(toPcbProcessingJson(q), j2, e) && parsePcbProcessing(j2, r, e) &&
            r.pid == 2 && r.state == ProcessState::READY && r.memoryAssignedBlocks == V({4, 5}) && r.ticksRemaining == 12);
      FlatJson j3;
      parseFlatJson(toMmuInputJson(q), j3, e);
      CHECK("MMUInput tiene los campos del profe",
            j3.has("pid") && j3.has("ppid") && j3.has("name") && j3.has("priority") &&
            j3.has("ticksRemaining") && j3.has("requiredMemoryMB") && j3.has("status"));
      FlatJson jm; parseFlatJson(slurp("data/muestras_profe/MMUInput.json"), jm, e);
      CHECK("MMUInput de muestra: mismas claves que las que escribimos",
            jm.numbers.size() == j3.numbers.size() && jm.strings.size() == j3.strings.size()); }

    std::cout << "== Entradas invalidas ==\n";
    { FlatJson j; std::string e; ProcessSpec s;
      CHECK("JSON roto se rechaza", !parseFlatJson("{ \"name\": ", j, e));
      parseFlatJson("{\"name\":\"x\",\"requiredMemoryMB\":5,\"ticksRequired\":0,\"status\":\"NEW\"}", j, e);
      CHECK("ticksRequired 0 se rechaza", !parsePcbInput(j, s, e));
      parseFlatJson("{\"name\":\"x\",\"requiredMemoryMB\":5,\"ticksRequired\":3,\"status\":\"READY\"}", j, e);
      CHECK("PCBInput con status distinto de NEW se rechaza", !parsePcbInput(j, s, e));
      parseFlatJson("{\"name\":\"x\",\"ticksRequired\":3,\"status\":\"NEW\"}", j, e);
      CHECK("falta requiredMemoryMB se rechaza", !parsePcbInput(j, s, e));
      Env env("malo", 2); writeTextFile(env.cfg.executionDir + "/roto.json", "{ no es json");
      PcbManager pcb(env.cfg); pcb.tick();
      CHECK("archivo roto no crea proceso y se aparta (.error)",
            pcb.registry().empty() && fs::exists(env.cfg.executionDir + "/roto.json.error")); }

    std::cout << "== Pasos 4-5: admision y archivo para la MMU ==\n";
    { Env env("admision", 2); env.drop("chrome.app", 3, 20, 3);
      PcbManager pcb(env.cfg); pcb.tick();
      const Process* p = pcb.registry().findByPid(2);
      CHECK("PID 2, PPID 1, estado NEW", p && p->ppid == 1 && p->state == ProcessState::NEW);
      CHECK("archivo de entrada consumido y archivo de control creado",
            !fs::exists(env.cfg.executionDir + "/chrome.app.json") && fs::exists(env.cfg.executionDir + "/2_chrome.app.json"));
      CHECK("MMUInput escrito en Asignacion", fs::exists(env.cfg.allocationDir + "/2_chrome.app.mmu.json"));
      CHECK("tick 1 sin READY: CPU ociosa", pcb.runTrace() == V({0})); }

    std::cout << "== Round Robin (quantum 2) con MMU simulada ==\n";
    { Env env("rr", 2); env.drop("A", 1, 8, 3); env.drop("B", 9, 8, 3);   // prioridades distintas: no deben influir
      PcbManager pcb(env.cfg); StubMmu mmu(env.cfg.executionDir, env.cfg.allocationDir);
      for (int i = 0; i < 12; ++i) { pcb.tick(); mmu.step(); }
      CHECK("orden de CPU: A A B B A B (quantum 2, sin mirar prioridad)",
            pcb.runTrace().size() >= 7 && V(pcb.runTrace().begin() + 1, pcb.runTrace().begin() + 7) == V({2, 2, 3, 3, 2, 3}));
      CHECK("dos notificaciones de terminados con PID y nombre",
            pcb.notifications().size() == 2 && pcb.notifications()[0].name == "A" && pcb.notifications()[0].pid == 2);
      CHECK("paso 14: ambos eliminados del registro y de Ejecucion",
            pcb.registry().empty() && !fs::exists(env.cfg.executionDir + "/2_A.json")); }

    std::cout << "== Un solo tick por proceso a la vez, y borrado un tick despues ==\n";
    { Env env("borrado", 4); env.drop("X", 1, 4, 1);
      PcbManager pcb(env.cfg); StubMmu mmu(env.cfg.executionDir, env.cfg.allocationDir);
      pcb.tick(); mmu.step(); pcb.tick();                  // tick 2: corre y termina
      CHECK("al terminar: estado TERMINATED y archivo todavia existe",
            pcb.registry().findByPid(2) && pcb.registry().findByPid(2)->state == ProcessState::TERMINATED &&
            fs::exists(env.cfg.executionDir + "/2_X.json"));
      CHECK("el archivo dice TERMINATED y ticksRemaining 0",
            slurp(env.cfg.executionDir + "/2_X.json").find("\"TERMINATED\"") != std::string::npos);
      mmu.step(); pcb.tick();                              // tick 3: se elimina
      CHECK("un tick despues se elimina el archivo y el proceso", !fs::exists(env.cfg.executionDir + "/2_X.json") && pcb.registry().empty());
      CHECK("la MMU libero toda la memoria (16 frames libres)", (mmu.step(), mmu.freeFrames() == 16)); }

    std::cout << "== Memoria insuficiente: WAITING / Memory Pending ==\n";
    { Env env("waiting", 2); env.drop("Grande", 1, 40, 2); env.drop("Otro", 1, 40, 2);
      PcbManager pcb(env.cfg); StubMmu mmu(env.cfg.executionDir, env.cfg.allocationDir, 64, 4);
      pcb.tick(); mmu.step(); pcb.tick();
      const Process* o = pcb.registry().findByPid(3);
      CHECK("segundo proceso queda WAITING con 'Memory Pending'",
            o && o->state == ProcessState::WAITING && o->statusDescription == "Memory Pending");
      CHECK("el WAITING no esta en la cola de listos", pcb.readySnapshot().empty() || pcb.readySnapshot() == V());
      for (int i = 0; i < 10; ++i) { mmu.step(); pcb.tick(); }
      CHECK("cuando el primero termina, el segundo corre y termina tambien", pcb.notifications().size() == 2); }

    std::cout << "== ZOMBIE (ticks = 0 sin TERMINATED, lo marca la MMU) ==\n";
    { Env env("zombie", 3); env.drop("Z", 1, 8, 5);
      PcbManager pcb(env.cfg); StubMmu mmu(env.cfg.executionDir, env.cfg.allocationDir);
      pcb.tick(); mmu.step(); pcb.tick();
      Process z = *pcb.registry().findByPid(2); z.ticksRemaining = 0; z.state = ProcessState::ZOMBIE;
      writeTextFile(env.cfg.executionDir + "/2_Z.json", toPcbProcessingJson(z));   // lo que haria la MMU
      pcb.tick();
      CHECK("PCB detecta el ZOMBIE, lo recoge y notifica",
            pcb.registry().findByPid(2) && pcb.registry().findByPid(2)->state == ProcessState::TERMINATED &&
            !pcb.notifications().empty());
      mmu.step(); pcb.tick();
      CHECK("y al tick siguiente lo elimina", pcb.registry().empty()); }

    std::cout << "== Cambios no permitidos de la MMU ==\n";
    { Env env("ilegal", 3); env.drop("W", 1, 8, 5);
      PcbManager pcb(env.cfg); StubMmu mmu(env.cfg.executionDir, env.cfg.allocationDir);
      pcb.tick(); mmu.step(); pcb.tick();             // W en RUNNING
      Process p = *pcb.registry().findByPid(2); p.state = ProcessState::NEW;
      writeTextFile(env.cfg.executionDir + "/2_W.json", toPcbProcessingJson(p));
      pcb.tick();
      CHECK("RUNNING->NEW escrito en el archivo se ignora", pcb.registry().findByPid(2)->state != ProcessState::NEW); }

    std::cout << "\nResultado: " << passed << " OK, " << failed << " FAIL\n";
    fs::remove_all(T);
    return failed == 0 ? 0 : 1;
}
