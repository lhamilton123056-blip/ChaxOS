#pragma once

#include <string>

enum class ProcessState {
    NEW,
    READY,
    RUNNING,
    BLOCKED,
    FINISHED
};

inline std::string processStateToString(ProcessState state) {
    switch (state) {
        case ProcessState::NEW:      return "NEW";
        case ProcessState::READY:    return "READY";
        case ProcessState::RUNNING:  return "RUNNING";
        case ProcessState::BLOCKED:  return "BLOCKED";
        case ProcessState::FINISHED: return "FINISHED";
        default:                     return "UNKNOWN";
    }
}