# ChaxOS

Simulador didáctico de un sistema operativo en C++17. Es una simulación académica: no es un sistema operativo real.

## Estado actual

**Versión 1.0: flujo completo funcionando.** El simulador lee un CSV de procesos y sigue el *Flujo General de Proyecto* del profesor, de punta a punta:

```
CSV -> Sistema de Archivos -> PCB (con Round Robin) -> MMU
```

Los módulos se comunican **solo por archivos JSON** en cuatro carpetas, igual que en el diagrama del profesor. Todo está probado (215 verificaciones automáticas, más las pruebas propias del equipo de Memoria) y la corrida de ejemplo termina con los 4 procesos del CSV.

## Probarlo rápido

Con g++ (C++17) y make, desde la raíz del repo:

```bash
make            # compila ./chaxos
./chaxos        # corre la simulación con simulacion/Archivos/DatosEntrada.csv
make test       # corre todas las pruebas
```

Otras formas de compilar: `cmake -S . -B build && cmake --build build && ctest --test-dir build` o, en Windows con g++, `build.bat` y `build.bat test`.

Opciones (`./chaxos --help`): `--quantum`, `--ram`, `--frame`, `--disk`, `--block`, `--csv`, `--root`, `--max-ticks`, `--quiet`. Los valores por defecto están en `config/simulation_config.json`. Ver [docs/parametros_simulacion.md](docs/parametros_simulacion.md).

## Cómo funciona el flujo

| Carpeta (en `simulacion/`) | Qué contiene | Quién escribe |
| --- | --- | --- |
| `Archivos/` | `DatosEntrada.csv`, se deja a mano | el profe / el usuario |
| `Almacenamiento/` | un inodo `<app>_Inodo.json` por app instalada; permanecen hasta que se eliminen | Sistema de Archivos |
| `Ejecucion/` | `PCBInput.json` (NEW) y luego el archivo de control de cada proceso | Sistema de Archivos, PCB y MMU |
| `Asignacion/` | `MMUInput.json`, la petición de memoria; la MMU lo borra al leerlo | PCB (lo borra la MMU) |

En cada tick: **(3)** el Sistema de Archivos manda a Ejecución las apps cuyo `CreateTick` llegó → **(4, 5, 8, 9, 10, 14)** el PCB admite procesos nuevos, pide memoria a la MMU, ejecuta un tick con Round Robin, notifica los terminados y borra los archivos un tick después → **(6, 7, 11, 12, 13)** la MMU asigna memoria (o deja el proceso en `WAITING` con "Memory Pending"), marca zombies y libera la memoria de los terminados.

Detalle de los 14 pasos y su módulo: [docs/flujo_general.md](docs/flujo_general.md). Formato de cada archivo: [docs/formatos_json.md](docs/formatos_json.md).

Regla del profe: **cada módulo toma solo la información que le es relevante** del archivo. Por ejemplo, Round Robin ignora `priority` (solo la conservaría un planificador por prioridades), y el PCB no usa inodos ni bloques de disco.

## Módulos y carpetas

| Módulo | Carpeta | Qué hace | Equipo |
| --- | --- | --- | --- |
| Contrato común | `common/` | `Process`, estados, JSON plano, formatos de archivo, cola de PIDs | Procesos |
| Sistema de Archivos | `filesystem/` | Lee el CSV, crea carpetas e inodos, asigna bloques de disco, manda procesos a Ejecución | por asignar (ver nota) |
| PCB | `process/` | Registro de procesos, lista enlazada, estados, archivos de Ejecución, notificaciones | Procesos |
| Round Robin | `cpu/` | Política de CPU: cola de listos, quantum, quién corre en cada tick | CPU |
| MMU | `memory/` | Paginación con First Fit, `WAITING` por falta de memoria, liberación | Memoria |
| Integración | raíz: `main.cpp`, `Simulator.*` | Ordena los módulos en cada tick y prepara las carpetas | todos |

Cada módulo tiene su `README.md` con integrantes, interfaz, decisiones y pruebas. *Nota:* el módulo `filesystem/` es nuevo en esta versión (antes solo existía una simulación para pruebas dentro de `process/`); falta que el equipo que lo tenga asignado lo revise y anote su persona de contacto.

## Estructura del repositorio

```
ChaxOS/
├── main.cpp, Simulator.h/.cpp     Programa principal y orden de los módulos en cada tick
├── Makefile, CMakeLists.txt, build.bat
├── common/        Process.h, MiniJson, PcbFiles (formatos de archivo), PidQueue
├── filesystem/    FileSystem + tests/
├── process/       PCB: LinkedList, ProcessRegistry, Pcb + tests/ (con simulaciones de MMU)
├── cpu/           RoundRobin + tests/
├── memory/        MemoryManager (marcos, First Fit), Mmu (protocolo por archivos) + tests/
├── tests/         Prueba de integración (flujo completo)
├── config/        simulation_config.json (parámetros por defecto)
├── data/          muestras_profe/: JSON de ejemplo del profesor
├── simulacion/    Archivos/DatosEntrada.csv (versionado); el resto lo genera cada corrida
└── docs/          Flujo, formatos, contrato común, parámetros y evidencia de pruebas
```

## Cómo trabajar

1. Cada equipo trabaja en su carpeta y en una **rama por módulo** (`cpu/...`, `memory/...`, `process/...`, `filesystem/...`); se une a `main` con pull request y revisión cruzada.
2. El contrato común (`common/` y [docs/contrato_comun.md](docs/contrato_comun.md)) **no se cambia sin avisar** a los demás equipos.
3. Antes de entregar: `make test` debe pasar completo.
4. Las salidas de pruebas y corridas van en `docs/evidencia/<módulo>/`.
5. No concentren lógica en `main.cpp`: solo conecta módulos.

## Qué cambió respecto a la versión 0.1

- **El flujo del profe reemplaza al plan original.** Los estados ahora son `NEW, READY, RUNNING, WAITING, ZOMBIE, TERMINATED` (se quitan `BLOCKED` y `FINISHED`) y el proceso lleva `pid`/`ppid`, `ticksRequired`/`ticksRemaining` y `requiredMemoryMB`.
- **Round Robin está en `cpu/RoundRobin`** y lo usa el PCB en cada tick (paso 8). Ya no trabaja "por turno completo" sino tick a tick, como pide el flujo.
- **Memoria sin swapping en el flujo:** si no hay marcos libres el proceso espera en `WAITING` ("Memory Pending"). El swapping FIFO de `MemoryManager` sigue en el código pero la MMU lo mantiene apagado. Ver [docs/politica_reemplazo.md](docs/politica_reemplazo.md).
- **Un solo contrato:** el `Process` del PCB pasó a `common/Process.h`; la carpeta `Equipo1_PCB/` se integró a `process/`, `common/` y `process/tests/`.
- **`MemoryManager` no compilaba** (función `liberarProceso` definida dos veces): corregido. Se le agregaron `freeFrames()`, `framesOf()`, `totalFrames()` y `setOutput()`.
- Se aceptan en `PCBInput.json` los nombres alternativos de una muestra del profe (`processName`, `memoryRequiredMB`).
