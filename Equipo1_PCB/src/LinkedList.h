// LinkedList.h - Lista enlazada simple propia (nodos y punteros) de Process.
// No usa std::vector/std::list. Rechaza PIDs duplicados.
#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include <cstddef>
#include <functional>
#include "Process.h"

class LinkedList {
public:
    LinkedList();
    ~LinkedList();
    LinkedList(const LinkedList&) = delete;            // evita doble liberación
    LinkedList& operator=(const LinkedList&) = delete;

    // Inserciones: devuelven false si el PID ya existe (o índice inválido).
    bool pushBack(const Process& p);
    bool pushFront(const Process& p);
    bool insertAt(std::size_t index, const Process& p);  // 0..size()

    // Búsqueda: nullptr si no existe. El puntero es no propietario.
    Process*       findByPid(int pid);
    const Process* findByPid(int pid) const;

    // Eliminación: false si no existe (incluye lista vacía).
    bool removeByPid(int pid);
    bool popFront(Process& out);  // útil para colas; false si está vacía

    // Recorrido en orden desde la cabeza.
    void traverse(const std::function<void(Process&)>& fn);
    void traverse(const std::function<void(const Process&)>& fn) const;

    void        clear();
    std::size_t size() const { return size_; }
    bool        empty() const { return size_ == 0; }

private:
    struct Node {
        Process data;
        Node*   next;
        Node(const Process& p) : data(p), next(nullptr) {}
    };
    Node*       head_;
    Node*       tail_;
    std::size_t size_;
};

#endif
