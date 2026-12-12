#include "PcbFiles.h"

bool parsePcbInput(const FlatJson& j, ProcessSpec& out, std::string& error) {
    ProcessSpec s;
    s.priority = 0;
    std::string status;
    // Se aceptan los nombres alternativos de una de las muestras del profe (processName, memoryRequiredMB).
    if ((!j.getString("name", s.name) && !j.getString("processName", s.name)) || s.name.empty()) {
        error = "falta \"name\""; return false;
    }
    if (!j.getInt("requiredMemoryMB", s.requiredMemoryMB) && !j.getInt("memoryRequiredMB", s.requiredMemoryMB)) {
        error = "falta \"requiredMemoryMB\""; return false;
    }
    if (!j.getInt("ticksRequired", s.ticksRequired)) { error = "falta \"ticksRequired\""; return false; }
    if (!j.getString("status", status)) { error = "falta \"status\""; return false; }
    j.getInt("priority", s.priority);   // opcional

    ProcessState st;
    if (!parseState(status, st) || st != ProcessState::NEW) {
        error = "\"status\" debe ser NEW (es \"" + status + "\")";
        return false;
    }
    if (s.ticksRequired <= 0)    { error = "\"ticksRequired\" debe ser mayor que 0"; return false; }
    if (s.requiredMemoryMB < 0)  { error = "\"requiredMemoryMB\" no puede ser negativo"; return false; }
    out = s;
    return true;
}

std::string toPcbProcessingJson(const Process& p) {
    JsonWriter w;
    w.add("pid", p.pid).add("ppid", p.ppid).add("name", p.name).add("priority", p.priority)
     .add("ticksRequired", p.ticksRequired).add("ticksRemaining", p.ticksRemaining)
     .add("requiredMemoryMB", p.requiredMemoryMB)
     .add("memoryAssignedBlocks", p.memoryAssignedBlocks)
     .add("status", stateToString(p.state))
     .add("statusDescription", p.statusDescription)
     .add("quantumRemaining", p.quantumRemaining);
    return w.str();
}

bool parsePcbProcessing(const FlatJson& j, Process& out, std::string& error) {
    Process p;
    p.ppid = kInitPid;
    p.priority = 0;
    p.quantumRemaining = 0;
    std::string status;
    if (!j.getInt("pid", p.pid))                         { error = "falta \"pid\""; return false; }
    if (!j.getString("name", p.name))                    { error = "falta \"name\""; return false; }
    if (!j.getInt("ticksRequired", p.ticksRequired))     { error = "falta \"ticksRequired\""; return false; }
    if (!j.getInt("ticksRemaining", p.ticksRemaining))   { error = "falta \"ticksRemaining\""; return false; }
    if (!j.getInt("requiredMemoryMB", p.requiredMemoryMB)) { error = "falta \"requiredMemoryMB\""; return false; }
    if (!j.getString("status", status))                  { error = "falta \"status\""; return false; }
    if (!parseState(status, p.state))                    { error = "status desconocido: \"" + status + "\""; return false; }
    j.getInt("ppid", p.ppid);
    j.getInt("priority", p.priority);
    j.getInt("quantumRemaining", p.quantumRemaining);
    j.getArray("memoryAssignedBlocks", p.memoryAssignedBlocks);
    if (!j.getString("statusDescription", p.statusDescription))
        p.statusDescription = defaultDescription(p.state);
    out = p;
    return true;
}

std::string toMmuInputJson(const Process& p) {
    JsonWriter w;
    w.add("pid", p.pid).add("ppid", p.ppid).add("name", p.name).add("priority", p.priority)
     .add("ticksRemaining", p.ticksRemaining).add("requiredMemoryMB", p.requiredMemoryMB)
     .add("status", stateToString(p.state));
    return w.str();
}

std::string executionFileName(const Process& p)  { return std::to_string(p.pid) + "_" + p.name + ".json"; }
std::string allocationFileName(const Process& p) { return std::to_string(p.pid) + "_" + p.name + ".mmu.json"; }
