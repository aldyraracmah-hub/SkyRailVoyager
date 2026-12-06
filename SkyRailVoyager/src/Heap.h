#pragma once
// =====================================================================
//  Heap.h - Binary Heap berbasis array (dipakai sebagai Priority Queue)
//  cmp(a,b) == true  ->  a punya prioritas LEBIH TINGGI dari b
//  Dipakai di: Dijkstra (min-heap jarak) & antrean pemesanan (VIP dulu)
// =====================================================================
#include <vector>
#include <utility>

template <class T, class Cmp>
class Heap {
    std::vector<T> a_;
    Cmp cmp_;

    void siftUp(size_t i) {
        while (i > 0) {
            size_t p = (i - 1) / 2;
            if (cmp_(a_[i], a_[p])) { std::swap(a_[i], a_[p]); i = p; }
            else break;
        }
    }
    void siftDown(size_t i) {
        size_t n = a_.size();
        for (;;) {
            size_t l = 2 * i + 1, r = l + 1, best = i;
            if (l < n && cmp_(a_[l], a_[best])) best = l;
            if (r < n && cmp_(a_[r], a_[best])) best = r;
            if (best == i) break;
            std::swap(a_[i], a_[best]);
            i = best;
        }
    }
public:
    explicit Heap(Cmp c = Cmp()) : cmp_(c) {}

    bool   empty() const { return a_.empty(); }
    size_t size()  const { return a_.size(); }
    const T& top() const { return a_.front(); }

    void push(const T& v) { a_.push_back(v); siftUp(a_.size() - 1); }   // O(log n)

    T pop() {                                                            // O(log n)
        T hasil = a_.front();
        a_.front() = a_.back();
        a_.pop_back();
        if (!a_.empty()) siftDown(0);
        return hasil;
    }

    // salinan terurut (heap asli tidak berubah) -> untuk ditampilkan di GUI
    std::vector<T> sortedCopy() const {
        Heap tmp(*this);
        std::vector<T> out;
        while (!tmp.empty()) out.push_back(tmp.pop());
        return out;
    }
};
