#include "Engine.h"
#include "DataStore.h"
#include "Searching.h"
#include <algorithm>

Engine::Engine() : cities_(cityList()), tickets_(buildTickets()) {
    int n = (int)cities_.size();
    gPrice_ = Graph(n);
    gDur_   = Graph(n);
    for (const Ticket& t : tickets_) {
        gPrice_.addEdge(t.from, t.to, t.harga);    // bobot = harga termurah
        gDur_.addEdge(t.from, t.to, t.durasi);     // bobot = durasi tersingkat
        tree_.insert(t);
    }
}

// ------------------------------------------------------------------
std::string Engine::cityCode(int i, bool pesawat) const {
    const City& c = cities_[i];
    const std::string& k = pesawat ? c.kodeBandara : c.kodeStasiun;
    if (!k.empty()) return k;
    std::string alt = pesawat ? c.kodeStasiun : c.kodeBandara;   // fallback ke jenis lain
    return alt.empty() ? c.nama.substr(0, 3) : alt;
}

std::string Engine::terminalName(int i, bool pesawat) const {
    const City& c = cities_[i];
    const std::string& n = pesawat ? c.bandara : c.stasiun;
    return n.empty() ? c.nama : n;
}

const Ticket* Engine::findById(const std::string& id, int* steps) const {
    auto kf = [](const Ticket& t) { return t.id; };
    int i = lowerBoundKey(tickets_, id, kf, steps);
    if (i < (int)tickets_.size() && tickets_[i].id == id) return &tickets_[i];
    return nullptr;
}

Ticket* Engine::mutableTicket(const std::string& id) {
    return const_cast<Ticket*>(findById(id));
}

long Engine::sumPrice(const std::vector<std::string>& ids) const {
    long s = 0;
    for (const std::string& id : ids) if (const Ticket* t = findById(id)) s += t->harga;
    return s;
}

RouteResult Engine::route(int from, int to, bool byPrice) const {
    RouteResult r;
    PathResult p = graph(byPrice).dijkstra(from, to);
    if (!p.found) return r;
    r.found = true;
    r.total = p.total;
    r.path = p.path;
    // pilih tiket terbaik untuk tiap ruas
    for (size_t i = 0; i + 1 < p.path.size(); ++i) {
        const Ticket* best = nullptr;
        for (const Ticket& t : tickets_) {
            if (t.from != p.path[i] || t.to != p.path[i + 1]) continue;
            if (!best) { best = &t; continue; }
            bool lebihBaik = byPrice ? (t.harga < best->harga)
                                     : (t.durasi < best->durasi ||
                                        (t.durasi == best->durasi && t.harga < best->harga));
            if (lebihBaik) best = &t;
        }
        if (best) r.legs.push_back(*best);
    }
    return r;
}

// ------------------------------------------------------------------ keranjang
void Engine::eraseFromCart(const std::string& id) {
    cart_.erase(std::remove(cart_.begin(), cart_.end(), id), cart_.end());
}

bool Engine::addToCart(const std::string& id, std::string& msg) {
    const Ticket* t = findById(id);
    if (!t) { msg = "Tiket tidak ditemukan."; return false; }
    if (std::find(cart_.begin(), cart_.end(), id) != cart_.end()) {
        msg = "Tiket " + id + " sudah ada di keranjang."; return false;
    }
    cart_.push_back(id);
    undo_.push({true, id});
    msg = "Tiket " + id + " ditambahkan ke keranjang.";
    if (t->kursi == 0) msg += " (Kursi habis - akan masuk waiting list)";
    return true;
}

bool Engine::removeFromCart(const std::string& id, std::string& msg) {
    if (std::find(cart_.begin(), cart_.end(), id) == cart_.end()) {
        msg = "Tiket tidak ada di keranjang."; return false;
    }
    eraseFromCart(id);
    undo_.push({false, id});
    msg = "Tiket " + id + " dihapus dari keranjang.";
    return true;
}

bool Engine::undo(std::string& msg) {
    if (undo_.empty()) { msg = "Tidak ada aksi yang bisa di-undo."; return false; }
    CartAction a = undo_.pop();
    if (a.added) { eraseFromCart(a.ticketId); msg = "Undo: penambahan " + a.ticketId + " dibatalkan."; }
    else         { cart_.push_back(a.ticketId); msg = "Undo: " + a.ticketId + " dikembalikan ke keranjang."; }
    return true;
}

