// test_process_registry.cpp - Pruebas del REGISTRO DE PROCESOS (RegistroProcesos):
// PIDs unicos, cambios de estado permitidos y no permitidos, y borrado.
// Compilar y correr (desde la carpeta process/) con:  make test
#include <iostream>
#include <vector>
#include "ProcessRegistry.h"

static int buenas = 0;
static int malas = 0;

#define PROBAR(descripcion, condicion) \
    do { \
        if (condicion) { ++buenas; std::cout << "[OK]   " << descripcion << "\n"; } \
        else           { ++malas;  std::cout << "[FAIL] " << descripcion << "\n"; } \
    } while (0)

typedef std::vector<int> Lista;

// Crea los datos de entrada de un proceso (nombre, prioridad 1, ticks, memoria)
static DatosEntrada datos(const char* nombre, int ticks, int mb) {
    DatosEntrada d;
    d.nombre = nombre;
    d.prioridad = 1;
    d.ticksRequeridos = ticks;
    d.memoriaMB = mb;
    return d;
}

// Funcion que se le pasa a recorrer() en la prueba
static std::vector<int> visitados;
static void anotarPid(const Proceso& p) { visitados.push_back(p.pid); }

int main() {
    std::cout << "== Registro, PIDs y estados ==\n";
    {
        RegistroProcesos r;
        int a = r.crear(datos("A", 5, 100));
        int b = r.crear(datos("B", 3, 200));
        PROBAR("primer PID es 2 (el 1 es el sistema) y PPID = 1", a == 2 && r.buscar(a)->ppid == 1);
        PROBAR("PIDs unicos y distintos", a != b && r.tamano() == 2);
        PROBAR("proceso nuevo en NUEVO con ticksRestantes == ticksRequeridos",
               r.buscar(a)->estado == Estado::NUEVO && r.buscar(a)->ticksRestantes == 5);
        PROBAR("NUEVO->LISTO OK", r.cambiarEstado(a, Estado::LISTO) == ResultadoCambio::OK);
        PROBAR("el registro refleja LISTO", r.buscar(a)->estado == Estado::LISTO);
        PROBAR("LISTO->EJECUTANDO OK", r.cambiarEstado(a, Estado::EJECUTANDO) == ResultadoCambio::OK);
        PROBAR("EJECUTANDO->LISTO OK (fin de quantum)", r.cambiarEstado(a, Estado::LISTO) == ResultadoCambio::OK);
        PROBAR("LISTO->TERMINADO invalido", r.cambiarEstado(a, Estado::TERMINADO) == ResultadoCambio::CAMBIO_INVALIDO);
        PROBAR("el estado no cambia tras un cambio invalido", r.buscar(a)->estado == Estado::LISTO);
        PROBAR("NUEVO->ESPERANDO agrega 'Memory Pending'",
               r.cambiarEstado(b, Estado::ESPERANDO) == ResultadoCambio::OK &&
               r.buscar(b)->descripcion == "Memory Pending");
        PROBAR("ESPERANDO->LISTO limpia la descripcion",
               r.cambiarEstado(b, Estado::LISTO) == ResultadoCambio::OK && r.buscar(b)->descripcion.empty());
        int n = r.crear(datos("N", 1, 1));
        PROBAR("NUEVO->EJECUTANDO invalido", r.cambiarEstado(n, Estado::EJECUTANDO) == ResultadoCambio::CAMBIO_INVALIDO);
        PROBAR("ZOMBIE->TERMINADO OK",
               r.cambiarEstado(a, Estado::EJECUTANDO) == ResultadoCambio::OK &&
               r.cambiarEstado(a, Estado::ZOMBIE) == ResultadoCambio::OK &&
               r.cambiarEstado(a, Estado::TERMINADO) == ResultadoCambio::OK);
        PROBAR("TERMINADO es el final: ya no cambia", r.cambiarEstado(a, Estado::LISTO) == ResultadoCambio::CAMBIO_INVALIDO);
        PROBAR("cambiarEstado con PID inexistente -> NO_EXISTE", r.cambiarEstado(999, Estado::LISTO) == ResultadoCambio::NO_EXISTE);
        PROBAR("ponerTicksRestantes no baja de 0", r.ponerTicksRestantes(b, -4) && r.buscar(b)->ticksRestantes == 0);
        PROBAR("ponerBloques guarda los bloques", r.ponerBloques(b, Lista({0, 1, 2})) && r.buscar(b)->bloques.size() == 3);

        visitados.clear();
        r.recorrer(anotarPid);
        PROBAR("recorrer visita los procesos del registro en orden de creacion", visitados == r.pids());

        PROBAR("eliminar un proceso existente", r.eliminar(a));
        int c = r.crear(datos("C", 1, 1));
        PROBAR("el PID no se reutiliza despues de eliminar", c != a && c != b);
    }

    std::cout << "\nResultado: " << buenas << " OK, " << malas << " FAIL\n";
    return malas == 0 ? 0 : 1;
}
