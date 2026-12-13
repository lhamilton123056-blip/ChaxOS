#include "PidQueue.h"

// Mete un PID al final de la fila.
void ColaPids::agregar(int pid) {
    Nodo* nuevo = new Nodo(pid);
    if (final_ != nullptr) {
        final_->siguiente = nuevo;
    } else {
        frente_ = nuevo;       // estaba vacia
    }
    final_ = nuevo;
    ++tamano_;
}

// Saca el PID que esta al frente y lo guarda en "pid".
bool ColaPids::sacar(int& pid) {
    if (frente_ == nullptr) return false;

    Nodo* primero = frente_;
    pid = primero->pid;
    frente_ = primero->siguiente;
    if (frente_ == nullptr) final_ = nullptr;   // se quedo vacia
    delete primero;
    --tamano_;
    return true;
}

// Quita un PID de cualquier lugar de la fila (por ejemplo, si el proceso se volvio ZOMBIE).
bool ColaPids::quitar(int pid) {
    Nodo* anterior = nullptr;
    Nodo* actual = frente_;
    while (actual != nullptr && actual->pid != pid) {
        anterior = actual;
        actual = actual->siguiente;
    }
    if (actual == nullptr) return false;

    if (anterior != nullptr) {
        anterior->siguiente = actual->siguiente;
    } else {
        frente_ = actual->siguiente;
    }
    if (actual == final_) final_ = anterior;

    delete actual;
    --tamano_;
    return true;
}

bool ColaPids::contiene(int pid) const {
    for (const Nodo* actual = frente_; actual != nullptr; actual = actual->siguiente) {
        if (actual->pid == pid) return true;
    }
    return false;
}

void ColaPids::vaciar() {
    while (frente_ != nullptr) {
        Nodo* siguiente = frente_->siguiente;
        delete frente_;
        frente_ = siguiente;
    }
    final_ = nullptr;
    tamano_ = 0;
}

std::vector<int> ColaPids::copia() const {
    std::vector<int> resultado;
    for (const Nodo* actual = frente_; actual != nullptr; actual = actual->siguiente) {
        resultado.push_back(actual->pid);
    }
    return resultado;
}
