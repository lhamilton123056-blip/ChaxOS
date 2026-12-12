// PidQueue.h - Cola FIFO de PIDs hecha con nodos enlazados (cola de listos de Round Robin).
// Guarda solo PIDs: el dueño de los Process es ProcessRegistry.
#ifndef PIDQUEUE_H
#define PIDQUEUE_H

#include <cstddef>
#include <vector>

class PidQueue {
public:
    PidQueue() : head_(nullptr), tail_(nullptr), size_(0) {}
    ~PidQueue() { clear(); }
    PidQueue(const PidQueue&) = delete;
    PidQueue& operator=(const PidQueue&) = delete;

    void push(int pid);                 // al final
    bool pop(int& pid);                 // del frente; false si está vacía
    bool remove(int pid);               // quita un PID de cualquier posición; false si no está
    bool contains(int pid) const;
    void clear();
    std::vector<int> snapshot() const;  // copia del contenido, solo para pruebas/depuración

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

private:
    struct Node { int pid; Node* next; explicit Node(int p) : pid(p), next(nullptr) {} };
    Node* head_;
    Node* tail_;
    std::size_t size_;
};

#endif
