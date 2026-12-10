#pragma once

#include <string>
#include "common/ProcessState.h"

// Estructura mínima requerida por SchedulerRR.
// No reemplaza el contrato común definitivo del Equipo 3.
struct Process {
    int pid = -1;
    std::string name;
    int totalTime = 0;
    int remainingTime = 0;
    ProcessState state = ProcessState::NEW;
    int memoryBytes = 0;
};
