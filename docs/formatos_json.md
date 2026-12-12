# Formatos de archivo

Todos los JSON son objetos planos (texto, enteros y listas de enteros). Los lee y escribe `common/MiniJson`; las escrituras son atómicas (archivo temporal + renombrar) para que otro módulo nunca lea un JSON a medias. Las muestras del profesor están en `data/muestras_profe/`.

## Entrada: `Archivos/DatosEntrada.csv`

```
ProcessName,Priority,RequiredMemoryMB,RequiredDiskMB,TicksRequired,InstallPath,CreateTick
chrome.app,3,20,150,12,/apps,0
```

Las columnas se buscan **por nombre**, no por posición. Se aceptan fin de línea de Windows, espacios alrededor de los valores y BOM. Una fila inválida se rechaza (se informa cuál y por qué) y las demás siguen. Motivos de rechazo: faltan columnas, valor no numérico, `TicksRequired <= 0`, `RequiredDiskMB <= 0`, memoria o `CreateTick` negativos, nombre con `/ \ : * ? " < > |` o `..`, ruta repetida, o disco lleno.

## Sistema de Archivos → `Almacenamiento/<InstallPath>/<app>/<nombre>_Inodo.json`

```json
{
    "name": "chrome.app",
    "path": "/apps/chrome.app",
    "requiredMemoryMB": 20,
    "requiredDiskMB": 150,
    "priority": 3,
    "ticksRequired": 12,
    "permissions": "rwx",
    "inode": 101,
    "blocks": [0, 1, 2, 3],
    "creationDate": "2026-12-01 08:15:33",
    "lastAccessDate": "2026-12-01 08:15:33"
}
```

Mismos campos y orden que la muestra del profe. Los inodos empiezan en 101. Los bloques de disco son de `blockMB` (40 por defecto) y se dan los primeros libres. `lastAccessDate` se actualiza cuando la app se manda a Ejecución. Los inodos **no se borran** solos: solo con `FileSystem::remove`.

## Sistema de Archivos → `Ejecucion/<nombre>.json` (PCBInput, status NEW)

```json
{ "name": "chrome.app", "requiredMemoryMB": 20, "priority": 3, "ticksRequired": 12, "status": "NEW" }
```

Solo viaja lo que el PCB necesita; inodo, bloques, permisos y fechas se quedan en Almacenamiento. Si ya hay un archivo con ese nombre pendiente, el nuevo se llama `<nombre>_<inodo>.json`. El PCB también acepta `processName` y `memoryRequiredMB` (muestra de firefox del profe).

## PCB → `Ejecucion/<pid>_<nombre>.json` (PCBProcessing, control del proceso)

```json
{
    "pid": 2, "ppid": 1, "name": "chrome.app", "priority": 3,
    "ticksRequired": 12, "ticksRemaining": 12, "requiredMemoryMB": 20,
    "memoryAssignedBlocks": [0, 1, 2, 3, 4],
    "status": "READY", "statusDescription": "", "quantumRemaining": 0
}
```

`statusDescription` y `quantumRemaining` son campos extra del PCB. `memoryAssignedBlocks` es el único campo que escribe la MMU: números de marco de RAM. Este archivo lo modifican el PCB (estado y ticks) y la MMU (`READY`, `WAITING`, `ZOMBIE`, bloques); los cambios de estado de la MMU que no estén permitidos se ignoran.

## PCB → `Asignacion/<pid>_<nombre>.mmu.json` (MMUInput)

```json
{ "pid": 2, "ppid": 1, "name": "chrome.app", "priority": 3, "ticksRemaining": 12, "requiredMemoryMB": 20, "status": "NEW" }
```

La MMU lo lee, lo **borra** y escribe su respuesta en Ejecución.

## Qué campo usa cada módulo

| Campo | Sistema de Archivos | PCB | Round Robin | MMU |
| --- | :-: | :-: | :-: | :-: |
| `name`, `ticksRequired` | guarda | usa | — | — |
| `requiredMemoryMB` | guarda | pasa a la MMU | — | **usa** |
| `priority` | guarda | conserva y pasa | **ignora** | — |
| `requiredDiskMB`, `inode`, `blocks`, `permissions`, fechas | **usa** | — | — | — |
| `pid`, `ppid`, `ticksRemaining`, estados | — | **usa** | solo PIDs | lee estado y ticks |
