#pragma once
// =====================================================================
//  Engine.h - logika aplikasi (tanpa Qt) yang menggabungkan semua struktur data
//
//  Array/Vector : daftar tiket, keranjang
//  Sorting      : Merge Sort / Quick Sort (dipanggil dari GUI)
//  Searching    : Linear & Binary Search
//  Graph        : rute termurah / tercepat (Dijkstra)
//  Tree (BST)   : indeks harga tiket
//  Stack        : undo keranjang
//  Heap / PQ    : antrean pemesanan berprioritas (VIP > Member > Reguler)
//  Queue        : waiting list tiket yang sudah penuh
// =====================================================================
#include <string>
#include <vector>
#include "Models.h"
#include "Graph.h"
#include "Heap.h"
#include "Stack.h"
#include "Queue.h"
#include "BST.h"

enum Prioritas { REGULER = 1, MEMBER = 2, VIP = 3 };
inline std::string namaPrioritas(int p) {
    return p == VIP ? "VIP" : (p == MEMBER ? "Member" : "Reguler");
}

struct CartAction   { bool added; std::string ticketId; };
struct BookingRequest {
    int seq;
    std::string idBooking, nama, tanggal;
    int prioritas;
    int penumpang = 1;
    std::vector<std::string> ticketIds;
};
struct BookingCmp {      // prioritas tinggi dulu; kalau sama -> yang lebih dulu checkout
    bool operator()(const BookingRequest& a, const BookingRequest& b) const {
        if (a.prioritas != b.prioritas) return a.prioritas > b.prioritas;
        return a.seq < b.seq;
    }
};
struct WaitEntry    { std::string idBooking, nama, ticketId; int penumpang = 1; };
struct BookingRecord {
    std::string idBooking, nama, tanggal;
    int prioritas = REGULER;
    int penumpang = 1;
    std::vector<std::string> confirmed, waiting;
    long total = 0;
    bool aktif = true;
};
struct RouteResult {
    bool found = false;
    long total = 0;                 // total biaya (Rp) atau total durasi (menit)
    std::vector<int> path;          // index kota
    std::vector<Ticket> legs;       // tiket terbaik untuk tiap ruas
};

class Engine {
public:
    Engine();

    const std::vector<City>& cities() const { return cities_; }
    const std::string& cityName(int i) const { return cities_[i].nama; }
    // kode bandara (pesawat) / kode stasiun (kereta); jika kosong -> 3 huruf pertama nama kota
    std::string cityCode(int i, bool pesawat) const;
    bool hasAirport(int i) const { return !cities_[i].kodeBandara.empty(); }
    bool hasStation(int i) const { return !cities_[i].kodeStasiun.empty(); }
    std::string terminalName(int i, bool pesawat) const;
    const std::vector<Ticket>& tickets() const { return tickets_; }
    const Ticket* findById(const std::string& id, int* steps = nullptr) const;   // Binary Search
    const PriceTree& tree() const { return tree_; }
    const Graph& graph(bool byPrice) const { return byPrice ? gPrice_ : gDur_; }
    RouteResult route(int from, int to, bool byPrice) const;
    long sumPrice(const std::vector<std::string>& ids) const;

    // konteks pencarian aktif (dipakai saat checkout): tanggal & jumlah penumpang
    void setTravelContext(const std::string& tanggal, int penumpang) { tanggal_ = tanggal; pax_ = penumpang < 1 ? 1 : penumpang; }
    int passengers() const { return pax_; }
    const std::string& travelDate() const { return tanggal_; }

    // ---- keranjang (array) + undo (stack) ----
    bool addToCart(const std::string& id, std::string& msg);
    bool removeFromCart(const std::string& id, std::string& msg);
    bool undo(std::string& msg);
    const std::vector<std::string>& cart() const { return cart_; }
    long cartTotal() const { return sumPrice(cart_) * pax_; }
    std::vector<CartAction> undoView() const { return undo_.toVector(); }

    // ---- pemesanan: priority queue + waiting list (queue) ----
    bool checkout(const std::string& nama, int prioritas, std::string& msg);
    std::vector<BookingRequest> pendingView() const { return pending_.sortedCopy(); }
    bool processNext(std::string& msg);
    std::vector<WaitEntry> waitingView() const { return waiting_.toVector(); }
    const std::vector<BookingRecord>& history() const { return history_; }
    bool cancelBooking(const std::string& idBooking, std::string& msg);

private:
    Ticket* mutableTicket(const std::string& id);
    BookingRecord* findRecord(const std::string& id);
    void eraseFromCart(const std::string& id);

    std::vector<City> cities_;
    std::vector<Ticket> tickets_;            // terurut menurut ID
    Graph gPrice_, gDur_;
    PriceTree tree_;
    std::vector<std::string> cart_;
    Stack<CartAction> undo_;
    Heap<BookingRequest, BookingCmp> pending_;
    Queue<WaitEntry> waiting_;
    std::vector<BookingRecord> history_;
    int seq_ = 0;
    int pax_ = 1;
    std::string tanggal_;
};
