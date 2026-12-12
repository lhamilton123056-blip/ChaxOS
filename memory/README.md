# Equipo 2 — Memoria: paginación y swapping (First Fit)

## Integrantes
- PAUL DANIEL GONZALEZ HERRADA
- SANTIGO MEDINA CAMACHO
- OMAR ISAI NAVA SALDAÑA

## Persona de contacto
- Santiago Medina Camacho (GitHub: `chaxmed2605-glitch`)

## Cómo compilar y ejecutar

Desde la raíz del repositorio (`ChaxOS`) con `g++` (C++17):

### Prueba unitaria / manual
```powershell
g++ -std=c++17 -Wall -Wextra -g3 memory/MemoryManager.cpp memory/tests/test_memory_manager.cpp -o memory/tests/test_memory_manager.exe
.\memory\tests\test_memory_manager.exe
```

### Prueba con Archivos JSON
```powershell
g++ -std=c++17 -Wall -Wextra -g3 memory/MemoryManager.cpp memory/tests/test_memory_manager_json.cpp -o memory/tests/test_memory_manager_json.exe
.\memory\tests\test_memory_manager_json.exe
```

## Algoritmo y decisiones de diseño
### Paginación fija
Cada proceso se divide en páginas del tamaño configurado (pageSize); el número de páginas se calcula redondeando hacia arriba y se registra el desperdicio interno en bytes al asignar.

### Asignación de marcos (First Fit)
Al buscar un marco libre en RAM (o al hacer swap in), se elige el primer marco disponible (Frame 0, 1, 2...) para mantener la lógica directa y predecible.

### Reemplazo / Swapping (FIFO)
Cuando la RAM está llena y se necesita espacio, se desaloja hacia el área de swap la página más antigua cargada en memoria (FIFO). Al acceder a una página que está en swap (accessPage), se realiza swap in hacia un marco libre (o desalojando por FIFO si hace falta).

### Control de capacidad y limpieza
Se valida que la suma de RAM y swap disponibles alcance para el proceso antes de comprometer cambios, y freeProcess libera tanto los marcos en RAM como los slots ocupados en swap.

### Pruebas en JSON sin dependencias externas 
Se implementó un lector ligero en C++17 (test_memory_manager_json.cpp) para leer memory/tests/memory_test_cases.json sin depender de librerías externas.

## Pruebas
### Pruebas en memory/tests/test_memory_manager.cpp
Verifican asignación con cálculo de páginas y desperdicio interno, reemplazo FIFO hacia swap, reasignación con First Fit, restauración con swap in, rechazo cuando no hay capacidad suficiente (RAM + Swap) y liberación completa de recursos.

### Pruebas en JSON (memory/tests/test_memory_manager_json.cpp + memory/tests/memory_test_cases.json)
Ejecutan secuencias configurables de operaciones (alloc, access, free, estado, mapa) y validan los trazos de RAM y swap en consola.

## Integración con el flujo del profesor (versión 1.0)

Además de `MemoryManager`, la carpeta tiene ahora la **MMU** del flujo general: `Mmu.h/.cpp`. La MMU habla con el PCB solo por archivos JSON (carpetas Asignación y Ejecución) y usa `MemoryManager` para asignar marcos con First Fit.

### Qué hace la MMU en cada tick (`Mmu::step`)
1. **Pasos 11 y 13.** Si un proceso de Ejecución está `TERMINATED` o `ZOMBIE`, libera su memoria de inmediato. Si tiene `ticksRemaining = 0` y no está terminado ni es `NEW`, lo marca `ZOMBIE` y libera sus recursos.
2. **Pasos 6 y 7.** Lee `Asignacion/*.mmu.json`, intenta asignar `ceil(requiredMemoryMB / frameMB)` marcos, **borra** el archivo de Asignación y escribe en Ejecución `READY` + `memoryAssignedBlocks` (números de marco). Sin marcos suficientes: `WAITING` con `statusDescription = "Memory Pending"`.
3. **Paso 12.** Reintenta a los procesos `WAITING` (primero el de menor PID).

Casos límite: un proceso de 0 MB queda `READY` sin marcos; uno que pide más que toda la RAM queda `WAITING` con una descripción que lo indica (el simulador detecta que nunca va a caber y termina avisando); un archivo de Asignación ilegible se aparta como `.error`; una petición de un PID que ya no existe se descarta.

Parámetros: `ramMB` y `frameMB` (por defecto 64 y 4, es decir 16 marcos). `Mmu` lanza `std::invalid_argument` si `frameMB < 1` o `ramMB < frameMB`.

### Cambios que se hicieron en `MemoryManager`
- Se agregaron `totalFrames()`, `freeFrames()`, `framesOf(pid)` y `setOutput()` (los mensajes `[ALLOC]`, `[FREE]`... van a donde diga la MMU; por defecto `std::cout`, así que sus pruebas se ven igual).
- **El swapping queda apagado en el flujo** (`swapCapacity = 0`): el profe pide `WAITING` por falta de memoria. Ver [docs/politica_reemplazo.md](../docs/politica_reemplazo.md). El código de swapping FIFO sigue intacto y probado por sus pruebas.

### Pruebas nuevas de la MMU
```bash
make test_memory && ./test_memory        # 32 verificaciones: MemoryManager (First Fit, swap) y Mmu (protocolo por archivos)
make test_memory_manager test_memory_manager_json && ./test_memory_manager && ./test_memory_manager_json   # las pruebas del equipo
```
Resultados en `docs/evidencia/memory/`.

### Pendiente (del equipo)
- Limitación del swapping: con RAM **y** swap llenos a la vez, `accessPage()` no puede traer una página de vuelta (necesita un slot libre para desalojar otra antes de liberar el suyo). No afecta al flujo actual.
- Los mensajes `[ALLOC]` muestran el desperdicio interno en bytes; podrían mostrarse en MB.
