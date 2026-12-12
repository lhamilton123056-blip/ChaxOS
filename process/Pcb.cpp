#include "Pcb.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include "PcbFiles.h"

namespace fs = std::filesystem;

namespace {
// Cambios de estado que la MMU tiene permitido hacer en el archivo de Ejecución.
bool mmuMayChange(ProcessState from, ProcessState to) {
    if (from == ProcessState::NEW)     return to == ProcessState::READY || to == ProcessState::WAITING;
    if (from == ProcessState::WAITING) return to == ProcessState::READY || to == ProcessState::ZOMBIE;
    if (from == ProcessState::READY || from == ProcessState::RUNNING) return to == ProcessState::ZOMBIE;
    return false;
}

int clampQuantum(int q) { return q < 1 ? 1 : q; }
}  // namespace

PcbManager::PcbManager(const PcbConfig& config)
    : cfg_(config), sched_(clampQuantum(config.quantum)), tick_(0) {
    cfg_.quantum = clampQuantum(cfg_.quantum);
    std::error_code ec;
    fs::create_directories(cfg_.executionDir, ec);
    fs::create_directories(cfg_.allocationDir, ec);
}

std::string PcbManager::executionPath(const Process& p) const {
    return (fs::path(cfg_.executionDir) / executionFileName(p)).string();
}
std::string PcbManager::allocationPath(const Process& p) const {
    return (fs::path(cfg_.allocationDir) / allocationFileName(p)).string();
}

void PcbManager::say(const std::string& text) {
    if (cfg_.log) *cfg_.log << "[tick " << tick_ << "] " << text << "\n";
}

void PcbManager::notify(const Process& p, const std::string& text) {
    notifications_.push_back({tick_, p.pid, p.name, text});
    say("NOTIFICACION PID " + std::to_string(p.pid) + " (" + p.name + "): " + text);
}

void PcbManager::tick() {
    ++tick_;
    removeTerminated();
    admitNewProcesses();
    syncFromMmu();
    runOneTick();
    flushFiles();
}

// Paso 14: un tick después de detectar TERMINATED se elimina de Ejecución.
// (La memoria ya la libera la MMU en cuanto ve el estado, paso 13.)
void PcbManager::removeTerminated() {
    int pid;
    while (toRemove_.pop(pid)) {
        Process* p = registry_.findByPid(pid);
        if (!p) continue;
        std::error_code ec;
        fs::remove(executionPath(*p), ec);
        say("PID " + std::to_string(pid) + " (" + p->name + ") eliminado de Ejecucion");
        registry_.remove(pid);
    }
}

// Pasos 4 y 5: leer PCBInput.json (status NEW) y mandar MMUInput.json a Asignación.
void PcbManager::admitNewProcesses() {
    std::vector<fs::path> candidates;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(cfg_.executionDir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".json")
            candidates.push_back(entry.path());
    }
    std::sort(candidates.begin(), candidates.end());   // orden determinista

    for (const fs::path& path : candidates) {
        std::string text, err;
        FlatJson json;
        if (!readTextFile(path.string(), text)) continue;
        if (!parseFlatJson(text, json, err)) {
            say("archivo invalido " + path.filename().string() + ": " + err);
            fs::rename(path, path.string() + ".error", ec);   // para no reintentarlo cada tick
            continue;
        }
        if (json.has("pid")) continue;   // ya es un archivo de control del PCB

        ProcessSpec spec;
        if (!parsePcbInput(json, spec, err)) {
            say("PCBInput invalido " + path.filename().string() + ": " + err);
            fs::rename(path, path.string() + ".error", ec);
            continue;
        }
        int pid = registry_.create(spec, kInitPid);
        const Process& p = *registry_.findByPid(pid);
        writeTextFile(executionPath(p), toPcbProcessingJson(p));
        fs::remove(path, ec);
        writeTextFile(allocationPath(p), toMmuInputJson(p));
        say("NEW pid=" + std::to_string(pid) + " ppid=" + std::to_string(p.ppid) + " " + p.name +
            " (" + std::to_string(p.ticksRequired) + " ticks, " + std::to_string(p.requiredMemoryMB) +
            " MB) enviado a la MMU");
    }
}

