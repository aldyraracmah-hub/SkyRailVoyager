#pragma once
// =====================================================================
//  BST.h - Binary Search Tree untuk indeks HARGA tiket
//  Kunci node = (harga, id). Operasi: insert, in-order, range query,
//  min, max, tinggi pohon, dan cetak struktur pohon.
// =====================================================================
#include <vector>
#include <string>
#include <algorithm>
#include "Models.h"

class PriceTree {
    struct Node {
        Ticket t;
        Node* l = nullptr;
        Node* r = nullptr;
        explicit Node(const Ticket& tk) : t(tk) {}
    };
    Node* root_ = nullptr;
    int count_ = 0;

    static bool lessKey(const Ticket& a, const Ticket& b) {
        if (a.harga != b.harga) return a.harga < b.harga;
        return a.id < b.id;
    }
    static void destroy(Node* n) { if (!n) return; destroy(n->l); destroy(n->r); delete n; }
    static void inorderRec(const Node* n, std::vector<Ticket>& out) {
        if (!n) return;
        inorderRec(n->l, out); out.push_back(n->t); inorderRec(n->r, out);
    }
    // Kunci (harga, id): harga yang SAMA bisa berada di kedua sisi node,
    // karena itu pruning memakai <= dan >= (bukan < dan >).
    static void rangeRec(const Node* n, int lo, int hi, std::vector<Ticket>& out) {
        if (!n) return;
        if (lo <= n->t.harga) rangeRec(n->l, lo, hi, out);         // sisi kiri mungkin masih punya harga >= lo
        if (n->t.harga >= lo && n->t.harga <= hi) out.push_back(n->t);
        if (hi >= n->t.harga) rangeRec(n->r, lo, hi, out);         // sisi kanan mungkin masih punya harga <= hi
    }
    static int heightRec(const Node* n) { return n ? 1 + std::max(heightRec(n->l), heightRec(n->r)) : 0; }
    static void outlineRec(const Node* n, int depth, std::vector<std::string>& lines) {
        if (!n) return;
        outlineRec(n->r, depth + 1, lines);                         // kanan dulu -> pohon "rebah"
        lines.push_back(std::string(depth * 6, ' ') + "|-- " + formatRupiah(n->t.harga) + " [" + n->t.id + "]");
        outlineRec(n->l, depth + 1, lines);
    }
public:
    PriceTree() = default;
    PriceTree(const PriceTree&) = delete;
    PriceTree& operator=(const PriceTree&) = delete;
    ~PriceTree() { destroy(root_); }

    void insert(const Ticket& t) {
        Node* nd = new Node(t);
        ++count_;
        if (!root_) { root_ = nd; return; }
        Node* cur = root_;
        for (;;) {
            if (lessKey(t, cur->t)) { if (cur->l) cur = cur->l; else { cur->l = nd; return; } }
            else                    { if (cur->r) cur = cur->r; else { cur->r = nd; return; } }
        }
    }
    int size()   const { return count_; }
    int height() const { return heightRec(root_); }

    const Ticket* minimum() const { const Node* c = root_; if (!c) return nullptr; while (c->l) c = c->l; return &c->t; }
    const Ticket* maximum() const { const Node* c = root_; if (!c) return nullptr; while (c->r) c = c->r; return &c->t; }

    std::vector<Ticket> inorder() const { std::vector<Ticket> o; inorderRec(root_, o); return o; }
    std::vector<Ticket> range(int lo, int hi) const { std::vector<Ticket> o; rangeRec(root_, lo, hi, o); return o; }
    std::vector<std::string> outline() const { std::vector<std::string> l; outlineRec(root_, 0, l); return l; }

    // ---- data untuk visualisasi (dipakai BstView) ----
    struct NodeLayout {
        std::string label;   // "Rp 500.000 [TK001]"
        int depth;           // tingkat (akar = 0)
        int x;               // urutan in-order (0..n-1) -> posisi horizontal
        int left, right;     // indeks anak di vektor hasil, -1 jika tidak ada
    };
    // Node 0 selalu akar (jika pohon tidak kosong).
    std::vector<NodeLayout> layout() const {
        std::vector<NodeLayout> out;
        int counter = 0;
        layoutRec(root_, 0, counter, out);
        return out;
    }
private:
    static int layoutRec(const Node* n, int depth, int& counter, std::vector<NodeLayout>& out) {
        if (!n) return -1;
        int idx = (int)out.size();
        out.push_back({formatRupiah(n->t.harga) + " [" + n->t.id + "]", depth, 0, -1, -1});
        int l = layoutRec(n->l, depth + 1, counter, out);
        out[idx].x = counter++;                  // in-order: kiri, akar, kanan
        int r = layoutRec(n->r, depth + 1, counter, out);
        out[idx].left = l;
        out[idx].right = r;
        return idx;
    }
};
