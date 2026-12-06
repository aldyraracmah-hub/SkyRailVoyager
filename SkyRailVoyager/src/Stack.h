#pragma once
// =====================================================================
//  Stack.h - Stack (LIFO) berbasis Linked List. Dipakai untuk UNDO keranjang.
// =====================================================================
#include <vector>

template <class T>
class Stack {
    struct Node { T val; Node* next; };
    Node* head_ = nullptr;
    size_t n_ = 0;
public:
    Stack() = default;
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { clear(); }

    bool   empty() const { return head_ == nullptr; }
    size_t size()  const { return n_; }

    void push(const T& v) { head_ = new Node{v, head_}; ++n_; }       // O(1)
    T pop() {                                                          // O(1)
        Node* t = head_;
        T v = t->val;
        head_ = t->next;
        delete t;
        --n_;
        return v;
    }
    const T& top() const { return head_->val; }
    void clear() { while (head_) pop(); }

    std::vector<T> toVector() const {   // urutan: paling atas dulu
        std::vector<T> out;
        for (Node* c = head_; c; c = c->next) out.push_back(c->val);
        return out;
    }
};
