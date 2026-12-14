# Diagrama de flujo del simulador

Es el "Flujo General de Proyecto" del profe (14 pasos). Entre paréntesis, quién lo hace en este repositorio.

```
 DatosEntrada.csv
        |
 (1) Sistema de Archivos ---- escribe PCBInput.json (status NEW) ----> carpeta Ejecucion
        |                                                              (process/tools/StubFileSystem.h)
 (2) PCB lee los NEW, asigna PID (desde 2, PPID 1)  (process/Pcb.cpp)
        |
 (3) PCB escribe MMUInput.json ------------------------------------> carpeta Asignacion
        |
 (4) MMU lee Asignacion y BORRA el archivo   (process/tools/MmuReal.h -> memory/MemoryManager)
        |
        +-- hay memoria (RAM o RAM + swap) --> bloques asignados, status READY
        |                                      (escrito en Ejecucion)
        +-- no hay memoria ------------------> status WAITING_MEMORY + "Memory Pending"
        |                                      (se reintenta en cada tick)
 (5) PCB, cada tick, toma el primer READY -> RUNNING, corre 1 tick   (Round Robin, la prioridad no se usa)
        |
        +-- se acaba el quantum y le falta tiempo --> vuelve a READY (al final de la cola)
        +-- ticksRemaining = 0 -----------------------> TERMINATED + notificación (PID y nombre)
        |
 (6) MMU: ticks = 0 y no TERMINATED -> ZOMBIE; libera la memoria de TERMINATED/ZOMBIE enseguida
 (7) PCB borra el archivo TERMINATED un tick después y elimina el proceso del registro
 (8) Cada tick el PCB actualiza los archivos de Ejecucion y Asignacion
```

Orden de los pasos con sus números del PDF:

| Paso | Qué ocurre | Dónde está en el código |
|---|---|---|
| 1 | CSV → `PCBInput.json` (NEW) en Ejecucion | `process/tools/StubFileSystem.h` |
| 2 | PCB lee los NEW y asigna PID | `process/Pcb.cpp` (`admitirNuevos`) |
| 3 | PCB escribe `MMUInput.json` en Asignacion | `process/PcbFiles.cpp` |
| 4-5 | La MMU lee Asignacion y trata de dar memoria | `process/tools/MmuReal.h` |
| 6 | La MMU borra el archivo de Asignacion | `process/tools/MmuReal.h` |
| 7 | Sin memoria: WAITING + "Memory Pending" | `process/tools/MmuReal.h` |
| 8 | Round Robin: un proceso por tick READY → RUNNING | `process/Pcb.cpp` (`ejecutarUnTick`) |
| 9 | `ticksRemaining = 0` → TERMINATED y notificación | `process/Pcb.cpp` |
| 10 | La notificación lleva PID y nombre | `process/Pcb.h` (`Notificacion`) |
| 11 | MMU: sin ticks y no TERMINATED → ZOMBIE | `process/tools/MmuReal.h` |
| 12 | La MMU reintenta a los que esperan memoria | `process/tools/MmuReal.h` |
| 13 | La MMU libera la memoria de TERMINATED/ZOMBIE | `process/tools/MmuReal.h` |
| 14 | El PCB borra el archivo TERMINATED un tick después | `process/Pcb.cpp` (`borrarTerminados`) |
