// PidQueue.h - COLA DE LISTOS de Round Robin, hecha tambien con una lista enlazada.
//
// Una cola funciona como la fila de la tortilleria: el primero que llega es el primero que
// sale (FIFO). Aqui se guardan solo PIDs (numeros). Los procesos completos viven en
// RegistroProcesos.
//
//   sale por el frente <- [2] <- [3] <- [4] <- entra por el final
#ifndef PIDQUEUE_H
#define PIDQUEUE_H

#include <cstddef>
#include <vector>

class ColaPids {
public:
    ColaPids() : frente_(nullptr), final_(nullptr), tamano_(0) {}
    ~ColaPids() { vaciar(); }
    ColaPids(const ColaPids&) = delete;
    ColaPids& operator=(const ColaPids&) = delete;

    void agregar(int pid);           // entra al final de la fila
    bool sacar(int& pid);            // sale el del frente; false si la cola esta vacia
    bool quitar(int pid);            // quita un PID de cualquier lugar; false si no estaba
    bool contiene(int pid) const;
    void vaciar();
    std::vector<int> copia() const;  // copia del contenido (para pruebas y para imprimir)

    std::size_t tamano() const { return tamano_; }
    bool estaVacia() const { return tamano_ == 0; }

private:
    struct Nodo {
        int   pid;
        Nodo* siguiente;
        explicit Nodo(int p) : pid(p), siguiente(nullptr) {}
    };
    Nodo*       frente_;   // el siguiente en salir
    Nodo*       final_;    // el ultimo que entro
    std::size_t tamano_;
};

#endif
