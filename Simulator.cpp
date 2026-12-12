#include "Simulator.h"

#include <filesystem>
#include <iostream>
#include "FileSystem.h"
#include "Mmu.h"

namespace fs = std::filesystem;

SimResult runSimulation(const SimConfig& cfg, std::ostream* log) {
    SimResult res;
    if (cfg.quantum < 1)                       { res.error = "quantum debe ser >= 1"; return res; }
    if (cfg.frameMB < 1 || cfg.ramMB < cfg.frameMB) { res.error = "se requiere frameMB >= 1 y ramMB >= frameMB"; return res; }
    if (cfg.blockMB < 1 || cfg.diskMB < cfg.blockMB) { res.error = "se requiere blockMB >= 1 y diskMB >= blockMB"; return res; }
    if (cfg.maxTicks < 1)                      { res.error = "maxTicks debe ser >= 1"; return res; }
    if (cfg.root.empty())                      { res.error = "root no puede estar vacio"; return res; }

    const fs::path root(cfg.root);
    const std::string storage = (root / "Almacenamiento").string();
    const std::string exec    = (root / "Ejecucion").string();
    const std::string alloc   = (root / "Asignacion").string();
    const std::string csv     = cfg.csv.empty() ? (root / "Archivos" / "DatosEntrada.csv").string() : cfg.csv;

    // Las tres carpetas generadas empiezan limpias en cada corrida; "Archivos" no se toca.
    std::error_code ec;
    for (const std::string& d : {storage, exec, alloc}) { fs::remove_all(d, ec); fs::create_directories(d, ec); }

    FsConfig fc;
    fc.csvPath = csv; fc.storageDir = storage; fc.executionDir = exec;
    fc.diskMB = cfg.diskMB; fc.blockMB = cfg.blockMB; fc.log = log;
    FileSystem fsys(fc);

    PcbConfig pc;
    pc.executionDir = exec; pc.allocationDir = alloc; pc.quantum = cfg.quantum; pc.log = log;
    PcbManager pcb(pc);

    MmuConfig mc;
    mc.executionDir = exec; mc.allocationDir = alloc; mc.ramMB = cfg.ramMB; mc.frameMB = cfg.frameMB; mc.log = log;
    Mmu mmu(mc);
    res.totalFrames = mmu.totalFrames();

    // Pasos 1-2: el Sistema de Archivos lee el CSV y guarda los inodos en Almacenamiento
    if (!fsys.installFromCsv()) { res.fsErrors = fsys.errors(); res.error = fsys.errors().empty() ? "CSV invalido" : fsys.errors().back(); return res; }
    res.fsErrors = fsys.errors();
    res.installed = static_cast<int>(fsys.apps().size());

    // Cada tick: paso 3 (FS) -> pasos 4,5,8,9,10,14 (PCB) -> pasos 6,7,11,12,13 (MMU)
    bool finished = false;
    for (int guard = 0; guard < cfg.maxTicks; ++guard) {
        fsys.release(pcb.currentTick());
        pcb.tick();
        mmu.step();
        res.ticks = pcb.currentTick();
        if (fsys.allReleased() && pcb.registry().empty()) { finished = true; break; }

        // Sin salida posible: todo lo que queda espera memoria y no hay nadie que la libere
        if (fsys.allReleased() && !pcb.registry().empty() && pcb.runningPid() == 0 && pcb.readySnapshot().empty()) {
            bool allWaiting = true;
            pcb.registry().traverse([&](const Process& p) { if (p.state != ProcessState::WAITING) allWaiting = false; });
            if (allWaiting && mmu.freeFrames() == mmu.totalFrames()) { res.stalled = true; break; }
        }
    }
    res.maxTicksReached = !finished && !res.stalled;
    res.trace = pcb.runTrace();
    res.notifications = pcb.notifications();
    res.freeFramesAtEnd = mmu.freeFrames();
    res.ok = finished;
    return res;
}
