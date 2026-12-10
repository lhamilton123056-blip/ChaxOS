#pragma once

#include <string>
#include <cstddef>
#include "common/ProcessState.h"

struct Process {
    int pid = -1;
    std::string name;
    int totalTime = 0;
    int remainingTime = 0;
    ProcessState state = ProcessState::NEW;
    size_t memoryBytes = 0;
};