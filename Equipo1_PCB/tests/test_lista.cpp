// test_lista.cpp - Pruebas de la lista enlazada, el registro de procesos y la cola de listos.
// Compilar y correr con:  make test
//
// Como funciona: cada PROBAR(descripcion, condicion) imprime [OK] si la condicion es verdadera
// y [FAIL] si es falsa. Al final se imprime cuantas salieron bien y cuantas mal.
#include <iostream>
#include <vector>
#include "LinkedList.h"
#include "PidQueue.h"
#include "ProcessRegistry.h"

static int buenas = 0;
static int malas = 0;

#define PROBAR(descripcion, condicion) \
    do { \
        if (condicion) { ++buenas; std::cout << "[OK]   " << descripcion << "\n"; } \
        else           { ++malas;  std::cout << "[FAIL] " << descripcion << "\n"; } \
    } while (0)

typedef std::vector<int> Lista;   // atajo para escribir listas de PIDs: Lista({1,2,3})

// Crea un proceso de prueba con el PID que se pida
static Proceso crearProceso(int pid) {
    Proceso p;
    p.pid = pid;
    p.ppid = 1;
    p.nombre = "p" + std::to_string(pid);
    p.prioridad = 1;
    p.ticksRequeridos = 10;
    p.ticksRestantes = 10;
    p.memoriaMB = 16;
    p.estado = Estado::NUEVO;
    p.quantumRestante = 0;
    return p;
}

// Crea los datos de entrada de un proceso (nombre, prioridad 1, ticks, memoria)
static DatosEntrada datos(const char* nombre, int ticks, int mb) {
    DatosEntrada d;
    d.nombre = nombre;
    d.prioridad = 1;
    d.ticksRequeridos = ticks;
    d.memoriaMB = mb;
    return d;
}

int main() {
    std::cout << "== Lista vacia ==\n";
    {
        ListaEnlazada l;
        PROBAR("lista nueva vacia, tamano 0", l.estaVacia() && l.tamano() == 0);
        PROBAR("eliminar en lista vacia devuelve false sin error", !l.eliminarPorPid(1));
        PROBAR("buscar en lista vacia devuelve nullptr", l.buscarPorPid(1) == nullptr);
        Proceso salida;
        PROBAR("sacarPrimero en lista vacia devuelve false", !l.sacarPrimero(salida));
        l.vaciar();
        PROBAR("vaciar en lista vacia es seguro", l.tamano() == 0);
    }

    std::cout << "== Insercion y recorrido ==\n";
    {
        ListaEnlazada l;
        l.agregarAlFinal(crearProceso(1));
        l.agregarAlFinal(crearProceso(2));
        l.agregarAlFinal(crearProceso(3));
        PROBAR("recorrido en orden 1,2,3", l.pids() == Lista({1, 2, 3}));
        l.agregarAlInicio(crearProceso(0));
        PROBAR("agregarAlInicio -> 0,1,2,3", l.pids() == Lista({0, 1, 2, 3}));
        PROBAR("insertarEn medio -> 0,1,9,2,3", l.insertarEn(2, crearProceso(9)) && l.pids() == Lista({0, 1, 9, 2, 3}));
        PROBAR("insertarEn posicion invalida falla", !l.insertarEn(99, crearProceso(50)));
        PROBAR("tamano 5", l.tamano() == 5);
    }

    std::cout << "== Busqueda ==\n";
    {
        ListaEnlazada l;
        l.agregarAlFinal(crearProceso(1));
        l.agregarAlFinal(crearProceso(2));
        PROBAR("PID existente encontrado", l.buscarPorPid(2) != nullptr && l.buscarPorPid(2)->nombre == "p2");
        PROBAR("PID inexistente -> nullptr", l.buscarPorPid(77) == nullptr);
    }

    std::cout << "== PID duplicado ==\n";
    {
        ListaEnlazada l;
        l.agregarAlFinal(crearProceso(1));
        PROBAR("agregarAlFinal duplicado rechazado", !l.agregarAlFinal(crearProceso(1)));
        PROBAR("agregarAlInicio duplicado rechazado", !l.agregarAlInicio(crearProceso(1)));
        PROBAR("insertarEn duplicado rechazado", !l.insertarEn(1, crearProceso(1)));
        PROBAR("tamano sigue en 1", l.tamano() == 1);
    }

    std::cout << "== Eliminacion ==\n";
    {
        ListaEnlazada l;
        for (int i = 1; i <= 4; ++i) l.agregarAlFinal(crearProceso(i));
        PROBAR("eliminar primero", l.eliminarPorPid(1) && l.pids() == Lista({2, 3, 4}));
        PROBAR("eliminar intermedio", l.eliminarPorPid(3) && l.pids() == Lista({2, 4}));
        PROBAR("eliminar ultimo", l.eliminarPorPid(4) && l.pids() == Lista({2}));
        PROBAR("agregarAlFinal tras eliminar el ultimo enlaza bien", l.agregarAlFinal(crearProceso(5)) && l.pids() == Lista({2, 5}));
        PROBAR("eliminar hasta vaciar", l.eliminarPorPid(2) && l.eliminarPorPid(5) && l.estaVacia());
        PROBAR("lista usable despues de vaciarse", l.agregarAlFinal(crearProceso(8)) && l.pids() == Lista({8}));
        PROBAR("eliminar inexistente -> false", !l.eliminarPorPid(1234));
    }

    std::cout << "== sacarPrimero / vaciar ==\n";
    {
        ListaEnlazada l;
        l.agregarAlFinal(crearProceso(1));
        l.agregarAlFinal(crearProceso(2));
        Proceso salida;
        PROBAR("sacarPrimero devuelve la cabeza", l.sacarPrimero(salida) && salida.pid == 1 && l.tamano() == 1);
        l.vaciar();
        PROBAR("vaciar deja la lista vacia", l.estaVacia());
    }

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
        PROBAR("eliminar un proceso existente", r.eliminar(a));
        int c = r.crear(datos("C", 1, 1));
        PROBAR("el PID no se reutiliza despues de eliminar", c != a && c != b);
    }

    std::cout << "== ColaPids (cola de listos) ==\n";
    {
        ColaPids q;
        int x = 0;
        PROBAR("cola vacia: sacar falla", !q.sacar(x) && q.estaVacia());
        q.agregar(5);
        q.agregar(6);
        q.agregar(7);
        PROBAR("FIFO: sale el 5", q.sacar(x) && x == 5);
        PROBAR("quitar del medio", q.quitar(6) && q.copia() == Lista({7}));
        PROBAR("quitar inexistente -> false", !q.quitar(99));
        q.agregar(8);
        PROBAR("agregar despues de quitar enlaza bien", q.copia() == Lista({7, 8}) && q.contiene(8));
        q.vaciar();
        PROBAR("vaciar", q.estaVacia());
    }

    std::cout << "\nResultado: " << buenas << " OK, " << malas << " FAIL\n";
    return malas == 0 ? 0 : 1;
}
