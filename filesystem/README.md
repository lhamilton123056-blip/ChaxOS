# Sistema de Archivos

## Responsable
Por asignar. Este módulo se creó en la versión 1.0 para completar el flujo del profesor (antes solo existía una simulación de prueba dentro de `process/tests/stubs/`). Que el equipo que lo tenga asignado lo revise, anote aquí su persona de contacto y ajuste el algoritmo de asignación de disco si le tocó uno específico.

## Qué hace (pasos 1 a 3 del flujo)
1. El CSV se deja a mano en `simulacion/Archivos/`.
2. `FileSystem::installFromCsv()` lee cada fila, crea las carpetas de su ruta dentro de `Almacenamiento/` (por ejemplo `Almacenamiento/apps/chrome.app/`), reserva un **inodo** (desde 101) y **bloques de disco**, y guarda `<app>_Inodo.json` con todos los datos. Los archivos permanecen ahí hasta que se eliminen (`FileSystem::remove`).
3. `FileSystem::release(tick)` deja en `Ejecucion/` el `PCBInput.json` (status `NEW`) de cada app cuyo `CreateTick` ya llegó, y actualiza el `lastAccessDate` de su inodo.

Formatos exactos en [docs/formatos_json.md](../docs/formatos_json.md).

## Asignación de disco
El disco (`diskMB`, 1000 por defecto) se divide en bloques de `blockMB` (40). A cada app se le dan los primeros bloques libres (first fit; pueden quedar separados, como en la muestra del profe `"blocks": [10,22,7,80]`) y se anotan en el inodo. Chrome (150 MB) ocupa 4 bloques. Sin bloques libres la fila se rechaza ("disco lleno") y las demás siguen.

## Validaciones del CSV
Columnas buscadas por nombre; admite CRLF, espacios y BOM. Se rechaza (con aviso, sin detener el resto) una fila con columnas faltantes, números inválidos, ticks o disco ≤ 0, memoria o `CreateTick` negativos, nombre inválido (`/ \ : * ? " < > |`, `..`), ruta repetida o disco lleno. Si falta una columna obligatoria o el CSV no existe o está vacío, `installFromCsv()` devuelve `false`.

## Interfaz
```cpp
FileSystem(const FsConfig&);          // csvPath, storageDir, executionDir, diskMB, blockMB, log, clock
bool installFromCsv();                // pasos 1-2
int  release(int nowTick);            // paso 3; devuelve cuántas envió
bool allReleased() const;
bool remove(const std::string& name); // elimina inodo y libera bloques
const std::vector<Inode>& apps() const;  const std::vector<std::string>& errors() const;
```

## Pruebas
```bash
make test_filesystem && ./test_filesystem      # 48 verificaciones
```
Resultado en `docs/evidencia/filesystem/resultado_pruebas.txt`.

## Pendiente
- Nunca se llama a `remove` durante la simulación (no hay una acción de "desinstalar" en el flujo): hoy solo está disponible como función y en las pruebas.
- Los inodos no guardan estado de ejecución; si se quiere reflejar el uso, habría que decidir con el profe qué campo.
