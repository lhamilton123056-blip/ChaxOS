#include "LinkedList.h"

ListaEnlazada::ListaEnlazada() : inicio_(nullptr), final_(nullptr), tamano_(0) {}

ListaEnlazada::~ListaEnlazada() { vaciar(); }

// Agrega un nodo nuevo al final de la fila.
bool ListaEnlazada::agregarAlFinal(const Proceso& p) {
    if (buscarPorPid(p.pid) != nullptr) return false;   // PID repetido: no se agrega

    Nodo* nuevo = new Nodo(p);
    if (final_ != nullptr) {
        final_->siguiente = nuevo;   // el que era ultimo ahora apunta al nuevo
    } else {
        inicio_ = nuevo;             // la lista estaba vacia: el nuevo es tambien el primero
    }
    final_ = nuevo;
    ++tamano_;
    return true;
}

// Agrega un nodo nuevo al principio de la fila.
bool ListaEnlazada::agregarAlInicio(const Proceso& p) {
    if (buscarPorPid(p.pid) != nullptr) return false;

    Nodo* nuevo = new Nodo(p);
    nuevo->siguiente = inicio_;      // el nuevo apunta al que era primero
    inicio_ = nuevo;
    if (final_ == nullptr) final_ = nuevo;   // lista vacia: tambien es el ultimo
    ++tamano_;
    return true;
}

// Agrega un nodo en una posicion cualquiera (0 = al principio, tamano() = al final).
bool ListaEnlazada::insertarEn(std::size_t posicion, const Proceso& p) {
    if (posicion > tamano_) return false;
    if (posicion == 0) return agregarAlInicio(p);
    if (posicion == tamano_) return agregarAlFinal(p);
    if (buscarPorPid(p.pid) != nullptr) return false;

    // Nos paramos en el nodo anterior a la posicion donde vamos a insertar
    Nodo* anterior = inicio_;
    for (std::size_t i = 0; i + 1 < posicion; ++i) anterior = anterior->siguiente;

    Nodo* nuevo = new Nodo(p);
    nuevo->siguiente = anterior->siguiente;
    anterior->siguiente = nuevo;
    ++tamano_;
    return true;
}

Proceso* ListaEnlazada::buscarPorPid(int pid) {
    for (Nodo* actual = inicio_; actual != nullptr; actual = actual->siguiente) {
        if (actual->dato.pid == pid) return &actual->dato;
    }
    return nullptr;
}

const Proceso* ListaEnlazada::buscarPorPid(int pid) const {
    for (const Nodo* actual = inicio_; actual != nullptr; actual = actual->siguiente) {
        if (actual->dato.pid == pid) return &actual->dato;
    }
    return nullptr;
}

Proceso* ListaEnlazada::obtenerEn(std::size_t posicion) {
    if (posicion >= tamano_) return nullptr;
    Nodo* actual = inicio_;
    for (std::size_t i = 0; i < posicion; ++i) actual = actual->siguiente;
    return &actual->dato;
}

const Proceso* ListaEnlazada::obtenerEn(std::size_t posicion) const {
    if (posicion >= tamano_) return nullptr;
    const Nodo* actual = inicio_;
    for (std::size_t i = 0; i < posicion; ++i) actual = actual->siguiente;
    return &actual->dato;
}

// Quita un nodo de la fila y "recose" las flechas para que no quede un hueco.
bool ListaEnlazada::eliminarPorPid(int pid) {
    Nodo* anterior = nullptr;
    Nodo* actual = inicio_;
    while (actual != nullptr && actual->dato.pid != pid) {
        anterior = actual;
        actual = actual->siguiente;
    }
    if (actual == nullptr) return false;   // no existe (o la lista estaba vacia)

    if (anterior != nullptr) {
        anterior->siguiente = actual->siguiente;   // el anterior salta al que sigue
    } else {
        inicio_ = actual->siguiente;               // borramos el primero
    }
    if (actual == final_) final_ = anterior;       // borramos el ultimo

    delete actual;
    --tamano_;
    return true;
}

// Saca el primer proceso de la fila y lo copia en "salida".
bool ListaEnlazada::sacarPrimero(Proceso& salida) {
    if (inicio_ == nullptr) return false;

    Nodo* primero = inicio_;
    salida = primero->dato;
    inicio_ = primero->siguiente;
    if (inicio_ == nullptr) final_ = nullptr;   // se quedo vacia
    delete primero;
    --tamano_;
    return true;
}

// Visita cada nodo, de inicio a final, y le aplica la funcion que se recibe.
void ListaEnlazada::recorrer(void (*accion)(Proceso&)) {
    for (Nodo* actual = inicio_; actual != nullptr; actual = actual->siguiente) {
        accion(actual->dato);
    }
}

void ListaEnlazada::recorrer(void (*accion)(const Proceso&)) const {
    for (const Nodo* actual = inicio_; actual != nullptr; actual = actual->siguiente) {
        accion(actual->dato);
    }
}

std::vector<int> ListaEnlazada::pids() const {
    std::vector<int> resultado;
    for (const Nodo* actual = inicio_; actual != nullptr; actual = actual->siguiente) {
        resultado.push_back(actual->dato.pid);
    }
    return resultado;
}

// Borra todos los nodos uno por uno.
void ListaEnlazada::vaciar() {
    while (inicio_ != nullptr) {
        Nodo* siguiente = inicio_->siguiente;
        delete inicio_;
        inicio_ = siguiente;
    }
    final_ = nullptr;
    tamano_ = 0;
}
