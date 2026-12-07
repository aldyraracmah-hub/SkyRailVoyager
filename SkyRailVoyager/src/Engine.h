#pragma once
// =====================================================================
//  Engine.h - logika aplikasi (tanpa Qt) yang menggabungkan semua struktur data
//
//  Array/Vector : daftar tiket, keranjang, peta kursi
//  Sorting      : Merge Sort / Quick Sort (dipanggil dari GUI)
//  Searching    : Linear & Binary Search
//  Graph        : graf kota + Dijkstra berbasis jadwal (time-aware)
//  Tree (BST)   : indeks harga tiket
//  Stack        : undo keranjang
//  Heap / PQ    : antrean pemesanan (VIP > Member > Reguler) & priority queue Dijkstra
//  Queue        : waiting list tiket yang sudah penuh
// =====================================================================
#include <string>
#include <vector>
#include <map>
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

// Peta kursi 2D untuk satu tiket pada satu tanggal.
// Baris = nomor (1..n), kolom = huruf (A..D).
// Sel: 'F' = kosong, 'X' = terisi, 'N' = tidak ada kursi.
struct SeatGrid {
    int rows = 0, cols = 4;
    std::vector<std::vector<char>> cell;
    char at(int r, int c) const { return cell[r][c]; }
    static std::string label(int r, int c) { return std::to_string(r + 1) + char('A' + c); }
    int freeCount() const { int n = 0; for (auto& row : cell) for (char x : row) n += (x == 'F'); return n; }
};

// Kode promo yang memotong harga saat checkout.
struct PromoDef {
    std::string kode;
    std::string judul;
    std::string deskripsi;
    int persen;
    int minPrioritas;
    std::string modeTiket;   // "" = semua moda, "Kereta" / "Pesawat" = khusus moda itu
};
const std::vector<PromoDef>& promoCatalog();
const PromoDef* findPromo(const std::string& kode);            // tidak peka huruf besar/kecil
bool promoBerlaku(const PromoDef& p, const Ticket& t, int prioritas);
long hargaSetelahPromo(const Ticket& t, const PromoDef* p, int prioritas);

struct CartAction { bool added; std::string ticketId; };

struct BookingRequest {
    int seq = 0;
    std::string idBooking, nama, tanggal, kodePromo;
    int prioritas = REGULER;
    int penumpang = 1;
    std::vector<std::string> ticketIds;
    std::map<std::string, std::vector<std::string>> kursiPilihan;
};
struct BookingCmp {      // prioritas tinggi dulu; kalau sama -> yang lebih dulu checkout
    bool operator()(const BookingRequest& a, const BookingRequest& b) const {
        if (a.prioritas != b.prioritas) return a.prioritas > b.prioritas;
        return a.seq < b.seq;
    }
};

struct WaitEntry {
    std::string idBooking, nama, ticketId, tanggal;
    int penumpang = 1;
    int prioritas = REGULER;
    int seq = 0;
    long hargaSatuan = 0;
};

struct BookingRecord {
    std::string idBooking, nama, tanggal, kodePromo;
    int prioritas = REGULER;
    int penumpang = 1;
    std::vector<std::string> confirmed, waiting;
    std::map<std::string, std::vector<std::string>> kursiDapat;   // tiket -> kursi yang didapat
    long total = 0;
    bool aktif = true;
};

// Ringkasan untuk dashboard statistik
struct StatSummary {
    int totalBooking = 0, aktif = 0, dibatalkan = 0;
    int tiketTerkonfirmasi = 0, tiketWaiting = 0;
    long pendapatan = 0;
    int terisiPesawat = 0, kapasitasPesawat = 0;
    int terisiKereta = 0, kapasitasKereta = 0;
    std::vector<std::pair<std::string, int>> rutePopuler;
    int prioritasCount[4] = {0, 0, 0, 0};   // indeks 1 Reguler, 2 Member, 3 VIP
};

struct RouteResult {
    bool found = false;
    long total = 0;                  // biaya (Rp) untuk mode termurah; lama perjalanan (menit) untuk tercepat
    int elapsed = 0;                 // lama perjalanan end-to-end, termasuk tunggu transit (menit)
    std::vector<int> path;           // index kota: asal ... tujuan
    std::vector<Ticket> legs;        // tiket tiap ruas
    std::vector<int> tunggu;         // menit menunggu sebelum tiap ruas
    std::vector<long> depAbs;        // waktu berangkat tiap ruas (menit sejak hari ke-0 00:00)
    std::vector<long> arrAbs;        // waktu tiba tiap ruas (menit sejak hari ke-0 00:00)
};

class Engine {
public:
    Engine();

