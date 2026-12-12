#include "Mmu.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <stdexcept>
#include <vector>
#include "PcbFiles.h"

namespace fs = std::filesystem;

namespace {
const std::size_t kBytesPerMB = 1024u * 1024u;

MemoryConfig makeMemoryConfig(const MmuConfig& c) {
    if (c.frameMB < 1 || c.ramMB < c.frameMB)
        throw std::invalid_argument("MMU: se requiere frameMB >= 1 y ramMB >= frameMB");
    MemoryConfig m;
    m.ramBytes = static_cast<std::size_t>(c.ramMB) * kBytesPerMB;
    m.pageSize = static_cast<std::size_t>(c.frameMB) * kBytesPerMB;
    m.swapCapacity = 0;               // el flujo del profe usa WAITING, no swapping
    return m;
}

// Archivos de control del PCB en Ejecución (PID -> ruta). Los PCBInput.json (sin "pid") se ignoran.
std::map<int, std::string> executionFiles(const std::string& dir) {
    std::map<int, std::string> m;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (!e.is_regular_file() || e.path().extension() != ".json") continue;
        std::string text, err;
        FlatJson j;
        int pid;
        if (readTextFile(e.path().string(), text) && parseFlatJson(text, j, err) && j.getInt("pid", pid))
            m[pid] = e.path().string();
    }
    return m;
}

bool load(const std::string& path, Process& p) {
    std::string text, err;
    FlatJson j;
    return readTextFile(path, text) && parseFlatJson(text, j, err) && parsePcbProcessing(j, p, err);
}

void save(const std::string& path, const Process& p) { writeTextFile(path, toPcbProcessingJson(p)); }
}  // namespace

Mmu::Mmu(const MmuConfig& config) : cfg_(config), memory_(makeMemoryConfig(config)) {
    memory_.setOutput(cfg_.log);
    std::error_code ec;
    fs::create_directories(cfg_.executionDir, ec);
    fs::create_directories(cfg_.allocationDir, ec);
}

void Mmu::say(const std::string& text) {
    if (cfg_.log) *cfg_.log << "    [MMU] " << text << "\n";
}

void Mmu::release(int pid) {
    if (!memory_.framesOf(pid).empty()) memory_.liberarProceso(pid);
}

void Mmu::step() {
    releaseFinished();          // pasos 11 y 13
    readAllocationRequests();   // pasos 6 y 7
    retryWaiting();             // paso 12
}

// Pasos 11 y 13
void Mmu::releaseFinished() {
    for (const auto& [pid, path] : executionFiles(cfg_.executionDir)) {
        Process p;
        if (!load(path, p)) continue;
        if (p.state == ProcessState::TERMINATED || p.state == ProcessState::ZOMBIE) {
            release(pid);                                   // paso 13: libera de inmediato
        } else if (p.ticksRemaining == 0 && p.state != ProcessState::NEW) {
            p.state = ProcessState::ZOMBIE;                 // paso 11: ticks = 0 sin TERMINATED
            p.statusDescription = "";
            save(path, p);
            std::error_code ec;
            fs::remove(fs::path(cfg_.allocationDir) / allocationFileName(p), ec);   // libera Asignación
            release(pid);
            say("PID " + std::to_string(pid) + " " + p.name + " ZOMBIE (ticks = 0 sin TERMINATED)");
        }
    }
}

// Paso 6 (leer Asignación, asignar, borrar el archivo) y paso 7 (escribir el estado en Ejecución)
void Mmu::readAllocationRequests() {
    std::vector<fs::path> requests;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(cfg_.allocationDir, ec))
        if (e.is_regular_file() && e.path().extension() == ".json") requests.push_back(e.path());
    std::sort(requests.begin(), requests.end());

    const std::map<int, std::string> files = executionFiles(cfg_.executionDir);
    for (const fs::path& rp : requests) {
        std::string text, err;
        FlatJson j;
        int pid = 0;
        if (!readTextFile(rp.string(), text) || !parseFlatJson(text, j, err) || !j.getInt("pid", pid)) {
            say("archivo de Asignacion ilegible: " + rp.filename().string() + " (se aparta como .error)");
            fs::rename(rp, rp.string() + ".error", ec);
            continue;
        }
        fs::remove(rp, ec);                                 // paso 6: la MMU borra el archivo de Asignación
        auto it = files.find(pid);
        if (it == files.end()) { say("PID " + std::to_string(pid) + " ya no existe en Ejecucion"); continue; }
        Process p;
        if (!load(it->second, p) || p.state != ProcessState::NEW) continue;
        tryAssign(it->second, p);
    }
}

// Paso 12
void Mmu::retryWaiting() {
    for (const auto& [pid, path] : executionFiles(cfg_.executionDir)) {
        Process p;
        if (load(path, p) && p.state == ProcessState::WAITING) tryAssign(path, p);
    }
}

// First Fit sobre marcos libres. Sin marcos suficientes -> WAITING ("Memory Pending").
bool Mmu::tryAssign(const std::string& path, Process& p) {
    const std::size_t need = memory_.calcularPaginas(static_cast<std::size_t>(p.requiredMemoryMB) * kBytesPerMB);
    const bool fits = need <= memory_.freeFrames();

    if (fits && (need == 0 || memory_.allocateProcess(p.pid, static_cast<std::size_t>(p.requiredMemoryMB) * kBytesPerMB))) {
        p.memoryAssignedBlocks = memory_.framesOf(p.pid);
        p.state = ProcessState::READY;                      // paso 7
        p.statusDescription = "";
        save(path, p);
        say("PID " + std::to_string(p.pid) + " " + p.name + " READY con " + std::to_string(need) + " marcos");
        return true;
    }
    if (p.state != ProcessState::WAITING)
        say("PID " + std::to_string(p.pid) + " " + p.name + " WAITING (Memory Pending): necesita " +
            std::to_string(need) + " marcos y hay " + std::to_string(memory_.freeFrames()) + " libres");
    p.state = ProcessState::WAITING;
    p.statusDescription = need > memory_.totalFrames()
        ? "Memory Pending (necesita mas marcos que la RAM total)" : "Memory Pending";
    p.memoryAssignedBlocks.clear();
    save(path, p);
    return false;
}
