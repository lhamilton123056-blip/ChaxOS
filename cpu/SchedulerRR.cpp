#include "cpu/SchedulerRR.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace {
const char* stateName(ProcessState s) {
    switch (s) {
        case ProcessState::NEW:      return "NEW";
        case ProcessState::READY:    return "READY";
        case ProcessState::RUNNING:  return "RUNNING";
        case ProcessState::BLOCKED:  return "BLOCKED";
        case ProcessState::FINISHED: return "FINISHED";
    }
    return "?";
}
}  // namespace

SchedulerRR::SchedulerRR(int quantum) {
    if (quantum <= 0) throw std::invalid_argument("quantum debe ser mayor que 0");
    quantum_ = quantum;
}

void SchedulerRR::setQuantum(int quantum) {
    if (quantum <= 0) throw std::invalid_argument("quantum debe ser mayor que 0");
    quantum_ = quantum;
}

int SchedulerRR::getQuantum() const { return quantum_; }
int SchedulerRR::currentTick() const { return tick_; }
bool SchedulerRR::hasReady() const { return !ready_.empty(); }
int SchedulerRR::readyCount() const { return static_cast<int>(ready_.size()); }
void SchedulerRR::setStateChangeCallback(StateChangeCallback cb) { onStateChange_ = std::move(cb); }
const SliceEvent& SchedulerRR::lastEvent() const { return last_; }
const std::vector<Process*>& SchedulerRR::finishedProcesses() const { return finished_; }

const SchedulerStats* SchedulerRR::statsOf(int pid) const {
    auto it = stats_.find(pid);
    return it == stats_.end() ? nullptr : &it->second;
}

bool SchedulerRR::isQueued(int pid) const {
    return std::any_of(ready_.begin(), ready_.end(),
                       [pid](const Process* p) { return p->pid == pid; });
}

void SchedulerRR::changeState(Process& p, ProcessState newState) {
    ProcessState old = p.state;
    p.state = newState;
    if (onStateChange_ && old != newState) onStateChange_(p, old, newState);
}

bool SchedulerRR::addReady(Process* p) {
    if (p == nullptr) return false;
    if (p->remainingTime <= 0) return false;      // nada que ejecutar
    if (isQueued(p->pid)) return false;           // no duplicar procesos en la cola

    changeState(*p, ProcessState::READY);
    ready_.push_back(p);

    SchedulerStats& st = stats_[p->pid];
    st.arrivalTick = tick_;
    return true;
}

Process* SchedulerRR::runNextSlice() {
    if (ready_.empty()) return nullptr;           // cola vacía: no falla

    Process* p = ready_.front();
    ready_.pop_front();
    changeState(*p, ProcessState::RUNNING);

    const int run = std::min(quantum_, p->remainingTime);
    last_.pid = p->pid;
    last_.startTick = tick_;

    p->remainingTime -= run;
    tick_ += run;

    // Los que siguen en la cola esperaron mientras este corría
    for (Process* other : ready_) stats_[other->pid].waitingTime += run;
    stats_[p->pid].executionTime += run;

    last_.endTick = tick_;
    last_.executed = run;
    last_.remainingAfter = p->remainingTime;

    if (p->remainingTime == 0) {
        changeState(*p, ProcessState::FINISHED);  // no se reinserta
        stats_[p->pid].finishTick = tick_;
        finished_.push_back(p);
        last_.finished = true;
    } else {
        changeState(*p, ProcessState::READY);     // vuelve al final de la cola
        ready_.push_back(p);
        last_.finished = false;
    }
    return p;
}

// ------------------------- presentación -------------------------

void SchedulerRR::printReadyQueue(std::ostream& out) const {
    out << "Cola READY (" << ready_.size() << "): ";
    if (ready_.empty()) {
        out << "[vacia]\n";
        return;
    }
    for (size_t i = 0; i < ready_.size(); ++i) {
        out << (i ? " -> " : "") << "P" << ready_[i]->pid
            << "(resta " << ready_[i]->remainingTime << ")";
    }
    out << "\n";
}

void SchedulerRR::printLastEvent(std::ostream& out) const {
    if (last_.pid < 0) {
        out << "Aun no hay turnos ejecutados.\n";
        return;
    }
    out << "[t=" << last_.startTick << "-" << last_.endTick << "] CPU: P" << last_.pid
        << " ejecuto " << last_.executed << " (quantum " << quantum_ << "), resta "
        << last_.remainingAfter << " -> "
        << (last_.finished ? stateName(ProcessState::FINISHED) : stateName(ProcessState::READY))
        << "\n";
}

void SchedulerRR::printFinished(std::ostream& out) const {
    out << "Terminados (" << finished_.size() << "):";
    if (finished_.empty()) {
        out << " ninguno\n";
        return;
    }
    out << "\n";
    for (const Process* p : finished_) {
        const SchedulerStats* st = statsOf(p->pid);
        out << "  P" << p->pid << ": termino en t=" << st->finishTick
            << ", espera=" << st->waitingTime
            << ", ejecucion=" << st->executionTime << "\n";
    }
}

void SchedulerRR::printStatus(std::ostream& out) const {
    out << "Quantum=" << quantum_ << "  Reloj=" << tick_ << "\n";
    printReadyQueue(out);
}

void SchedulerRR::printReadyQueue() const { printReadyQueue(std::cout); }
void SchedulerRR::printStatus() const { printStatus(std::cout); }
