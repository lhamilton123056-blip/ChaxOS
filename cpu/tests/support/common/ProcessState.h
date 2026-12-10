#pragma once

// Contrato provisional para probar Equipo 1 de forma aislada.
// En la integración se utilizará common/ProcessState.h del Equipo 3.

enum class ProcessState {
    NEW,
    READY,
    RUNNING,
    BLOCKED,
    FINISHED
};
