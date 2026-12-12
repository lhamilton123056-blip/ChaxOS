# Subequipo PCB — procesos, estados, lista enlazada y Round Robin

Integrantes: Angel Ugalde Moralez, Christopher Vazquez Posada, Edgar Rodrigo Cruz Vega.

## Estructura

```
process/LinkedList.h/.cpp       Lista enlazada propia de Process
process/ProcessRegistry.*       Registro central (dueño de los Process): PID/PPID, estados, bloques
process/Pcb.*                   Motor PCB: tick() = pasos del PCB del flujo general
process/tests/                  test_lista (50) y test_pcb (29)
process/tests/stubs/            SIMULACIONES de Sistema de Archivos y MMU, solo para probar el PCB aislado
common/Process.h                Contrato común: estados, Process, ProcessSpec, reglas de transición
common/MiniJson.*               Lector/escritor de JSON plano (sin librerías externas), escritura atómica
common/PcbFiles.*               Formatos del profe: PCBInput / PCBProcessing / MMUInput
common/PidQueue.*               Cola FIFO de PIDs (lista enlazada) que usa Round Robin
cpu/RoundRobin.*                Política Round Robin que usa el PCB (ver cpu/README.md)
data/muestras_profe/            JSON de muestra del profe, usados por las pruebas
```

> **Cambio de ubicación (versión 1.0):** antes todo esto estaba en `Equipo1_PCB/`. Se movió a `process/` y `common/` para que existan un solo `Process` y un solo juego de utilidades JSON para todo el proyecto. Los archivos conservan su contenido; el único cambio de lógica es que `Pcb.cpp` ahora delega la cola de listos y el quantum en `cpu/RoundRobin` (las 79 pruebas originales pasan sin cambios), y `PcbFiles.cpp` acepta `processName` / `memoryRequiredMB` (nombres de una muestra del profe).

## Compilar y ejecutar (desde la raíz del repo, g++ con C++17)

```
make test_lista test_pcb && ./test_lista && ./test_pcb     # las 79 pruebas del PCB
make && ./chaxos                                           # simulación completa con MMU y Sistema de Archivos reales
```

## Qué hace el PCB (flujo general del profe)

Cada `PcbManager::tick()`:

| Paso | Qué hace |
|---|---|
| 14 | Borra de Ejecución los TERMINATED detectados **el tick anterior** |
| 4–5 | Lee `PCBInput.json` nuevos (status NEW) de Ejecución, asigna **PID** (desde 2) y **PPID** (1), crea su `PCBProcessing.json` y escribe el `MMUInput.json` en Asignación |
| 6,7,11,12 (MMU) | Lee lo que la MMU dejó en Ejecución: READY, WAITING ("Memory Pending"), ZOMBIE y `memoryAssignedBlocks` |
| 8 | Round Robin: pasa **un** proceso READY a RUNNING y ejecuta 1 tick. Conserva la CPU hasta agotar el quantum |
| 9 | ticksRemaining = 0 → TERMINATED y **notificación** (PID y nombre); fin de quantum → READY al final de la cola |
| 10 | Escribe ticks restantes y estado en Ejecución (y en Asignación si el archivo aún existe) |

Archivos por proceso: `Ejecucion/<pid>_<nombre>.json` y `Asignacion/<pid>_<nombre>.mmu.json`.
Round Robin **ignora `priority`**: se conserva y se pasa a la MMU tal cual, pero no planifica. La política (cola de listos, quantum, quién corre) está en `cpu/RoundRobin`; el PCB solo aplica el resultado: estados, ticks y notificaciones.

## Estados (Process.h)

`NEW → READY | WAITING`, `WAITING → READY`, `READY → RUNNING`, `RUNNING → READY | TERMINATED`,
`READY/RUNNING/WAITING → ZOMBIE`, `ZOMBIE → TERMINATED`. TERMINATED es terminal.
Cambios respecto a la versión anterior: se quitan `BLOCKED` y `FINISHED` (no existen en el flujo del profe) y se agregan `WAITING`, `ZOMBIE` y `TERMINATED`.
`memoryBytes`/`totalTime` pasan a `requiredMemoryMB`/`ticksRequired` (+ `ticksRemaining`), y se agregan `ppid`, `priority`, `memoryAssignedBlocks`, `statusDescription` y `quantumRemaining`.

## Decisiones y puntos a confirmar con los otros equipos

- **WAITING se escribe `"WAITING_MEMORY"`** (como en el PCBProcessing de muestra) con `"statusDescription": "Memory Pending"` (como pide el PDF). Al leer se acepta también `"WAITING"`. La MMU debe usar el mismo texto.
- **ZOMBIE:** cuando la MMU marca ZOMBIE, el PCB lo recoge (→ TERMINATED), notifica y lo borra al tick siguiente. Es nuestra interpretación; el PDF no dice quién lo recoge.
- **Asignación:** el PCB solo actualiza el archivo de Asignación si existe (la MMU lo borra al leerlo, paso 6). Nunca lo recrea.
- **Campos extra** en `PCBProcessing.json`: `statusDescription` y `quantumRemaining`. El quantum es configurable (`PcbConfig::quantum`); el CSV no lo trae.
- **Cambios de la MMU** que no estén permitidos (p. ej. RUNNING→NEW) se ignoran y se registran en la bitácora.
- Un JSON inválido en Ejecución se renombra a `.error` para no reintentarlo cada tick.
- Con la MMU real (`memory/Mmu`) y el CSV del profe (64 MB, marcos de 4 MB), discord queda en "Memory Pending" hasta que termina spotify; el orden de CPU es idéntico al que daba la MMU simulada (`docs/evidencia/process/salida_pcb_con_stubs.txt`).
- Lo del Sistema de Archivos (inodos, bloques, Almacenamiento) y la MMU real **no** es de este subequipo.
