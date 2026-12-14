# Equipo 1 — CPU y planificación Round Robin

## Alcance

Este equipo implementa exclusivamente el planificador de CPU mediante **Round Robin**. No administra memoria ni crea, destruye o registra procesos.

## Archivos

| Archivo | Responsabilidad |
|---|---|
| `SchedulerRR.h / SchedulerRR.cpp` | Cola READY, ejecución por quantum, cambios de estado y estadísticas |
| `tests/test_scheduler_rr.cpp` | Pruebas automáticas sin librerías externas |
| `tests/demo_cpu.cpp` | Demostración en consola |
| `tests/cpu_test_cases.json` | Casos documentados |
| `tests/support/common/` | Contrato mínimo provisional para probar CPU aislada |
| `build_cpu.bat` | Compila y ejecuta las pruebas en Windows con g++ |

## Compilar y probar en Windows

Requiere tener `g++` disponible en el PATH (por ejemplo, mediante MinGW-w64 o MSYS2).

Desde la raíz del repositorio:

```powershell
.\cpu\build_cpu.bat
```

También se puede compilar manualmente:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Icpu/tests/support -I. cpu/SchedulerRR.cpp cpu/tests/test_scheduler_rr.cpp -o test_scheduler_rr.exe
.\test_scheduler_rr.exe

g++ -std=c++17 -Wall -Wextra -pedantic -Icpu/tests/support -I. cpu/SchedulerRR.cpp cpu/tests/demo_cpu.cpp -o demo_cpu.exe
.\demo_cpu.exe 2
```

En Linux:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Icpu/tests/support -I. cpu/SchedulerRR.cpp cpu/tests/test_scheduler_rr.cpp -o test_scheduler_rr
./test_scheduler_rr
```

## Integración con el resto del proyecto

`SchedulerRR` utiliza únicamente los campos `pid`, `remainingTime` y `state` de `Process`, además del enum `ProcessState`.

Los archivos `cpu/tests/support/common/Process.h` y `ProcessState.h` son **stubs de prueba** para que el Equipo 1 pueda compilar sin esperar a que el Equipo 3 complete `common/`. No se deben copiar encima de `common/` ni usar como contrato definitivo.

Cuando el Equipo 3 entregue sus archivos reales en `common/`, la compilación integrada debe usar esos headers reales y retirar `-Icpu/tests/support` de la orden de compilación. La interfaz pública de `SchedulerRR` no necesita cambiar si se respeta el contrato indicado.

## Interfaz principal

```cpp
SchedulerRR(int quantum);
bool addReady(Process* p);
Process* runNextSlice();
bool hasReady() const;
int readyCount() const;
```

El quantum debe ser mayor que cero. `addReady` rechaza punteros nulos, procesos sin tiempo restante y PID que ya estén en la cola. `runNextSlice` ejecuta un turno y devuelve el proceso actualizado; devuelve `nullptr` si la cola está vacía.

## Funcionamiento

1. `addReady` cambia el proceso a `READY` y lo coloca al final de la cola.
2. `runNextSlice` extrae el primer proceso y lo cambia a `RUNNING`.
3. Ejecuta `min(quantum, remainingTime)` unidades de tiempo.
4. Los procesos que permanecen en READY acumulan ese intervalo como tiempo de espera.
5. Si el proceso termina, pasa a `FINISHED`; de lo contrario, vuelve al final de READY.
6. El planificador registra tiempo de espera, ejecución, llegada y finalización por PID.

La cola almacena punteros no propietarios: el módulo no libera memoria ni destruye procesos.

## Pruebas cubiertas

Las pruebas comprueban alternancia, quantum 1, quantum mayor que la duración, finalización dentro del quantum, cola vacía, entradas inválidas, cambios de estado y llegada tardía de procesos.
