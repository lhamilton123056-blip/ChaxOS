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