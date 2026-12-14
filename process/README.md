# Equipo 3 — Gestión de procesos y listas enlazadas (PCB)

## Integrantes
- ANGEL UGALDE MORALEZ
- CHRISTOPHER VAZQUEZ POSADA
- EDGAR RODRIGO CRUZ VEGA

## Persona de contacto
- Angel Ugalde Moralez (GitHub: Ugamor)

## Qué hace este módulo

Es el **PCB (Process Control Block)** del "Flujo General de Proyecto" del profe:

- Guarda los procesos en una **lista enlazada propia** (nodos y punteros, sin `std::vector` ni `std::list`).
- Lleva el **registro de procesos**: crea PIDs que no se repiten, busca por PID, cambia estados (solo los cambios permitidos), recorre y elimina.
- Planifica con **Round Robin**: un proceso listo pasa a ejecución, corre un tick por vuelta y conserva la CPU hasta agotar su quantum.
- Se comunica con el Sistema de Archivos y con la MMU **solo mediante archivos JSON** en las carpetas `Ejecucion` y `Asignacion` (los formatos son los de las muestras del profe, en `data/muestras_profe/`).

Todo el código está en español y comentado. Los nombres de los campos de los JSON (`name`, `ticksRequired`, `status`…) los puso el profe y no se traducen.

## Archivos

| Archivo | Responsabilidad |
|---|---|
| `Process.h` | Qué es un `Proceso`, sus estados (`Estado`) y qué cambios de estado se permiten |
| `LinkedList.h / .cpp` | `ListaEnlazada`: agregar, insertar, buscar por PID, recorrer, eliminar, vaciar. No acepta PID repetido |
| `ProcessRegistry.h / .cpp` | `RegistroProcesos`: dueño de todos los procesos. Crea PIDs, cambia estados, recorre |
| `PidQueue.h / .cpp` | `ColaPids`: cola de listos de Round Robin (lista enlazada de PIDs) |
| `MiniJson.h / .cpp` | Lector y escritor de JSON sencillo, sin librerías externas. Escribe de forma atómica |
| `PcbFiles.h / .cpp` | Formatos del profe: `PCBInput.json`, `PCBProcessing.json` y `MMUInput.json` |
| `Pcb.h / .cpp` | `GestorPcb`: el PCB con Round Robin. `tick()` hace los pasos del flujo |
| `tools/` | `StubFileSystem.h` y `StubMmu.h`: **simulaciones** del Sistema de Archivos y de la MMU. `MmuReal.h`: adaptador que conecta el `MemoryManager` real del equipo de memoria con las carpetas JSON |
| `tests/` | Pruebas de la lista, del registro y del PCB, y los casos documentados en JSON |
| `data/` | CSV de ejemplo y JSON de muestra del profe |
| `Makefile`, `compilar_y_probar.bat` | Compilar y probar (Linux/Mac y Windows) |

La evidencia de las pruebas está en `docs/evidencia/process/` y el contrato en `docs/contrato_comun.md`.

## Cómo compilar y ejecutar

Se necesita `g++` con C++17.

**En Windows:** entra a la carpeta `process` y haz doble clic en `compilar_y_probar.bat`. Compila todo, corre las pruebas y corre la simulación. Al final debe decir "Todo salió bien".

**Con make (Linux / Mac / MinGW)**, desde la carpeta `process/`:

```
make test               # pruebas de lista, registro y PCB
make test_integracion   # PCB + CPU + memoria juntos
make chaxos             # programa completo
./chaxos [ruta_csv] [quantum] [simulada]   # por defecto usa la MMU REAL y lee config/simulation_config.json
make clean
```

**Con CMake**, desde la raíz del repositorio:

```
mkdir build && cd build
cmake ..
cmake --build .
cd ..
./build/chaxos                 # simulación (en Windows: build\chaxos.exe)
./build/test_integration       # prueba de integración
```

## Qué hace el PCB en cada tick (flujo del profe)

`GestorPcb::tick()` hace esto, en orden:

| Paso | Qué hace |
|---|---|
| 14 | Borra de Ejecución los TERMINADOS detectados **el tick anterior** |
| 4–5 | Lee los `PCBInput.json` nuevos (status NEW) de Ejecución, les asigna **PID** (desde 2) y **PPID** (1), crea su `PCBProcessing.json` y escribe el `MMUInput.json` en Asignación |
| 6, 7, 11, 12 (MMU) | Lee lo que la MMU dejó en Ejecución: READY, WAITING ("Memory Pending"), ZOMBIE y los bloques de memoria |
| 8 | Round Robin: pasa **un** proceso READY a RUNNING y ejecuta 1 tick. Conserva la CPU hasta agotar el quantum |
| 9 | Si `ticksRemaining` llega a 0: TERMINATED y **notificación** (PID y nombre). Si se acabó el quantum: vuelve a READY al final de la cola |
| 10 | Escribe ticks restantes y estado en Ejecución (y en Asignación si el archivo aún existe) |

