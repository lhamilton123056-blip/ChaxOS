# Equipo CPU — planificación Round Robin

## Integrantes
- JOSE LEONARDO OLIVARES ARANDA
- JONATHAN RODRIGUEZ IBARRA
- JOSE FRANCISCO PEREZ

## Persona de contacto


## Qué hace
`RoundRobinScheduler` (`cpu/RoundRobin.h/.cpp`) es la **política** de CPU: decide qué proceso usa la CPU en cada tick. El PCB (`process/Pcb.cpp`) la usa en el paso 8 del flujo; este módulo no lee archivos, no cambia estados de proceso y no administra memoria. Solo maneja **PIDs**, por eso no conoce la prioridad (Round Robin la ignora).

Reglas:
- La cola de listos es FIFO y usa la lista enlazada de PIDs de `common/PidQueue`.
- Un proceso **conserva la CPU hasta agotar su quantum**; entonces vuelve al final de la cola.
- Un proceso que termina **no se reinserta**.
- Un PID que ya no está `READY` cuando le toca se descarta.

## Interfaz
```cpp
RoundRobinScheduler(int quantum);                     // quantum < 1 lanza std::invalid_argument
bool admit(int pid);                                  // al final de la cola; false si ya estaba o corre
bool remove(int pid);                                 // saca de la cola; si corre, libera la CPU
void releaseCpu();                                    // libera la CPU sin reinsertar
Dispatch dispatch(const std::function<bool(int)>& isReady);   // {pid, switched}; pid 0 = CPU ociosa
TickResult endTick(bool finished);                    // IDLE | CONTINUE | QUANTUM_EXPIRED | FINISHED
int running(); int quantumRemaining(); std::vector<int> readyQueue();
```
Uso dentro de un tick (así lo hace el PCB):
```cpp
auto d = sched.dispatch(esReady);        // ¿quién corre?  d.switched = hay que pasarlo a RUNNING
// ... el PCB descuenta 1 tick a d.pid ...
auto r = sched.endTick(yaTermino);       // continúa / se acabó el quantum / terminó
```

## Cambio respecto a la versión anterior
La versión 0.1 ejecutaba un turno completo por llamada (`runNextSlice`) y trabajaba sobre el `Process` anterior. El flujo del profe pide avanzar **un tick a la vez** y que el PCB sea quien cambia los estados, así que el módulo se rehízo sobre PIDs y ticks. Los casos mínimos de la guía (P1=5, P2=3, P3=7 con quantum 2; duración menor que el quantum; quantum 1; cola vacía; el terminado no se reinserta) se conservaron como pruebas.

## Pruebas
```bash
make test_round_robin && ./test_round_robin      # 26 verificaciones
```
Cubren: alternancia y orden de término, duración 1 con quantum 3, quantum 1, quantum mayor que todas las duraciones (se comporta como FCFS), cola vacía, conservar la CPU durante el quantum, descartar PIDs no listos, entradas inválidas y `remove`/`releaseCpu`. Resultado guardado en `docs/evidencia/cpu/resultado_pruebas.txt`. El comportamiento integrado se ve en `docs/evidencia/integracion/`.