// Lo que la MMU escribió en Ejecución: READY / WAITING / ZOMBIE y los bloques asignados.
void PcbManager::syncFromMmu() {
    for (int pid : registry_.pids()) {
        Process* p = registry_.findByPid(pid);
        if (!p) continue;
        std::string text, err;
        FlatJson json;
        Process fromFile;
        if (!readTextFile(executionPath(*p), text)) continue;   // aún no existe / ya se borró
        if (!parseFlatJson(text, json, err) || !parsePcbProcessing(json, fromFile, err)) {
            say("no se pudo leer el archivo de PID " + std::to_string(pid) + ": " + err);
            continue;
        }

        p->memoryAssignedBlocks = fromFile.memoryAssignedBlocks;   // la MMU es dueña de este campo

        if (fromFile.state == p->state) {
            if (p->state == ProcessState::WAITING && !fromFile.statusDescription.empty())
                p->statusDescription = fromFile.statusDescription;
            continue;
        }
        if (!mmuMayChange(p->state, fromFile.state)) {
            say("PID " + std::to_string(pid) + ": cambio " + stateToString(p->state) + "->" +
                stateToString(fromFile.state) + " en el archivo no esta permitido; se ignora");
            continue;
        }
        if (registry_.updateState(pid, fromFile.state) != UpdateResult::OK) continue;

        switch (fromFile.state) {
            case ProcessState::READY:
                sched_.admit(pid);
                say("PID " + std::to_string(pid) + " (" + p->name + ") READY: " +
                    std::to_string(p->memoryAssignedBlocks.size()) + " bloques de memoria asignados");
                break;
            case ProcessState::WAITING:
                if (!fromFile.statusDescription.empty()) p->statusDescription = fromFile.statusDescription;
                say("PID " + std::to_string(pid) + " (" + p->name + ") WAITING: " + p->statusDescription);
                break;
            case ProcessState::ZOMBIE:
                // La MMU lo marcó ZOMBIE (ticks == 0 sin estar TERMINATED): se saca de la cola,
                // se recoge (ZOMBIE -> TERMINATED) y se borrará el tick siguiente.
                sched_.remove(pid);
                say("PID " + std::to_string(pid) + " (" + p->name + ") ZOMBIE detectado");
                registry_.updateState(pid, ProcessState::TERMINATED);
                p->quantumRemaining = 0;
                notify(*p, "TERMINATED (recogido desde ZOMBIE)");
                toRemove_.push(pid);
                break;
            default:
                break;
        }
    }
}

// Pasos 8 y 9: Round Robin. La política (quién corre, quantum, cola de listos) vive en cpu/RoundRobin;
// aquí solo se aplica: estados, ticks restantes y notificaciones. La prioridad NO interviene.
void PcbManager::runOneTick() {
    // Si quien tenía la CPU dejó de estar RUNNING (p. ej. la MMU lo marcó ZOMBIE), se libera la CPU.
    if (sched_.running()) {
        const Process* r = registry_.findByPid(sched_.running());
        if (!r || r->state != ProcessState::RUNNING) sched_.releaseCpu();
    }
    RoundRobinScheduler::Dispatch d = sched_.dispatch([this](int pid) {
        const Process* c = registry_.findByPid(pid);
        return c && c->state == ProcessState::READY;    // descarta PIDs viejos
    });
    Process* cur = d.pid ? registry_.findByPid(d.pid) : nullptr;
    if (cur && d.switched) registry_.updateState(cur->pid, ProcessState::RUNNING);

    trace_.push_back(cur ? cur->pid : 0);
    if (!cur) { say("CPU ociosa (no hay procesos READY)"); return; }

    --cur->ticksRemaining;
    const bool finished = cur->ticksRemaining <= 0;
    cur->quantumRemaining = sched_.quantumRemaining() - 1;
    say("RUNNING pid=" + std::to_string(cur->pid) + " " + cur->name + " ticksRemaining=" +
        std::to_string(cur->ticksRemaining < 0 ? 0 : cur->ticksRemaining) + "/" +
        std::to_string(cur->ticksRequired) + " quantumRemaining=" + std::to_string(cur->quantumRemaining));

    switch (sched_.endTick(finished)) {
        case RoundRobinScheduler::TickResult::FINISHED:
            cur->ticksRemaining = 0;
            registry_.updateState(cur->pid, ProcessState::TERMINATED);
            cur->quantumRemaining = 0;
            notify(*cur, "TERMINATED");
            toRemove_.push(cur->pid);       // el archivo se borra en el siguiente tick
            break;
        case RoundRobinScheduler::TickResult::QUANTUM_EXPIRED:
            registry_.updateState(cur->pid, ProcessState::READY);   // se acabó el quantum
            cur->quantumRemaining = 0;
            say("quantum agotado: pid=" + std::to_string(cur->pid) + " vuelve a READY (al final de la cola)");
            break;
        default:
            break;
    }
}

// Paso 10: ticks restantes y estado a Ejecución y Asignación.
// En Asignación solo se actualiza si el archivo todavía existe (la MMU lo borra al leerlo, paso 6).
void PcbManager::flushFiles() {
    for (int pid : registry_.pids()) {
        const Process* p = registry_.findByPid(pid);
        if (!p) continue;
        writeTextFile(executionPath(*p), toPcbProcessingJson(*p));
        std::error_code ec;
        if (fs::exists(allocationPath(*p), ec))
            writeTextFile(allocationPath(*p), toMmuInputJson(*p));
    }
}
