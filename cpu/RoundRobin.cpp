#include "RoundRobin.h"
#include <stdexcept>

RoundRobinScheduler::RoundRobinScheduler(int quantum)
    : quantum_(quantum), running_(0), quantumLeft_(0) {
    if (quantum < 1) throw std::invalid_argument("quantum debe ser >= 1");
}

bool RoundRobinScheduler::admit(int pid) {
    if (pid <= 0 || pid == running_ || ready_.contains(pid)) return false;
    ready_.push(pid);
    return true;
}

bool RoundRobinScheduler::remove(int pid) {
    if (pid == running_ && pid != 0) {
        releaseCpu();
        return true;
    }
    return ready_.remove(pid);
}

void RoundRobinScheduler::releaseCpu() {
    running_ = 0;
    quantumLeft_ = 0;
}

RoundRobinScheduler::Dispatch RoundRobinScheduler::dispatch(const std::function<bool(int)>& isReady) {
    Dispatch d;
    if (running_ != 0) {                 // conserva la CPU hasta agotar su quantum
        d.pid = running_;
        return d;
    }
    int pid;
    while (ready_.pop(pid)) {
        if (isReady(pid)) {
            running_ = pid;
            quantumLeft_ = quantum_;
            d.pid = pid;
            d.switched = true;
            return d;
        }
        // PID viejo (ya no está READY): se descarta
    }
    return d;                            // CPU ociosa
}

RoundRobinScheduler::TickResult RoundRobinScheduler::endTick(bool finished) {
    if (running_ == 0) return TickResult::IDLE;
    --quantumLeft_;
    if (finished) {
        releaseCpu();
        return TickResult::FINISHED;
    }
    if (quantumLeft_ <= 0) {
        ready_.push(running_);           // al final de la cola
        releaseCpu();
        return TickResult::QUANTUM_EXPIRED;
    }
    return TickResult::CONTINUE;
}
