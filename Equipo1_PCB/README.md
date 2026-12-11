# Subequipo PCB — procesos, estados, lista enlazada y Round Robin

Integrantes: Angel Ugalde Moralez, Christopher Vazquez Posada, Edgar Rodrigo Cruz Vega.

## Estructura

```
src/Process.h            Contrato común: estados, Process, ProcessSpec, reglas de transición
src/LinkedList.h/.cpp    Lista enlazada propia de Process
src/PidQueue.h/.cpp      Cola de listos (lista enlazada de PIDs) de Round Robin
src/ProcessRegistry.*    Registro central (dueño de los Process): PID/PPID, estados, bloques
src/MiniJson.*           Lector/escritor de JSON plano (sin librerías externas), escritura atómica
src/PcbFiles.*           Formatos del profe: PCBInput / PCBProcessing / MMUInput
src/Pcb.*                Motor PCB con Round Robin: tick() = pasos del PCB del flujo general
tools/                   SIMULACIONES de Sistema de Archivos y MMU, solo para probar (no son nuestras)
tests/                   test_lista (50) y test_pcb (29) + resultados
examples/ejemplo.cpp     Simulación completa con data/DatosEntrada.csv
data/muestras_profe/     JSON de muestra del profe, usados por las pruebas
```

## Compilar y ejecutar (g++ con C++17)

```
make test      # corre las 79 pruebas
make ejemplo && ./ejemplo [csv] [quantum]   # simulación; quantum por defecto 3
make clean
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
Round Robin **ignora `priority`**: se conserva y se pasa a la MMU tal cual, pero no planifica.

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
- El `ejemplo` usa una MMU simulada de 64 MB con frames de 4 MB; con esos datos discord queda en "Memory Pending" hasta que termina spotify.
- Lo del Sistema de Archivos (inodos, bloques, Almacenamiento) y la MMU real **no** es de este subequipo.
