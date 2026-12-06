#pragma once
// =====================================================================
//  Graph.h - Graph berarah berbobot (adjacency list) + Dijkstra
//  Node = kota, Edge = biaya (Rp) atau durasi (menit)
//  Dijkstra memakai Min-Heap buatan sendiri (Heap.h)
// =====================================================================
#include <vector>
#include <climits>
#include <utility>
#include "Heap.h"

struct Edge { int to; int w; };

struct PathResult {
    bool found = false;
    long total = 0;
    std::vector<int> path;   // urutan index kota dari asal -> tujuan
};

class Graph {
    int n_;
    std::vector<std::vector<Edge>> adj_;

    struct DistCmp {
        bool operator()(const std::pair<long, int>& a, const std::pair<long, int>& b) const {
            return a.first < b.first;      // jarak terkecil = prioritas tertinggi
        }
    };
public:
    explicit Graph(int n = 0) : n_(n), adj_(n) {}

    int size() const { return n_; }
    const std::vector<Edge>& neighbors(int u) const { return adj_[u]; }

    // Jika sisi u->v sudah ada, simpan bobot TERKECIL saja.
    void addEdge(int u, int v, int w) {
        for (Edge& e : adj_[u])
            if (e.to == v) { if (w < e.w) e.w = w; return; }
        adj_[u].push_back({v, w});
    }

    PathResult dijkstra(int s, int t) const {
        const long INF = LONG_MAX / 4;
        std::vector<long> dist(n_, INF);
        std::vector<int> prev(n_, -1);
        Heap<std::pair<long, int>, DistCmp> pq;

        dist[s] = 0;
        pq.push({0, s});
        while (!pq.empty()) {
            std::pair<long, int> cur = pq.pop();
            long d = cur.first;
            int u = cur.second;
            if (d > dist[u]) continue;       // entri usang (lazy deletion)
            if (u == t) break;
            for (const Edge& e : adj_[u]) {
                if (d + e.w < dist[e.to]) {
                    dist[e.to] = d + e.w;
                    prev[e.to] = u;
                    pq.push({dist[e.to], e.to});
                }
            }
        }

        PathResult res;
        if (dist[t] >= INF) return res;
        res.found = true;
        res.total = dist[t];
        for (int v = t; v != -1; v = prev[v]) res.path.insert(res.path.begin(), v);
        return res;
    }
};
