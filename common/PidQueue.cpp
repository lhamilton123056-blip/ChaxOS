#include "PidQueue.h"

void PidQueue::push(int pid) {
    Node* n = new Node(pid);
    if (tail_) tail_->next = n; else head_ = n;
    tail_ = n;
    ++size_;
}

bool PidQueue::pop(int& pid) {
    if (!head_) return false;
    Node* n = head_;
    pid = n->pid;
    head_ = n->next;
    if (!head_) tail_ = nullptr;
    delete n;
    --size_;
    return true;
}

bool PidQueue::remove(int pid) {
    Node* prev = nullptr;
    Node* cur = head_;
    while (cur && cur->pid != pid) { prev = cur; cur = cur->next; }
    if (!cur) return false;
    if (prev) prev->next = cur->next; else head_ = cur->next;
    if (cur == tail_) tail_ = prev;
    delete cur;
    --size_;
    return true;
}

bool PidQueue::contains(int pid) const {
    for (const Node* c = head_; c; c = c->next) if (c->pid == pid) return true;
    return false;
}

void PidQueue::clear() {
    while (head_) { Node* n = head_; head_ = n->next; delete n; }
    tail_ = nullptr;
    size_ = 0;
}

std::vector<int> PidQueue::snapshot() const {
    std::vector<int> v;
    for (const Node* c = head_; c; c = c->next) v.push_back(c->pid);
    return v;
}
