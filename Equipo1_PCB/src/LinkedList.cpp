#include "LinkedList.h"

LinkedList::LinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

LinkedList::~LinkedList() { clear(); }

bool LinkedList::pushBack(const Process& p) {
    if (findByPid(p.pid)) return false;
    Node* n = new Node(p);
    if (tail_) tail_->next = n; else head_ = n;
    tail_ = n;
    ++size_;
    return true;
}

bool LinkedList::pushFront(const Process& p) {
    if (findByPid(p.pid)) return false;
    Node* n = new Node(p);
    n->next = head_;
    head_ = n;
    if (!tail_) tail_ = n;
    ++size_;
    return true;
}

bool LinkedList::insertAt(std::size_t index, const Process& p) {
    if (index > size_) return false;
    if (index == 0) return pushFront(p);
    if (index == size_) return pushBack(p);
    if (findByPid(p.pid)) return false;
    Node* prev = head_;
    for (std::size_t i = 0; i + 1 < index; ++i) prev = prev->next;
    Node* n = new Node(p);
    n->next = prev->next;
    prev->next = n;
    ++size_;
    return true;
}

Process* LinkedList::findByPid(int pid) {
    for (Node* c = head_; c; c = c->next)
        if (c->data.pid == pid) return &c->data;
    return nullptr;
}

const Process* LinkedList::findByPid(int pid) const {
    for (const Node* c = head_; c; c = c->next)
        if (c->data.pid == pid) return &c->data;
    return nullptr;
}

bool LinkedList::removeByPid(int pid) {
    Node* prev = nullptr;
    Node* cur = head_;
    while (cur && cur->data.pid != pid) { prev = cur; cur = cur->next; }
    if (!cur) return false;                 // no existe o lista vacía
    if (prev) prev->next = cur->next; else head_ = cur->next;
    if (cur == tail_) tail_ = prev;         // eliminó el último
    delete cur;
    --size_;
    return true;
}

bool LinkedList::popFront(Process& out) {
    if (!head_) return false;
    Node* n = head_;
    out = n->data;
    head_ = n->next;
    if (!head_) tail_ = nullptr;
    delete n;
    --size_;
    return true;
}

void LinkedList::traverse(const std::function<void(Process&)>& fn) {
    for (Node* c = head_; c; c = c->next) fn(c->data);
}

void LinkedList::traverse(const std::function<void(const Process&)>& fn) const {
    for (const Node* c = head_; c; c = c->next) fn(c->data);
}

void LinkedList::clear() {
    while (head_) {
        Node* n = head_;
        head_ = n->next;
        delete n;
    }
    tail_ = nullptr;
    size_ = 0;
}
