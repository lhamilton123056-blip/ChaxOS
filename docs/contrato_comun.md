# Contrato común

Este documento lo publica el Equipo 3 (procesos y listas enlazadas). Dice qué es un proceso, qué estados tiene, cómo se identifican y cómo se comunican los módulos. Ver también `process/README.md`.

## 1. Quién es dueño de qué

- El **registro de procesos** (`RegistroProcesos`, en `process/`) es el **único dueño** de los procesos.
- Las colas de CPU y las tablas de memoria guardan **PIDs** o punteros prestados. Nunca hacen `delete` de un proceso ni conservan el puntero después de eliminarlo.
- Nadie modifica este contrato sin avisar a los otros equipos.

## 2. Identificadores

- **PID 1:** reservado para el "sistema" (padre de todos).
- Los procesos de usuario empiezan en el **PID 2** y su **PPID es 1**, igual que en los JSON del profe.
- Un PID **no se repite** y **no se reutiliza** aunque el proceso ya se haya eliminado.
- Los PIDs los asigna `RegistroProcesos::crear`.

## 3. El proceso del PCB (`Proceso`, en `process/Process.h`)

| Campo | Tipo | Significado |
|---|---|---|
| `pid`, `ppid` | `int` | Identificador y padre |
| `nombre` | texto | Nombre del programa, por ejemplo `chrome.app` |
| `prioridad` | `int` | Se guarda y se pasa a la MMU; Round Robin **no** la usa |
| `ticksRequeridos` | `int` | Ticks totales que necesita |
| `ticksRestantes` | `int` | Ticks que le faltan (empieza igual a `ticksRequeridos`) |
| `memoriaMB` | `int` | Memoria que pide, en MB |
| `bloques` | lista de `int` | Bloques de memoria asignados; **los escribe la MMU** |
| `estado` | `Estado` | Ver sección 4 |
| `descripcion` | texto | `"Memory Pending"` cuando está ESPERANDO |
| `quantumRestante` | `int` | Ticks que le quedan de su turno de CPU |

## 4. Estados y cambios permitidos

`NUEVO`, `LISTO`, `EJECUTANDO`, `ESPERANDO`, `ZOMBIE`, `TERMINADO`.

| Desde | Hacia | Quién lo hace |
|---|---|---|
| NUEVO | LISTO o ESPERANDO | MMU (pasos 6 y 7) |
| ESPERANDO | LISTO | MMU, cuando ya hay memoria (paso 12) |
| LISTO | EJECUTANDO | PCB (paso 8) |
| EJECUTANDO | LISTO | PCB, cuando se acaba el quantum |
| EJECUTANDO | TERMINADO | PCB, cuando `ticksRestantes` llega a 0 (paso 9) |
| LISTO, EJECUTANDO, ESPERANDO | ZOMBIE | MMU (paso 11) |
| ZOMBIE | TERMINADO | PCB lo "recoge" |
| TERMINADO | — | Es el final: ya no cambia |

Cualquier otro cambio se rechaza (`CAMBIO_INVALIDO`) y, si lo escribe la MMU en un archivo, el PCB lo ignora y lo anota en la bitácora.

Texto del estado en el campo `"status"` de los JSON: `NEW`, `READY`, `RUNNING`, `WAITING_MEMORY`, `ZOMBIE`, `TERMINATED`.

## 5. Interfaz de la lista y del registro

La guía propone estos nombres en inglés; en el código se llaman así:

| Guía | `ListaEnlazada` / `RegistroProcesos` |
|---|---|
| `add` | `agregarAlFinal`, `agregarAlInicio`, `insertarEn` / `crear` |
| `findByPid` | `buscarPorPid` / `buscar` |
| `removeByPid` | `eliminarPorPid` / `eliminar` |
| `traverse` | `recorrer` |
| `updateState` | `cambiarEstado` (en `RegistroProcesos`, valida el cambio) |

## 6. Carpetas y archivos JSON (flujo del profe)

| Carpeta | Archivo | Quién escribe | Quién lee |
|---|---|---|---|
| `Ejecucion` | `<nombre>.json` (`PCBInput`, status NEW) | Sistema de Archivos | PCB |
| `Ejecucion` | `<pid>_<nombre>.json` (`PCBProcessing`) | PCB y MMU | PCB y MMU |
| `Asignacion` | `<pid>_<nombre>.mmu.json` (`MMUInput`) | PCB | MMU (y la MMU lo borra al leerlo) |

Ejemplos reales de cada formato: `process/data/muestras_profe/`.

## 7. Relación con `common/Process.h` (módulo de CPU)

Hoy existen **dos definiciones** de proceso:

| | `common/Process.h` (la usa `cpu/SchedulerRR`) | `process/Process.h` (la usa el PCB) |
|---|---|---|
| Tiempo | `totalTime`, `remainingTime` | `ticksRequeridos`, `ticksRestantes` |
| Memoria | `memoryBytes` (bytes) | `memoriaMB` (MB) y `bloques` |
| Estados | NEW, READY, RUNNING, BLOCKED, FINISHED | NUEVO, LISTO, EJECUTANDO, ESPERANDO, ZOMBIE, TERMINADO |
| Extra | — | `ppid`, `prioridad`, `descripcion`, `quantumRestante` |

Se mantienen separadas porque el PCB sigue el flujo del profe (carpetas JSON, ZOMBIE, "Memory Pending"), que `common/Process.h` no puede representar. `cpu/SchedulerRR` solo usa `pid`, `remainingTime` y `state`, así que se puede conectar con un adaptador sencillo.

**Pendiente de acordar** (con el profe y con los otros equipos):

1. ¿El Round Robin lo hace el PCB (como dice el PDF, paso 8) o `cpu/SchedulerRR` (como dice la guía de CPU)? Hoy están los dos.
2. Si se quiere un solo proceso para todos: agregar a `common/ProcessState.h` los estados `WAITING`, `ZOMBIE` y `TERMINATED`. CPU no se rompe, pero hay que avisar a todos.
3. Qué hace el campo `quantum` del JSON y si la memoria se llama `memoryMB` o `requiredMemoryMB` (se usó el de las muestras).

## 8. MMU real (decisión tomada)

El `MemoryManager` del equipo de memoria trabaja con llamadas a funciones (`allocateProcess`, `freeProcess`), no con carpetas. Para respetar el flujo del profe, `process/tools/MmuReal.h` hace de MMU: lee `Asignacion`, borra el archivo, llama a `MemoryManager`, y escribe READY (con los bloques reales) o WAITING_MEMORY ("Memory Pending") en `Ejecucion`. Además marca ZOMBIE y libera la memoria de TERMINATED/ZOMBIE. Para escribir los bloques se agregaron a `MemoryManager` dos métodos de solo lectura: `marcosDeProceso(pid)` y `framesLibres()`. No cambia nada de lo que ya hacía.

**Decisión provisional:** mientras el profe no diga otra cosa, el Round Robin lo hace el PCB (paso 8 del PDF). `cpu/SchedulerRR` queda como módulo del equipo de CPU, probado por separado y también dentro de `tests/test_integration.cpp`.

La prueba `tests/test_integration.cpp` muestra los tres módulos (PCB, CPU y memoria) trabajando con los mismos 4 procesos.
