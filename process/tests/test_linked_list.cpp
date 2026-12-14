// test_linked_list.cpp - Pruebas de la LISTA ENLAZADA (ListaEnlazada) y de la COLA DE LISTOS (ColaPids).
// Compilar y correr (desde la carpeta process/) con:  make test
//
// Como funciona: cada PROBAR(descripcion, condicion) imprime [OK] si la condicion es verdadera
// y [FAIL] si es falsa. Al final se imprime cuantas salieron bien y cuantas mal.
#include <iostream>
#include <vector>
#include "LinkedList.h"
#include "PidQueue.h"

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

// Funciones que se le pasan a recorrer() en las pruebas
static std::vector<int> visitados;
static void anotarPid(const Proceso& p) { visitados.push_back(p.pid); }
static void subirPrioridad(Proceso& p) { p.prioridad += 10; }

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

    std::cout << "== recorrer (traverse) ==\n";
    {
        ListaEnlazada l;
        visitados.clear();
        l.recorrer(anotarPid);
        PROBAR("recorrer en lista vacia no hace nada ni falla", visitados.empty());

        l.agregarAlFinal(crearProceso(4));
        l.agregarAlFinal(crearProceso(5));
        l.agregarAlFinal(crearProceso(6));
        l.recorrer(anotarPid);
        PROBAR("recorrer visita todos los procesos en orden", visitados == Lista({4, 5, 6}));

        l.recorrer(subirPrioridad);
        PROBAR("recorrer puede modificar cada proceso",
               l.buscarPorPid(4)->prioridad == 11 && l.buscarPorPid(6)->prioridad == 11);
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
