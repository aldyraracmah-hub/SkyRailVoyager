#pragma once
// =====================================================================
//  Queue.h - Queue (FIFO) berbasis Linked List. Dipakai untuk WAITING LIST.
// =====================================================================
#include <vector>

template <class T>
class Queue {
    struct Node { T val; Node* next; };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    size_t n_ = 0;
public:
    Queue() = default;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { while (!empty()) dequeue(); }

    bool   empty() const { return head_ == nullptr; }
    size_t size()  const { return n_; }

    void enqueue(const T& v) {                                         // O(1)
        Node* nd = new Node{v, nullptr};
        if (tail_) tail_->next = nd; else head_ = nd;
        tail_ = nd;
        ++n_;
    }
    T dequeue() {                                                      // O(1)
        Node* t = head_;
        T v = t->val;
        head_ = t->next;
        if (!head_) tail_ = nullptr;
        delete t;
        --n_;
        return v;
    }
    const T& front() const { return head_->val; }

    // ambil elemen PERTAMA (terdepan) yang memenuhi predikat, lalu hapus dari antrean
    template <class Pred>
    bool removeFirstIf(Pred pred, T& out) {                            // O(n)
        Node* prev = nullptr;
        for (Node* c = head_; c; prev = c, c = c->next) {
            if (pred(c->val)) {
                out = c->val;
                if (prev) prev->next = c->next; else head_ = c->next;
                if (c == tail_) tail_ = prev;
                delete c;
                --n_;
                return true;
            }
        }
        return false;
    }

    std::vector<T> toVector() const {   // urutan: terdepan dulu
        std::vector<T> out;
        for (Node* c = head_; c; c = c->next) out.push_back(c->val);
        return out;
    }
};
