#include "ProcessRegistry.h"
#include <iostream>

int ProcessRegistry::create(const ProcessSpec& spec, int ppid) {
    Process p;
    p.pid = nextPid_++;
    p.ppid = ppid;
    p.name = spec.name;
    p.priority = spec.priority;
    p.ticksRequired = spec.ticksRequired;
    p.ticksRemaining = spec.ticksRequired;
    p.requiredMemoryMB = spec.requiredMemoryMB;
    p.state = ProcessState::NEW;
    p.statusDescription = defaultDescription(ProcessState::NEW);
    p.quantumRemaining = 0;
    list_.pushBack(p);  // no puede fallar: el PID es nuevo
    return p.pid;
}

UpdateResult ProcessRegistry::updateState(int pid, ProcessState newState) {
    Process* p = list_.findByPid(pid);
    if (!p) return UpdateResult::NOT_FOUND;
    if (!isValidTransition(p->state, newState)) return UpdateResult::INVALID_TRANSITION;
    p->state = newState;
    p->statusDescription = defaultDescription(newState);
    return UpdateResult::OK;
}

bool ProcessRegistry::setTicksRemaining(int pid, int remaining) {
    Process* p = list_.findByPid(pid);
    if (!p) return false;
    p->ticksRemaining = remaining < 0 ? 0 : remaining;
    return true;
}

bool ProcessRegistry::setAssignedBlocks(int pid, const std::vector<int>& blocks) {
    Process* p = list_.findByPid(pid);
    if (!p) return false;
    p->memoryAssignedBlocks = blocks;
    return true;
}

std::vector<int> ProcessRegistry::pids() const {
    std::vector<int> v;
    list_.traverse([&v](const Process& p) { v.push_back(p.pid); });
    return v;
}

void ProcessRegistry::print(std::ostream& os) const {
    os << "PID  PPID  NOMBRE        TICKS(rest/req)  MEM(MB)  ESTADO\n";
    list_.traverse([&os](const Process& p) {
        os << p.pid << "    " << p.ppid << "     " << p.name << "    "
           << p.ticksRemaining << "/" << p.ticksRequired << "    "
           << p.requiredMemoryMB << "    " << stateToString(p.state);
        if (!p.statusDescription.empty()) os << " (" << p.statusDescription << ")";
        os << "\n";
    });
}
