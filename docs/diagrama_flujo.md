# Diagrama de flujo

El diagrama del flujo completo (carpetas, módulos y los 14 pasos) está en [flujo_general.md](flujo_general.md).

Ciclo de vida de un proceso (estados de `common/Process.h`):

```mermaid
stateDiagram-v2
    [*] --> NEW: PCB lee PCBInput.json
    NEW --> READY: MMU asigna memoria
    NEW --> WAITING: sin memoria (Memory Pending)
    WAITING --> READY: la MMU encuentra marcos libres
    READY --> RUNNING: Round Robin lo elige
    RUNNING --> READY: se acaba el quantum
    RUNNING --> TERMINATED: ticksRemaining = 0
    READY --> ZOMBIE: MMU (ticks = 0 sin TERMINATED)
    RUNNING --> ZOMBIE: MMU
    WAITING --> ZOMBIE: MMU
    ZOMBIE --> TERMINATED: PCB lo recoge
    TERMINATED --> [*]: PCB borra el archivo un tick despues
```
