#pragma once
// =====================================================================
//  Searching.h - Linear Search & Binary Search (lower/upper bound)
// =====================================================================
#include <vector>

// Linear search: kembalikan SEMUA index yang memenuhi predikat. O(n)
template <class T, class Pred>
std::vector<int> linearSearchAll(const std::vector<T>& a, Pred pred) {
    std::vector<int> hasil;
    for (int i = 0; i < (int)a.size(); ++i)
        if (pred(a[i])) hasil.push_back(i);
    return hasil;
}

// Binary search (array HARUS terurut naik menurut kf).
// lowerBoundKey: index pertama dengan kf(a[i]) >= key.  O(log n)
template <class T, class K, class KeyFn>
int lowerBoundKey(const std::vector<T>& a, const K& key, KeyFn kf, int* steps = nullptr) {
    int lo = 0, hi = (int)a.size();
    while (lo < hi) {
        if (steps) ++*steps;
        int mid = lo + (hi - lo) / 2;
        if (kf(a[mid]) < key) lo = mid + 1;
        else                  hi = mid;
    }
    return lo;
}

// upperBoundKey: index pertama dengan kf(a[i]) > key.  O(log n)
template <class T, class K, class KeyFn>
int upperBoundKey(const std::vector<T>& a, const K& key, KeyFn kf, int* steps = nullptr) {
    int lo = 0, hi = (int)a.size();
    while (lo < hi) {
        if (steps) ++*steps;
        int mid = lo + (hi - lo) / 2;
        if (!(key < kf(a[mid]))) lo = mid + 1;
        else                     hi = mid;
    }
    return lo;
}
