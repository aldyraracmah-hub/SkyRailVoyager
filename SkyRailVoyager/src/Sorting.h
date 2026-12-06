#pragma once
// =====================================================================
//  Sorting.h - Merge Sort (stabil) dan Quick Sort (BUKAN Bubble Sort)
//  cmp(a,b) == true  ->  a harus berada SEBELUM b
// =====================================================================
#include <vector>
#include <utility>

// ---------------------------- MERGE SORT -----------------------------
template <class T, class Cmp>
void mergeSortRec(std::vector<T>& a, std::vector<T>& tmp, int lo, int hi, Cmp& cmp) {
    if (lo >= hi) return;
    int mid = lo + (hi - lo) / 2;
    mergeSortRec(a, tmp, lo, mid, cmp);
    mergeSortRec(a, tmp, mid + 1, hi, cmp);

    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        if (cmp(a[j], a[i])) tmp[k++] = a[j++];   // ambil kanan hanya jika benar2 lebih kecil -> stabil
        else                 tmp[k++] = a[i++];
    }
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi)  tmp[k++] = a[j++];
    for (k = lo; k <= hi; ++k) a[k] = tmp[k];
}

template <class T, class Cmp>
void mergeSort(std::vector<T>& a, Cmp cmp) {
    if (a.size() < 2) return;
    std::vector<T> tmp(a.size());
    mergeSortRec(a, tmp, 0, (int)a.size() - 1, cmp);
}

// ---------------------------- QUICK SORT -----------------------------
template <class T, class Cmp>
void quickSortRec(std::vector<T>& a, int lo, int hi, Cmp& cmp) {
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        std::swap(a[mid], a[hi]);          // pivot = elemen tengah
        T pivot = a[hi];
        int i = lo;
        for (int j = lo; j < hi; ++j)
            if (cmp(a[j], pivot)) { std::swap(a[i], a[j]); ++i; }
        std::swap(a[i], a[hi]);
        // rekursi pada sisi yang lebih kecil -> kedalaman stack O(log n)
        if (i - lo < hi - i) { quickSortRec(a, lo, i - 1, cmp); lo = i + 1; }
        else                 { quickSortRec(a, i + 1, hi, cmp); hi = i - 1; }
    }
}

template <class T, class Cmp>
void quickSort(std::vector<T>& a, Cmp cmp) {
    if (a.size() < 2) return;
    quickSortRec(a, 0, (int)a.size() - 1, cmp);
}