Archivos por proceso: `Ejecucion/<pid>_<nombre>.json` y `Asignacion/<pid>_<nombre>.mmu.json`.

## Algoritmo y decisiones de diseño

- **Lista enlazada:** cada nodo guarda un `Proceso` y un puntero al siguiente; la lista recuerda también el último nodo para agregar al final sin recorrer todo. Se rechaza un PID repetido.
- **Dueño de los procesos:** solo `RegistroProcesos` guarda los `Proceso`. La cola de listos y los demás módulos guardan **PIDs** o punteros prestados, nunca hacen `delete`, para no borrar un proceso dos veces.
- **PIDs:** el 1 es el sistema; los procesos de usuario empiezan en el 2, su PPID es 1, y un PID no se reutiliza al eliminar un proceso.
- **Round Robin:** la prioridad **no** interviene; se conserva y se pasa a la MMU tal cual. El quantum es configurable (`ConfigPcb::quantum`); el CSV no lo trae.
- **ESPERANDO** se escribe `"WAITING_MEMORY"` (como en el JSON de muestra) con `"statusDescription": "Memory Pending"` (como pide el PDF). Al leer se acepta también `"WAITING"`.
- **ZOMBIE:** cuando la MMU marca ZOMBIE, el PCB lo recoge (→ TERMINADO), notifica y lo borra al tick siguiente. Es nuestra interpretación; el PDF no dice quién lo recoge.
- **Cambios de la MMU no permitidos** (por ejemplo EJECUTANDO→NUEVO) se ignoran y se anotan en la bitácora.
- **JSON inválido** en Ejecución: se renombra a `.error` para no reintentarlo cada tick.
- **Asignación:** el PCB solo actualiza el archivo si existe (la MMU lo borra al leerlo, paso 6). Nunca lo recrea.

## Pruebas

| Archivo | Qué prueba | Resultado |
|---|---|---|
| `tests/test_linked_list.cpp` | Lista vacía, insertar, `recorrer`, buscar, PID duplicado, eliminar primero/medio/último/único, `sacarPrimero`, cola de listos | 34 OK |
| `tests/test_process_registry.cpp` | PIDs únicos, estados permitidos y no permitidos, `recorrer`, borrado | 20 OK |
| `tests/test_pcb.cpp` | JSON de muestra del profe, entradas inválidas, flujo de 14 pasos, Round Robin, Memory Pending, ZOMBIE, cambios no permitidos | 29 OK |
| `../tests/test_integration.cpp` | PCB con MMU simulada, PCB con MMU real (con y sin swap suficiente), CPU (`SchedulerRR`) y memoria (`MemoryManager`) con los 4 procesos del CSV | 32 OK |

Los casos están descritos en `tests/process_test_cases.json` y los resultados en `docs/evidencia/process/`.

## Pendiente de acordar con los otros equipos y con el profe

- **Dos definiciones de proceso.** `common/Process.h` (la usa CPU) y `Proceso` de este módulo no son la misma. Ver `docs/contrato_comun.md`.
- **Quién hace el Round Robin:** el PDF del profe lo pone en el PCB (paso 8); la guía del subequipo de CPU lo pone en `cpu/SchedulerRR`. Hoy existen los dos.
- **MMU real:** `MemoryManager` no lee carpetas por sí solo; el adaptador `tools/MmuReal.h` hace ese trabajo (pasos 6, 11, 12 y 13 del PDF) usando `MemoryManager`. Para eso se agregaron dos métodos de solo lectura a `memory/MemoryManager` (`marcosDeProceso`, `framesLibres`); el equipo de memoria debe estar enterado.
- **Campo `quantum` en los JSON:** el diagrama del profe lo muestra en Ejecución, pero las muestras no lo traen.
- **Nombre del campo de memoria:** el diagrama dice `memoryMB`; las muestras del profe dicen `requiredMemoryMB`. Se siguió el de las muestras.
- Lo del Sistema de Archivos (inodos, Almacenamiento) y la MMU real **no** es de este subequipo.
