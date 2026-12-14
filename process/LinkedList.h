// LinkedList.h - LISTA ENLAZADA hecha a mano (con nodos y punteros) para guardar procesos.
//
// Una lista enlazada es una fila de "cajitas" (nodos). Cada cajita guarda un Proceso y una
// flecha (puntero) hacia la siguiente cajita. La ultima flecha apunta a nada (nullptr).
//
//   inicio -> [Proceso 2 | ->] -> [Proceso 3 | ->] -> [Proceso 4 | nullptr]
//                                                          ^ final
//
// No se usa std::vector ni std::list: los nodos se crean con "new" y se borran con "delete".
// La lista NO acepta dos procesos con el mismo PID.
#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include <cstddef>
#include <vector>
#include "Process.h"

class ListaEnlazada {
public:
    ListaEnlazada();
    ~ListaEnlazada();                                        // libera todos los nodos
    ListaEnlazada(const ListaEnlazada&) = delete;            // no se permite copiar la lista
    ListaEnlazada& operator=(const ListaEnlazada&) = delete; // (evitaria borrar dos veces lo mismo)

    // Agregar procesos. Devuelven false si el PID ya existe (o si la posicion no es valida).
    bool agregarAlFinal(const Proceso& p);
    bool agregarAlInicio(const Proceso& p);
    bool insertarEn(std::size_t posicion, const Proceso& p);   // posicion de 0 a tamano()

    // Buscar. Devuelven nullptr si no existe. El puntero solo sirve para mirar o modificar
    // el proceso; NO se debe hacer delete sobre el.
    Proceso*       buscarPorPid(int pid);
    const Proceso* buscarPorPid(int pid) const;
    Proceso*       obtenerEn(std::size_t posicion);            // nullptr si la posicion no existe
    const Proceso* obtenerEn(std::size_t posicion) const;

    // Eliminar. Devuelven false si no existe (o si la lista esta vacia).
    bool eliminarPorPid(int pid);
    bool sacarPrimero(Proceso& salida);   // saca el primero y lo copia en "salida"

    // Recorre la lista de inicio a final y le aplica una funcion a cada proceso
    // (en la guia se llama "traverse"). Ejemplo:
    //     void mostrar(const Proceso& p) { std::cout << p.pid << "\n"; }
    //     lista.recorrer(mostrar);
    // La version con "Proceso&" (sin const) permite modificar cada proceso.
    void recorrer(void (*accion)(Proceso&));
    void recorrer(void (*accion)(const Proceso&)) const;

    std::vector<int> pids() const;        // los PIDs en orden, de inicio a final

    void        vaciar();
    std::size_t tamano() const { return tamano_; }
    bool        estaVacia() const { return tamano_ == 0; }

private:
    // Una cajita de la lista
    struct Nodo {
        Proceso dato;
        Nodo*   siguiente;
        explicit Nodo(const Proceso& p) : dato(p), siguiente(nullptr) {}
    };
    Nodo*       inicio_;    // primer nodo
    Nodo*       final_;     // ultimo nodo (para agregar al final sin recorrer todo)
    std::size_t tamano_;
};

#endif