// ------------------------------------------------------------------ pemesanan
bool Engine::checkout(const std::string& nama, int prioritas, std::string& msg) {
    if (cart_.empty()) { msg = "Keranjang masih kosong."; return false; }
    if (nama.empty())  { msg = "Nama penumpang wajib diisi."; return false; }
    BookingRequest req;
    req.seq = ++seq_;
    char buf[16];
    std::snprintf(buf, sizeof buf, "BK%03d", req.seq);
    req.idBooking = buf;
    req.nama = nama;
    req.tanggal = tanggal_;
    req.penumpang = pax_;
    req.prioritas = prioritas;
    req.ticketIds = cart_;
    pending_.push(req);          // masuk Priority Queue (heap)
    cart_.clear();
    undo_.clear();
    msg = "Checkout berhasil. ID Booking: " + req.idBooking + " (prioritas " + namaPrioritas(prioritas) + ")";
    return true;
}

BookingRecord* Engine::findRecord(const std::string& id) {
    for (BookingRecord& r : history_) if (r.idBooking == id) return &r;
    return nullptr;
}

bool Engine::processNext(std::string& msg) {
    if (pending_.empty()) { msg = "Antrean pemesanan kosong."; return false; }
    BookingRequest req = pending_.pop();       // prioritas tertinggi keluar duluan
    BookingRecord rec;
    rec.idBooking = req.idBooking;
    rec.nama = req.nama;
    rec.tanggal = req.tanggal;
    rec.penumpang = req.penumpang;
    rec.prioritas = req.prioritas;
    for (const std::string& tid : req.ticketIds) {
        Ticket* t = mutableTicket(tid);
        if (t && t->kursi >= req.penumpang) {
            t->kursi -= req.penumpang;
            rec.confirmed.push_back(tid);
            rec.total += (long)t->harga * req.penumpang;
        } else {
            rec.waiting.push_back(tid);
            waiting_.enqueue({req.idBooking, req.nama, tid, req.penumpang});   // kursi kurang -> Queue
        }
    }
    history_.push_back(rec);
    msg = "Booking " + rec.idBooking + " (" + rec.nama + ", " + namaPrioritas(rec.prioritas) + ") diproses.\n"
        + "Terkonfirmasi: " + std::to_string(rec.confirmed.size())
        + " tiket | Waiting list: " + std::to_string(rec.waiting.size()) + " tiket";
    return true;
}

bool Engine::cancelBooking(const std::string& idBooking, std::string& msg) {
    BookingRecord* rec = findRecord(idBooking);
    if (!rec)         { msg = "Booking tidak ditemukan."; return false; }
    if (!rec->aktif)  { msg = "Booking sudah dibatalkan."; return false; }
    rec->aktif = false;
    msg = "Booking " + idBooking + " dibatalkan.";

    // hapus entri waiting list milik booking ini
    WaitEntry tmp;
    while (waiting_.removeFirstIf([&](const WaitEntry& e) { return e.idBooking == idBooking; }, tmp)) {}

    // kembalikan kursi, lalu tawarkan ke antrean waiting list (FIFO) selama kursi cukup
    for (const std::string& tid : rec->confirmed) {
        Ticket* t = mutableTicket(tid);
        if (!t) continue;
        t->kursi += rec->penumpang;
        WaitEntry w;
        while (waiting_.removeFirstIf([&](const WaitEntry& e) { return e.ticketId == tid && e.penumpang <= t->kursi; }, w)) {
            BookingRecord* other = findRecord(w.idBooking);
            if (!other) continue;
            other->waiting.erase(std::remove(other->waiting.begin(), other->waiting.end(), tid), other->waiting.end());
            other->confirmed.push_back(tid);
            other->total += (long)t->harga * w.penumpang;
            t->kursi -= w.penumpang;
            msg += "\nWaiting list: " + w.nama + " (" + w.idBooking + ") mendapat kursi " + tid + ".";
        }
    }
    return true;
}
