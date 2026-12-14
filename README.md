# ChaxOS

Simulador didáctico de un sistema operativo en C++. Es una simulación académica, no una implementación de un sistema operativo real.

## Estado actual

**Los tres módulos funcionan y están integrados.** `main.cpp` corre el flujo completo de 14 pasos del profe: el PCB (`process/`) recibe los procesos del CSV, la MMU real (`memory/MemoryManager`, conectada con `process/tools/MmuReal.h`) les da memoria o los deja en espera ("Memory Pending"), y el PCB los ejecuta con Round Robin hasta terminarlos. Los parámetros salen de `config/simulation_config.json`.

## Qué simula

- **CPU:** planificación Round Robin con quantum configurable y cola de listos.
- **Memoria:** paginación y swapping con asignación First Fit, más una política de reemplazo de páginas que el equipo debe acordar y documentar.
- **Procesos:** registro y ciclo de vida de los procesos, con una lista enlazada propia.

## Subequipos y carpetas

| Subequipo | Carpeta | Archivos principales |
| --- | --- | --- |
| Equipo 1: CPU y Round Robin | `cpu/` | `SchedulerRR.h/.cpp` |
| Equipo 2: Memoria (paginación y swapping, First Fit) | `memory/` | `MemoryManager.h/.cpp` |
| Equipo 3: Procesos y listas enlazadas | `process/` | `LinkedList.h/.cpp`, `ProcessRegistry.h/.cpp` |

El código compartido (`Process`, `ProcessState`) está en `common/`. Lo define el Equipo 3 y lo usan los tres equipos.

## Estructura del repositorio

```
ChaxOS/
├── main.cpp              Punto de entrada (solo integración)
├── CMakeLists.txt        Compilación
├── common/               Contrato común: Process.h, ProcessState.h
├── process/              Equipo 3
├── cpu/                  Equipo 1
├── memory/               Equipo 2
├── config/               Parámetros de simulación (quantum, RAM, página, swap)
├── data/                 Procesos de prueba compartidos
├── tests/                Pruebas de integración
└── docs/                 Contrato, diagrama de flujo, parámetros, política de
                          reemplazo y evidencia de pruebas por equipo
```

Cada módulo (`cpu/`, `memory/`, `process/`) tiene su propio `README.md` y una carpeta `tests/` con sus pruebas y casos en JSON.

## Cómo se conectan los módulos

Flujo propuesto:

1. Crear el proceso y registrarlo (`NEW`).
2. Solicitar y confirmar memoria.
3. Pasarlo a `READY`.
4. Round Robin lo ejecuta (`RUNNING`) y actualiza su tiempo restante.
5. Si termina, se libera su memoria y pasa a `FINISHED`. Si no, vuelve a `READY`.

Reglas del contrato:

- Existe una sola definición de `Process`, `ProcessState` y PID, en `common/`.
- El registro de procesos (Equipo 3) es el dueño de los objetos `Process`.
- Las colas de CPU y las tablas de memoria guardan PID o referencias, nunca borran un `Process`.

## Cómo trabajar

1. Lean la guía de su subequipo y el documento de organización general.
2. Acuerden primero el contrato común (`docs/contrato_comun.md`) antes de programar.
3. Trabajen en una **rama por módulo**, por ejemplo `cpu/round-robin`, `memory/paginacion` o `process/linked-list`, y únanla a `main` con pull request y revisión cruzada.
4. No modifiquen archivos de otro equipo ni el contrato común sin avisar.
5. No concentren la lógica en `main.cpp`.
6. Compilen y prueben antes de entregar. Si algo falta, repórtenlo.

Cada subequipo debe nombrar una persona de contacto y anotarla en el README de su carpeta.

## Compilar, ejecutar y probar

Se necesita `g++` con C++17 (en Windows, MinGW).

**Lo más fácil en Windows:** entrar a `process\` y hacer doble clic en `compilar_y_probar.bat`. Compila todo, corre las pruebas y la simulación. Debe terminar con "Todo salió bien".

**Con CMake**, desde la raíz:

```bash
mkdir build && cd build
cmake ..
cmake --build .
./test_integration     # prueba de integración (32 comprobaciones)
./chaxos               # simulación completa (usa ../config/simulation_config.json si se corre desde la raíz)
```

**Con make**, desde `process/`: `make test`, `make test_integracion`, `make chaxos`.

Pruebas por módulo: `cpu/README.md` (CPU), `memory/tests/` (memoria) y `process/README.md` (procesos).

## Plan de entregas

1. **Diseño:** contrato común, diagrama de flujo, parámetros y reparto de funciones.
2. **Módulos aislados:** cada equipo entrega su módulo compilable con pruebas locales.
3. **Integración:** conectar los módulos y corregir interfaces.
4. **Validación:** demostración con procesos de prueba, RAM, swap y quantum configurables.
5. **Documentación:** README, explicación de algoritmos, evidencia de pruebas y exposición.

La evidencia de pruebas de cada equipo va en `docs/evidencia/<equipo>/`.