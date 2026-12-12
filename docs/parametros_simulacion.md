# Parámetros de simulación

Valores por defecto en `config/simulation_config.json`; cualquier opción de la línea de comandos los reemplaza.

| Parámetro (JSON) | Opción | Defecto | Significado |
| --- | --- | --- | --- |
| `quantum` | `--quantum` | 3 | Ticks seguidos que un proceso puede usar la CPU |
| `ramMB` | `--ram` | 64 | RAM total |
| `frameMB` | `--frame` | 4 | Tamaño de marco/página. 64 / 4 = 16 marcos |
| `diskMB` | `--disk` | 1000 | Disco simulado |
| `blockMB` | `--block` | 40 | Tamaño de bloque de disco. 1000 / 40 = 25 bloques |
| `maxTicks` | `--max-ticks` | 500 | Tope de seguridad |
| `root` | `--root` | `simulacion` | Carpeta con `Archivos/` y donde se generan las demás |
| `csv` | `--csv` | `<root>/Archivos/DatosEntrada.csv` | CSV de procesos |

Todos los números deben ser enteros ≥ 1; `frameMB` no puede ser mayor que `ramMB` ni `blockMB` mayor que `diskMB`.

Códigos de salida de `./chaxos`: **0** terminó bien · **1** error de parámetros o CSV inválido · **2** quedaron procesos sin terminar (piden más RAM de la que hay, o se llegó a `maxTicks`).

Con los valores por defecto y el CSV del profe, discord queda en `WAITING` (necesita 4 marcos y solo hay 1 libre) hasta que termina spotify. Con `--ram 16` chrome y firefox no caben nunca y la simulación lo avisa.