    const std::vector<City>& cities() const { return cities_; }
    const std::string& cityName(int i) const { return cities_[i].nama; }
    std::string cityCode(int i, bool pesawat) const;
    bool hasAirport(int i) const { return !cities_[i].kodeBandara.empty(); }
    bool hasStation(int i) const { return !cities_[i].kodeStasiun.empty(); }
    std::string terminalName(int i, bool pesawat) const;
    const std::vector<Ticket>& tickets() const { return tickets_; }
    const Ticket* findById(const std::string& id, int* steps = nullptr) const;   // Binary Search
    const PriceTree& tree() const { return tree_; }
    const Graph& graph(bool byPrice) const { return byPrice ? gPrice_ : gDur_; }

    // Rute transit. moda: "" = semua, "Pesawat", atau "Kereta".
    // Hasil optimal: termurah (byPrice) atau tiba paling cepat (!byPrice), dengan jadwal sebenarnya.
    RouteResult route(int from, int to, bool byPrice, const std::string& moda = "", int startMenit = 0) const;
    long sumPrice(const std::vector<std::string>& ids) const;
    long hargaMaksimum() const;
    long hargaMinimum() const;

    // konteks pencarian (tanggal & penumpang dari form pencarian)
    void setTravelContext(const std::string& tanggal, int penumpang);
    int passengers() const { return pax_; }
    const std::string& travelDate() const { return tanggal_; }

    // konteks keranjang: dikunci saat tiket pertama masuk keranjang
    const std::string& cartDate() const { return cart_.empty() ? tanggal_ : cartTanggal_; }
    int cartPassengers() const { return cart_.empty() ? pax_ : cartPax_; }

    // ---- ketersediaan kursi per tiket & tanggal ----
    int kursiTersedia(const std::string& tid, const std::string& tanggal) const;
    SeatGrid seatGrid(const std::string& tid, const std::string& tanggal) const;
    std::vector<std::string> freeSeatLabels(const std::string& tid, const std::string& tanggal) const;
    bool setSeatChoice(const std::string& tid, const std::vector<std::string>& labels, std::string& msg);

    // ---- keranjang (array) + undo (stack) ----
    bool addToCart(const std::string& id, std::string& msg);
    bool removeFromCart(const std::string& id, std::string& msg);
    bool undo(std::string& msg);
    const std::vector<std::string>& cart() const { return cart_; }
    long cartTotal() const { return sumPrice(cart_) * cartPassengers(); }
    long cartTotalWith(const std::string& kodePromo, int prioritas) const;
    bool validatePromo(const std::string& kodePromo, int prioritas, std::string& msg) const;
    std::vector<CartAction> undoView() const { return undo_.toVector(); }

    // ---- pemesanan: priority queue + waiting list (queue) ----
    bool checkout(const std::string& nama, int prioritas, const std::string& kodePromo, std::string& msg);
    std::vector<BookingRequest> pendingView() const { return pending_.sortedCopy(); }
    bool processNext(std::string& msg);
    std::vector<WaitEntry> waitingView() const { return waiting_.toVector(); }
    const std::vector<BookingRecord>& history() const { return history_; }
    bool cancelBooking(const std::string& idBooking, std::string& msg);

    // ---- dashboard & e-ticket ----
    StatSummary statistik() const;
    std::string eTicket(const std::string& idBooking) const;
    bool saveETicket(const std::string& idBooking, const std::string& path, std::string& msg) const;

    // ---- penyimpanan data permanen ----
    bool saveState(const std::string& path, std::string& msg) const;
    bool loadState(const std::string& path, std::string& msg);

private:
    std::string seatKey(const std::string& tid, const std::string& tanggal) const { return tanggal + "#" + tid; }
    Ticket* mutableTicket(const std::string& id);
    BookingRecord* findRecord(const std::string& id);
    void eraseFromCart(const std::string& id);
    SeatGrid& gridFor(const std::string& tid, const std::string& tanggal);
    void syncKursi(const std::string& tid, const std::string& tanggal);
    std::vector<std::string> takeSeats(const std::string& tid, const std::string& tanggal, int pax,
                                       const std::vector<std::string>& preferred);
    void releaseSeats(const std::string& tid, const std::string& tanggal, const std::vector<std::string>& labels);
    void promoteWaiting(const std::string& tid, const std::string& tanggal, std::string& msg);
    void refreshAvailability();

    std::vector<City> cities_;
    std::vector<Ticket> tickets_;             // terurut menurut ID
    std::vector<std::vector<int>> outIdx_;    // tiket keluar dari tiap kota
    Graph gPrice_, gDur_;
    PriceTree tree_;
    std::map<std::string, int> kapasitas_;    // kapasitas kursi per tiket (dari data)
    std::map<std::string, SeatGrid> seats_;   // kunci "tanggal#tiket"
    std::map<std::string, std::vector<std::string>> pilihanKursi_;
    std::vector<std::string> cart_;
    Stack<CartAction> undo_;
    Heap<BookingRequest, BookingCmp> pending_;
    Queue<WaitEntry> waiting_;
    std::vector<BookingRecord> history_;
    int seq_ = 0;
    int pax_ = 1;
    std::string tanggal_;
    std::string cartTanggal_;
    int cartPax_ = 1;
};
