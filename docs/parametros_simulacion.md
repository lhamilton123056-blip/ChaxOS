# Parámetros de simulación

Valores por defecto, guardados en `config/simulation_config.json` (los lee `main.cpp`):

| Parámetro | Valor | Significado |
|---|---|---|
| `quantum` | 3 | Ticks que un proceso conserva la CPU antes de volver a la cola |
| `ramMB` | 64 | Tamaño de la RAM |
| `paginaMB` | 4 | Tamaño de página = tamaño de marco (RAM de 16 marcos) |
| `swapPaginas` | 2 | Páginas que caben en el área de swap |

También se pueden cambiar al ejecutar: `chaxos [ruta_csv] [quantum] [simulada]` (`simulada` usa la MMU simulada en lugar de la real).

## Procesos de prueba (`process/data/DatosEntrada.csv`)

| PID | Proceso | Ticks | Memoria | Páginas de 4 MB |
|---|---|---|---|---|
| 2 | chrome | 12 | 20 MB | 5 |
| 3 | firefox | 10 | 25 MB | 7 |
| 4 | spotify | 6 | 10 MB | 3 |
| 5 | discord | 8 | 15 MB | 4 |

Con estos valores chrome + firefox + spotify ocupan 15 de los 16 marcos; discord (4 páginas) no cabe en RAM y el swap de 2 páginas no alcanza, así que espera con "Memory Pending" hasta que spotify termina (tick 22). Si `swapPaginas` es 4 o más, discord entra por swapping desde el principio.

Resultado esperado con quantum 3: terminan spotify (tick 22), chrome (25), firefox (32) y discord (37); la CPU ejecuta 36 ticks (12 + 10 + 6 + 8).
