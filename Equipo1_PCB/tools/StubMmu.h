// StubMmu.h - SIMULACIÓN mínima de la MMU, solo para probar el PCB. NO es parte de este equipo.
// Sigue los pasos 6, 7, 11, 12 y 13 del flujo: lee Asignación, asigna frames (paginación) o deja
// el proceso en WAITING ("Memory Pending"), marca ZOMBIE si ticks == 0 sin TERMINATED y libera
// la memoria en cuanto ve TERMINATED/ZOMBIE.
#ifndef STUBMMU_H
#define STUBMMU_H

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include "PcbFiles.h"

class StubMmu {
public:
    StubMmu(const std::string& executionDir, const std::string& allocationDir,
            int totalMB = 64, int frameMB = 4, std::ostream* log = nullptr)
        : exec_(executionDir), alloc_(allocationDir), frameMB_(frameMB), owner_(totalMB / frameMB, 0), log_(log) {}

    int freeFrames() const { return static_cast<int>(std::count(owner_.begin(), owner_.end(), 0)); }

    // Se llama una vez por tick, después de PcbManager::tick().
    void step() {
        // pasos 11 y 13: liberar memoria de terminados y marcar zombies
        for (auto& [pid, path] : execFiles()) {
            Process p;
            if (!load(path, p)) continue;
            if (p.state == ProcessState::TERMINATED || p.state == ProcessState::ZOMBIE) {
                release(pid);
            } else if (p.ticksRemaining == 0 && p.state != ProcessState::NEW) {
                p.state = ProcessState::ZOMBIE;
                p.statusDescription = "";
                save(path, p);
                release(pid);
                say("PID " + std::to_string(pid) + " ZOMBIE (ticks = 0 sin TERMINATED)");
            }
        }
        // paso 6: leer Asignación, asignar o dejar en espera, y borrar el archivo de Asignación
        std::vector<std::filesystem::path> reqs;
        std::error_code ec;
        for (const auto& e : std::filesystem::directory_iterator(alloc_, ec))
            if (e.is_regular_file() && e.path().extension() == ".json") reqs.push_back(e.path());
        std::sort(reqs.begin(), reqs.end());
        auto files = execFiles();
        for (const auto& rp : reqs) {
            std::string text, err;
            FlatJson j;
            int pid = 0;
            if (!readTextFile(rp.string(), text) || !parseFlatJson(text, j, err) || !j.getInt("pid", pid)) continue;
            auto it = files.find(pid);
            std::filesystem::remove(rp, ec);
            if (it == files.end()) continue;
            Process p;
            if (!load(it->second, p) || p.state != ProcessState::NEW) continue;
            tryAssign(it->second, p);
        }
        // paso 12: reintentar los que están esperando memoria
        for (auto& [pid, path] : execFiles()) {
            Process p;
            if (load(path, p) && p.state == ProcessState::WAITING) tryAssign(path, p);
        }
    }

private:
    std::map<int, std::string> execFiles() const {
        std::map<int, std::string> m;
        std::error_code ec;
        for (const auto& e : std::filesystem::directory_iterator(exec_, ec)) {
            if (!e.is_regular_file() || e.path().extension() != ".json") continue;
            std::string text, err; FlatJson j; int pid;
            if (readTextFile(e.path().string(), text) && parseFlatJson(text, j, err) && j.getInt("pid", pid))
                m[pid] = e.path().string();
        }
        return m;
    }
    static bool load(const std::string& path, Process& p) {
        std::string text, err; FlatJson j;
        return readTextFile(path, text) && parseFlatJson(text, j, err) && parsePcbProcessing(j, p, err);
    }
    static void save(const std::string& path, const Process& p) { writeTextFile(path, toPcbProcessingJson(p)); }

    void tryAssign(const std::string& path, Process& p) {
        int need = (p.requiredMemoryMB + frameMB_ - 1) / frameMB_;
        if (need > freeFrames()) {
            if (p.state != ProcessState::WAITING) say("PID " + std::to_string(p.pid) + " " + p.name + " WAITING (Memory Pending)");
            p.state = ProcessState::WAITING;
            p.statusDescription = "Memory Pending";
            save(path, p);
            return;
        }
        p.memoryAssignedBlocks.clear();
        for (std::size_t f = 0; f < owner_.size() && static_cast<int>(p.memoryAssignedBlocks.size()) < need; ++f)
            if (owner_[f] == 0) { owner_[f] = p.pid; p.memoryAssignedBlocks.push_back(static_cast<int>(f)); }
        p.state = ProcessState::READY;
        p.statusDescription = "";
        save(path, p);
        say("PID " + std::to_string(p.pid) + " " + p.name + " READY con " + std::to_string(need) + " frames");
    }
    void release(int pid) {
        for (int& o : owner_) if (o == pid) o = 0;
    }
    void say(const std::string& t) { if (log_) *log_ << "    [MMU simulada] " << t << "\n"; }

    std::string exec_, alloc_;
    int frameMB_;
    std::vector<int> owner_;
    std::ostream* log_;
};

#endif
