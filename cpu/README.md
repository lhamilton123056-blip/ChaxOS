# Equipo 1 — CPU y planificación Round Robin

## Integrantes
- JOSE LEONARDO OLIVARES ARANDA
- JONATHAN RODRIGUEZ IBARRA
- JOSE FRANCISCO PEREZ

## Persona de contacto


## Qué hace este módulo
Simula la ejecución de procesos en CPU repartiendo el tiempo con **Round Robin**: toma el primer proceso de la cola de listos, lo ejecuta durante `min(quantum, tiempo restante)` y, si aún le queda tiempo, lo regresa al final de la cola. Si termina, queda `FINISHED` y no se reinserta.

No crea ni destruye `Process` (los controla el registro de procesos, Equipo 3) y no administra memoria (Equipo 2).

## Archivos
| Archivo | Contenido |
| --- | --- |
| `SchedulerRR.h / .cpp` | El planificador |
| `tests/test_scheduler_rr.cpp` | Pruebas automáticas (41 verificaciones) |
| `tests/demo_cpu.cpp` | Demo en consola, útil para capturas |
| `tests/cpu_test_cases.json` | Casos de prueba documentados con su resultado esperado |
| `../docs/evidencia/cpu/` | Salidas guardadas de pruebas y demos |

## Cómo compilar y ejecutar
Desde la **raíz del repositorio** (requiere que `common/Process.h` y `common/ProcessState.h` ya estén definidos):

```bash
# Pruebas
g++ -std=c++17 -I. cpu/SchedulerRR.cpp cpu/tests/test_scheduler_rr.cpp -o test_scheduler_rr
./test_scheduler_rr

# Demo (el quantum es opcional, por defecto 2)
g++ -std=c++17 -I. cpu/SchedulerRR.cpp cpu/tests/demo_cpu.cpp -o demo_cpu
./demo_cpu 3
```
En Windows (MSYS2/PowerShell) usa `test_scheduler_rr.exe` y `demo_cpu.exe`.

## Interfaz
```cpp
SchedulerRR(int quantum);              // quantum <= 0 lanza std::invalid_argument
bool     addReady(Process* p);         // false si es nullptr, duplicado o sin tiempo restante
Process* runNextSlice();               // un turno; nullptr si la cola esta vacia
bool     hasReady() const;
void     printReadyQueue() const;
```
Extras: `readyCount()`, `setQuantum()`, `getQuantum()`, `currentTick()`, `lastEvent()`, `finishedProcesses()`, `statsOf(pid)`, `setStateChangeCallback(...)` y variantes `print*(std::ostream&)`.

**Modalidad acordada para `runNextSlice`:** devuelve el proceso ya actualizado, y los detalles del turno (tiempos, si terminó) quedan en `lastEvent()`. La lógica no imprime nada; la presentación está en las funciones `print*`.

**Aviso al registro de procesos:** con `setStateChangeCallback` el planificador avisa cada cambio de estado (`NEW→READY→RUNNING→READY/FINISHED`). El registro (Equipo 3) puede engancharse ahí sin que CPU dependa de él.

## Algoritmo y decisiones de diseño
1. `addReady`: marca `READY`, lo agrega al final de la cola y registra su llegada.
2. `runNextSlice`: saca el primero, lo marca `RUNNING`, consume `min(quantum, restante)` y avanza el reloj.
3. Todos los que siguen en la cola suman ese tiempo a su **tiempo de espera**; el que corrió suma a su **tiempo de ejecución**.
4. Si `restante == 0` pasa a `FINISHED`, se guarda en la lista de terminados y **no** se reinserta. Si no, pasa a `READY` y va al final.

Decisiones:
- La cola es un `std::deque<Process*>` interno. La guía recomienda usar la lista enlazada del Equipo 3; cuando publiquen `LinkedList`, solo hay que cambiar el contenedor privado `ready_`, la interfaz pública no cambia.
- La cola guarda punteros y **no los libera**.
- Las estadísticas (espera, ejecución, tiempo de término) las lleva el planificador por `pid`, así que solo depende de `pid`, `remainingTime` y `state` del contrato común.
- Un `Process` ya presente en la cola no se puede agregar otra vez.
- `BLOCKED` no se usa: no hay eventos de bloqueo en este módulo.

## Pruebas
Cubren los casos mínimos de la guía:
- P1=5, P2=3, P3=7 con quantum=2: alternancia y orden de reingreso.
- Duración 1 con quantum 3: termina en un turno.
- Quantum=1: alternan cada unidad.
- Cola vacía: no falla.
- Proceso que termina: no se reinserta.

Además: entradas inválidas, quantum mayor que todas las duraciones, avisos de cambio de estado y proceso que llega con la CPU ya en marcha.

Resultado más reciente: `41/41 verificaciones correctas` (ver `docs/evidencia/cpu/resultado_pruebas.txt`).

## Pendiente
- Integrar con la lista enlazada y el registro de procesos del Equipo 3.
- Integrar con el módulo de memoria (Equipo 2) en la fase de integración.
