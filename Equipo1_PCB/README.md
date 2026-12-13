# Subequipo PCB — procesos, estados, lista enlazada y Round Robin

Integrantes: Angel Ugalde Moralez, Christopher Vazquez Posada, Edgar Rodrigo Cruz Vega.

Todo el código está escrito en español y con comentarios que explican cada parte.
Los nombres de los campos de los JSON (`name`, `ticksRequired`, `status`…) los puso el profe y **no se traducen**.

## Estructura

```
src/Process.h            Qué es un Proceso, sus estados y qué cambios de estado se permiten
src/LinkedList.h/.cpp    Lista enlazada hecha a mano (ListaEnlazada) para guardar procesos
src/PidQueue.h/.cpp      Cola de listos de Round Robin (ColaPids), también con lista enlazada
src/ProcessRegistry.*    Registro de procesos (RegistroProcesos): crea PIDs y cambia estados
src/MiniJson.*           Lector y escritor de JSON sencillo (sin librerías externas)
src/PcbFiles.*           Formatos del profe: PCBInput / PCBProcessing / MMUInput
src/Pcb.*                El PCB con Round Robin (GestorPcb): tick() hace los pasos del flujo
tools/                   SIMULACIONES del Sistema de Archivos y de la MMU, solo para probar
tests/                   test_lista (50 pruebas) y test_pcb (29 pruebas) + sus resultados
examples/ejemplo.cpp     Simulación completa con data/DatosEntrada.csv
data/muestras_profe/     JSON de muestra del profe, usados por las pruebas
compilar_y_probar.bat    Compila y corre todo en Windows con un doble clic
```

## Compilar y ejecutar

Se necesita `g++` (C++17).

**En Windows:** haz doble clic en `compilar_y_probar.bat` (o ejecútalo desde la terminal dentro de esta carpeta).
Compila, corre las 79 pruebas y corre la simulación de ejemplo.

**Con make (Linux / Mac / MinGW):**

```
make test                                   # corre las 79 pruebas
make ejemplo && ./ejemplo [csv] [quantum]   # simulación; quantum por defecto 3
make clean
```

## Qué hace el PCB (flujo general del profe)

Cada `GestorPcb::tick()`:

| Paso | Qué hace |
|---|---|
| 14 | Borra de Ejecución los TERMINATED detectados **el tick anterior** |
| 4–5 | Lee los `PCBInput.json` nuevos (status NEW) de Ejecución, les asigna **PID** (desde 2) y **PPID** (1), crea su `PCBProcessing.json` y escribe el `MMUInput.json` en Asignación |
| 6,7,11,12 (MMU) | Lee lo que la MMU dejó en Ejecución: READY, WAITING ("Memory Pending"), ZOMBIE y `memoryAssignedBlocks` |
| 8 | Round Robin: pasa **un** proceso READY a RUNNING y ejecuta 1 tick. Conserva la CPU hasta agotar el quantum |
| 9 | ticksRemaining = 0 → TERMINATED y **notificación** (PID y nombre); fin de quantum → READY al final de la cola |
| 10 | Escribe ticks restantes y estado en Ejecución (y en Asignación si el archivo aún existe) |

Archivos por proceso: `Ejecucion/<pid>_<nombre>.json` y `Asignacion/<pid>_<nombre>.mmu.json`.
Round Robin **ignora `priority`**: se conserva y se pasa a la MMU tal cual, pero no planifica.

## Estados (Process.h)

`NUEVO → LISTO | ESPERANDO`, `ESPERANDO → LISTO`, `LISTO → EJECUTANDO`, `EJECUTANDO → LISTO | TERMINADO`,
`LISTO/EJECUTANDO/ESPERANDO → ZOMBIE`, `ZOMBIE → TERMINADO`. TERMINADO es el final: ya no cambia.

Cómo se escriben en el JSON (campo `status`): `NEW`, `READY`, `RUNNING`, `WAITING_MEMORY`, `ZOMBIE`, `TERMINATED`.

## Diccionario de nombres (inglés → español)

Por si algún otro equipo usaba los nombres anteriores:

| Antes | Ahora |
|---|---|
| `Process`, `ProcessSpec` | `Proceso`, `DatosEntrada` |
| `ProcessState` (`NEW, READY, RUNNING, WAITING, ZOMBIE, TERMINATED`) | `Estado` (`NUEVO, LISTO, EJECUTANDO, ESPERANDO, ZOMBIE, TERMINADO`) |
| `ticksRequired`, `ticksRemaining`, `requiredMemoryMB` | `ticksRequeridos`, `ticksRestantes`, `memoriaMB` |
| `memoryAssignedBlocks`, `statusDescription`, `quantumRemaining` | `bloques`, `descripcion`, `quantumRestante` |
| `LinkedList` (`pushBack`, `findByPid`, `removeByPid`) | `ListaEnlazada` (`agregarAlFinal`, `buscarPorPid`, `eliminarPorPid`) |
| `PidQueue` (`push`, `pop`, `remove`) | `ColaPids` (`agregar`, `sacar`, `quitar`) |
| `ProcessRegistry` (`create`, `findByPid`, `updateState`) | `RegistroProcesos` (`crear`, `buscar`, `cambiarEstado`) |
| `PcbManager`, `PcbConfig`, `Notification` | `GestorPcb`, `ConfigPcb`, `Notificacion` |
| `FlatJson`, `JsonWriter`, `parseFlatJson` | `JsonPlano`, `EscritorJson`, `leerJsonPlano` |
| `parsePcbInput`, `parsePcbProcessing` | `leerPcbInput`, `leerPcbProcessing` |
| `toPcbProcessingJson`, `toMmuInputJson` | `crearJsonProcessing`, `crearJsonMmu` |
| `StubMmu`, `StubFileSystem` | `MmuSimulada`, `SistemaArchivosSimulado` |

## Decisiones y puntos a confirmar con los otros equipos

- **ESPERANDO se escribe `"WAITING_MEMORY"`** (como en el PCBProcessing de muestra) con `"statusDescription": "Memory Pending"` (como pide el PDF). Al leer se acepta también `"WAITING"`. La MMU debe usar el mismo texto.
- **ZOMBIE:** cuando la MMU marca ZOMBIE, el PCB lo recoge (→ TERMINADO), notifica y lo borra al tick siguiente. Es nuestra interpretación; el PDF no dice quién lo recoge.
- **Asignación:** el PCB solo actualiza el archivo de Asignación si existe (la MMU lo borra al leerlo, paso 6). Nunca lo recrea.
- **Campos extra** en `PCBProcessing.json`: `statusDescription` y `quantumRemaining`. El quantum es configurable (`ConfigPcb::quantum`); el CSV no lo trae.
- **Cambios de la MMU** que no estén permitidos (p. ej. EJECUTANDO→NUEVO) se ignoran y se anotan en la bitácora.
- Un JSON inválido en Ejecución se renombra a `.error` para no reintentarlo cada tick.
- El `ejemplo` usa una MMU simulada de 64 MB con frames de 4 MB; con esos datos discord queda en "Memory Pending" hasta que termina spotify.
- Lo del Sistema de Archivos (inodos, bloques, Almacenamiento) y la MMU real **no** es de este subequipo.
