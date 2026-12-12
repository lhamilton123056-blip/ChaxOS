# Flujo general del proyecto

Resumen del *Flujo General de Proyecto* del profesor y el módulo que hace cada paso. El orden dentro de cada tick lo fija `Simulator.cpp`:

```
Sistema de Archivos.release(tick)  ->  PcbManager.tick()  ->  Mmu.step()
```

```mermaid
flowchart LR
    CSV[Archivos/DatosEntrada.csv] -->|1. se deja a mano| FS[Sistema de Archivos]
    FS -->|2. inodos| ALM[(Almacenamiento)]
    FS -->|3. PCBInput.json, status NEW| EJE[(Ejecucion)]
    EJE -->|4. lee NEW| PCB[PCB + Round Robin]
    PCB -->|5. MMUInput.json| ASI[(Asignacion)]
    ASI -->|6. lee y borra| MMU[MMU]
    MMU -->|7. READY o WAITING + bloques| EJE
    PCB -->|8-10. RUNNING, ticks, estado| EJE
    MMU -->|11-13. ZOMBIE, libera memoria| EJE
    PCB -->|14. borra TERMINATED un tick despues| EJE
```

| Paso | Qué pasa | Módulo | Código |
| --- | --- | --- | --- |
| 1 | El CSV se deja en `Archivos/` (procesos, prioridad, ticks, memoria, disco) | usuario | — |
| 2 | Se crean las carpetas de cada app y su inodo en `Almacenamiento/` | Sistema de Archivos | `FileSystem::installFromCsv` |
| 3 | Al llegar su `CreateTick`, se deja el programa en `Ejecucion/` con status `NEW`. Los archivos de `Almacenamiento/` permanecen hasta que se eliminen | Sistema de Archivos | `FileSystem::release` |
| 4 | El PCB lee los procesos `NEW` de `Ejecucion/` y les asigna PID (desde 2) y PPID (1) | PCB | `PcbManager::admitNewProcesses` |
| 5 | El PCB escribe en `Asignacion/` lo que la MMU necesita (PID, status, memoria) | PCB | ídem |
| 6 | La MMU lee `Asignacion/` e intenta asignar memoria. Sin memoria suficiente: `WAITING` con descripción "Memory Pending". Luego borra el archivo de `Asignacion/` | MMU | `Mmu::readAllocationRequests` |
| 7 | La MMU escribe en `Ejecucion/` el estado `READY` (y los bloques asignados) | MMU | `Mmu::tryAssign` |
| 8 | El PCB pasa **un** proceso `READY` a `RUNNING` y ejecuta un tick | PCB + Round Robin | `PcbManager::runOneTick`, `RoundRobinScheduler` |
| 9 | Si hay terminados, notifica PID y nombre; el archivo se elimina en el tick siguiente | PCB | `PcbManager::notify` |
| 10 | Cada tick descuenta ticks y escribe estado y ticks restantes en `Ejecucion/` (y en `Asignacion/` si el archivo aún existe) | PCB | `PcbManager::flushFiles` |
| 11 | La MMU revisa los ticks: si es 0 y el proceso no es `TERMINATED`, lo marca `ZOMBIE` y libera sus recursos | MMU | `Mmu::releaseFinished` |
| 12 | La MMU reintenta asignar a los procesos que esperan memoria | MMU | `Mmu::retryWaiting` |
| 13 | La MMU libera la memoria de inmediato cuando el estado es `TERMINATED` | MMU | `Mmu::releaseFinished` |
| 14 | El PCB elimina el proceso de `Ejecucion/` un tick después de detectar `TERMINATED` | PCB | `PcbManager::removeTerminated` |

## Interpretaciones que hay que confirmar con el profe

El PDF no dice todo. Estas decisiones están implementadas así:

- **`WAITING` se escribe `"WAITING_MEMORY"`** en el campo `status` (como en el `PCBProcessing.json` de muestra), con `"statusDescription": "Memory Pending"` (como pide el PDF). Al leer se acepta también `"WAITING"`.
- **ZOMBIE:** cuando la MMU lo marca, el PCB lo recoge (pasa a `TERMINATED`), notifica y lo borra un tick después. El PDF no dice quién lo recoge.
- **Quantum:** el CSV no lo trae; es un parámetro de la simulación (por defecto 3).
- **`CreateTick`:** un proceso con `CreateTick = n` se deja en `Ejecucion/` antes del tick `n + 1` del PCB.
- **Procesos que nunca caben** (piden más memoria que toda la RAM): quedan en `WAITING`; el simulador lo detecta, avisa y termina con código de salida 2 en vez de colgarse.
- **Cuando hay varios `WAITING`**, la MMU reintenta primero al de menor PID (orden de llegada).
