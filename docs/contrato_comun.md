# Contrato común

Está en `common/` y lo usan todos los módulos. **No se modifica sin avisar a los demás equipos.**

## `Process` (`common/Process.h`)

| Campo | Significado |
| --- | --- |
| `pid`, `ppid` | PID único desde 2; el PPID es 1 (el "sistema") |
| `name`, `priority` | Del CSV. Round Robin no usa `priority` |
| `ticksRequired`, `ticksRemaining` | Ticks totales y pendientes |
| `requiredMemoryMB` | Memoria que pide |
| `memoryAssignedBlocks` | Marcos de RAM; **los escribe la MMU** |
| `state`, `statusDescription` | Estado y texto ("Memory Pending" en `WAITING`) |
| `quantumRemaining` | Ticks que le quedan en su turno de CPU |

## Estados y transiciones

`NEW → READY | WAITING` · `WAITING → READY` · `READY → RUNNING` · `RUNNING → READY | TERMINATED` · `READY | RUNNING | WAITING → ZOMBIE` · `ZOMBIE → TERMINATED`. `TERMINATED` es terminal. Las reglas están en `isValidTransition`.

## Quién es dueño de qué

- `ProcessRegistry` (`process/`) es el **único dueño** de los `Process`. Los demás módulos guardan PIDs o punteros no propietarios y nunca hacen `delete`.
- La cola de listos de Round Robin guarda **solo PIDs** (`common/PidQueue`, lista enlazada).
- La comunicación entre módulos es **solo por los archivos JSON** de [formatos_json.md](formatos_json.md); no se llaman entre sí (el simulador solo los ejecuta en orden).

## Archivos compartidos

| Archivo | Para qué |
| --- | --- |
| `Process.h` | Estados, `Process`, `ProcessSpec`, reglas de transición |
| `MiniJson.h/.cpp` | Leer y escribir JSON plano, escritura atómica |
| `PcbFiles.h/.cpp` | Formato de PCBInput, PCBProcessing y MMUInput; nombres de archivo |
| `PidQueue.h/.cpp` | Cola FIFO de PIDs con nodos enlazados |
