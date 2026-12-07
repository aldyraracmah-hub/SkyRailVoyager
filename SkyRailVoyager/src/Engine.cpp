#include "Engine.h"
#include "DataStore.h"
#include "Searching.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>

namespace {
constexpr int    MIN_TRANSIT = 45;          // waktu sambung minimal di transit (menit)
constexpr long   HORIZON     = 3 * 1440;    // rute dicari sampai 3 hari ke depan
constexpr size_t MAX_LABELS  = 400000;      // batas aman jumlah label Dijkstra

// "12C" -> baris 11, kolom 2. False jika di luar peta.
bool parseLabel(const std::string& l, const SeatGrid& g, int& r, int& c) {
    if (l.size() < 2) return false;
    c = l.back() - 'A';
    try { r = std::stoi(l.substr(0, l.size() - 1)) - 1; } catch (...) { return false; }
    return r >= 0 && r < g.rows && c >= 0 && c < g.cols;
}

std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> o;
    if (s.empty()) return o;
    std::string cur;
    for (char ch : s) {
        if (ch == d) { o.push_back(cur); cur.clear(); }
        else cur += ch;
    }
    o.push_back(cur);
    return o;
}

std::string joinComma(const std::vector<std::string>& v) {
    std::string o;
    for (size_t i = 0; i < v.size(); ++i) { if (i) o += ','; o += v[i]; }
    return o;
}

std::string upper(std::string s) {
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}

// peta kursi baru untuk kapasitas cap (4 kolom, baris = ceil(cap/4))
SeatGrid buildGrid(int cap) {
    SeatGrid g;
    g.rows = std::max(1, (cap + 3) / 4);
    g.cols = 4;
    g.cell.assign(g.rows, std::vector<char>(g.cols, 'N'));
    for (int r = 0; r < g.rows; ++r)
        for (int c = 0; c < g.cols; ++c)
            if (r * g.cols + c < cap) g.cell[r][c] = 'F';
    return g;
}
}

// ------------------------------------------------------------------ promo
const std::vector<PromoDef>& promoCatalog() {
    static const std::vector<PromoDef> daftar = {
        {"KERETA20", "Diskon 20% Kereta",  "Potongan 20% untuk semua tiket kereta api.",           20, REGULER, "Kereta"},
        {"MEMBER10", "Diskon 10% Member",  "Potongan 10% untuk semua tiket. Khusus Member & VIP.", 10, MEMBER,  ""},
        {"VIP15",    "Diskon 15% VIP",     "Potongan 15% untuk semua tiket. Khusus pemesan VIP.",  15, VIP,     ""},
    };
    return daftar;
}

const PromoDef* findPromo(const std::string& kode) {
    std::string k = upper(kode);
    for (const PromoDef& p : promoCatalog()) if (p.kode == k) return &p;
    return nullptr;
}

bool promoBerlaku(const PromoDef& p, const Ticket& t, int prioritas) {
    return (p.modeTiket.empty() || t.mode == p.modeTiket) && prioritas >= p.minPrioritas;
}

long hargaSetelahPromo(const Ticket& t, const PromoDef* p, int prioritas) {
    if (!p || !promoBerlaku(*p, t, prioritas)) return t.harga;
    return t.harga - (long)t.harga * p->persen / 100;
}

// ------------------------------------------------------------------ data
Engine::Engine() : cities_(cityList()), tickets_(buildTickets()) {
    int n = (int)cities_.size();
    gPrice_ = Graph(n);
    gDur_   = Graph(n);
    outIdx_.assign(n, {});
    for (int i = 0; i < (int)tickets_.size(); ++i) {
        const Ticket& t = tickets_[i];
        gPrice_.addEdge(t.from, t.to, t.harga);
        gDur_.addEdge(t.from, t.to, t.durasi);
        outIdx_[t.from].push_back(i);
        tree_.insert(t);
        kapasitas_[t.id] = t.kursi;          // kursi di data = kapasitas total
    }
}

long Engine::hargaMaksimum() const {
    long m = 0;
    for (const Ticket& t : tickets_) m = std::max(m, (long)t.harga);
    return m;
}

long Engine::hargaMinimum() const {
    long m = -1;
    for (const Ticket& t : tickets_) if (m < 0 || t.harga < m) m = t.harga;
    return m < 0 ? 0 : m;
}

std::string Engine::cityCode(int i, bool pesawat) const {
    const City& c = cities_[i];
    const std::string& k = pesawat ? c.kodeBandara : c.kodeStasiun;
    if (!k.empty()) return k;
    std::string alt = pesawat ? c.kodeStasiun : c.kodeBandara;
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

// ------------------------------------------------------------------ konteks & kursi per tanggal
void Engine::setTravelContext(const std::string& tanggal, int penumpang) {
    tanggal_ = tanggal;
    pax_ = penumpang < 1 ? 1 : penumpang;
    refreshAvailability();
}

// kursi tampilan = kursi pada tanggal pencarian aktif
void Engine::refreshAvailability() {
    for (Ticket& t : tickets_) t.kursi = kursiTersedia(t.id, tanggal_);
}

int Engine::kursiTersedia(const std::string& tid, const std::string& tanggal) const {
    auto it = seats_.find(seatKey(tid, tanggal));
    if (it != seats_.end()) return it->second.freeCount();
    auto k = kapasitas_.find(tid);
    return k == kapasitas_.end() ? 0 : k->second;
}

SeatGrid Engine::seatGrid(const std::string& tid, const std::string& tanggal) const {
    auto it = seats_.find(seatKey(tid, tanggal));
    if (it != seats_.end()) return it->second;
    auto k = kapasitas_.find(tid);
    return buildGrid(k == kapasitas_.end() ? 0 : k->second);
}

std::vector<std::string> Engine::freeSeatLabels(const std::string& tid, const std::string& tanggal) const {
    std::vector<std::string> o;
    SeatGrid g = seatGrid(tid, tanggal);
    for (int r = 0; r < g.rows; ++r)
        for (int c = 0; c < g.cols; ++c)
            if (g.cell[r][c] == 'F') o.push_back(SeatGrid::label(r, c));
    return o;
}

SeatGrid& Engine::gridFor(const std::string& tid, const std::string& tanggal) {
    std::string key = seatKey(tid, tanggal);
    auto it = seats_.find(key);
    if (it != seats_.end()) return it->second;
    auto k = kapasitas_.find(tid);
    return seats_[key] = buildGrid(k == kapasitas_.end() ? 0 : k->second);
}

// kursi di tabel = sel kosong pada tanggal aktif; tanggal lain tidak mengubah tampilan
void Engine::syncKursi(const std::string& tid, const std::string& tanggal) {
    if (tanggal != tanggal_) return;
    if (Ticket* t = mutableTicket(tid)) t->kursi = gridFor(tid, tanggal).freeCount();
}

// pakai pilihan kursi bila valid dan kosong; jika tidak, kursi kosong pertama (atas ke bawah)
std::vector<std::string> Engine::takeSeats(const std::string& tid, const std::string& tanggal, int pax,
                                           const std::vector<std::string>& preferred) {
    std::vector<std::string> out;
    if (pax <= 0) return out;
    SeatGrid& g = gridFor(tid, tanggal);

    auto pilihanValid = [&]() {
        if ((int)preferred.size() != pax) return false;
        std::set<std::string> unik;
        for (const std::string& l : preferred) {
            int r, c;
            if (!parseLabel(l, g, r, c) || g.cell[r][c] != 'F' || !unik.insert(l).second) return false;
        }
        return true;
    };

    if (pilihanValid()) {
        out = preferred;
    } else {
        for (int r = 0; r < g.rows && (int)out.size() < pax; ++r)
            for (int c = 0; c < g.cols && (int)out.size() < pax; ++c)
                if (g.cell[r][c] == 'F') out.push_back(SeatGrid::label(r, c));
        if ((int)out.size() < pax) return {};
    }
    for (const std::string& l : out) {
        int r, c;
        parseLabel(l, g, r, c);
        g.cell[r][c] = 'X';
    }
    syncKursi(tid, tanggal);
    return out;
}

void Engine::releaseSeats(const std::string& tid, const std::string& tanggal, const std::vector<std::string>& labels) {
    SeatGrid& g = gridFor(tid, tanggal);
    for (const std::string& l : labels) {
        int r, c;
        if (parseLabel(l, g, r, c) && g.cell[r][c] == 'X') g.cell[r][c] = 'F';
    }
    syncKursi(tid, tanggal);
}

bool Engine::setSeatChoice(const std::string& tid, const std::vector<std::string>& labels, std::string& msg) {
    if (std::find(cart_.begin(), cart_.end(), tid) == cart_.end()) { msg = "Tiket belum ada di keranjang."; return false; }
    if ((int)labels.size() != cartPassengers()) {
        msg = "Pilih tepat " + std::to_string(cartPassengers()) + " kursi (sesuai jumlah penumpang).";
        return false;
    }
    SeatGrid g = seatGrid(tid, cartDate());
    std::set<std::string> unik;
    for (const std::string& l : labels) {
        int r, c;
        if (!parseLabel(l, g, r, c) || g.cell[r][c] != 'F') { msg = "Kursi " + l + " tidak tersedia."; return false; }
        if (!unik.insert(l).second) { msg = "Kursi " + l + " dipilih dua kali."; return false; }
    }
    pilihanKursi_[tid] = labels;
    msg = "Kursi dipilih: " + joinComma(labels);
    return true;
}

// ------------------------------------------------------------------ rute: Dijkstra berbasis jadwal
// Label = (kota, waktu tiba, biaya). Dari kota tiba, transit siap setelah MIN_TRANSIT menit.
// Dari setiap tiket, keberangkatan yang dipakai adalah yang paling cepat setelah waktu siap
// (tiket harian berulang). Dijkstra memakai antrean prioritas (Heap) dan label Pareto per kota
// (biaya dan waktu tiba), sehingga hasil termurah/tercepat adalah yang optimal.
RouteResult Engine::route(int from, int to, bool byPrice, const std::string& moda, int startMenit) const {
    RouteResult r;
    const int n = (int)cities_.size();
    if (from < 0 || to < 0 || from >= n || to >= n || from == to) return r;

    struct Label { long cost, arr, dep; int city, ticket, parent; };
    struct Item  { long cost, arr; int idx; };
    struct ItemCmp {
        bool operator()(const Item& a, const Item& b) const {
            if (a.cost != b.cost) return a.cost < b.cost;
            return a.arr < b.arr;
        }
    };

    const long mulai = startMenit;
    const long batas = mulai + HORIZON;
    const long arrAwal = mulai - MIN_TRANSIT;             // asal: siap berangkat tepat pada startMenit
    const long costAwal = byPrice ? 0 : arrAwal;

    std::vector<Label> lab;
    std::vector<std::vector<std::pair<long, long>>> settled(n);   // (biaya, tiba) yang sudah final per kota
    Heap<Item, ItemCmp> pq;
    lab.push_back({costAwal, arrAwal, mulai, from, -1, -1});
    pq.push({costAwal, arrAwal, 0});

    int found = -1;
    while (!pq.empty() && lab.size() < MAX_LABELS) {
        Item it = pq.pop();
        const Label L = lab[it.idx];

        bool dominated = false;
        for (const auto& s : settled[L.city])
            if (s.first <= L.cost && s.second <= L.arr) { dominated = true; break; }
        if (dominated) continue;
        settled[L.city].push_back({L.cost, L.arr});

        if (L.city == to) { found = it.idx; break; }

        const long siap = L.arr + MIN_TRANSIT;
        const long jamSiap = ((siap % 1440) + 1440) % 1440;
        for (int ti : outIdx_[L.city]) {
            const Ticket& t = tickets_[ti];
            if (!moda.empty() && t.mode != moda) continue;
            const long tunggu = ((t.berangkat - jamSiap) % 1440 + 1440) % 1440;
            const long dep = siap + tunggu;
            const long arr = dep + t.durasi;
            if (arr > batas) continue;
            const long cost = byPrice ? L.cost + t.harga : arr;
            lab.push_back({cost, arr, dep, t.to, ti, it.idx});
            pq.push({cost, arr, (int)lab.size() - 1});
        }
    }

    if (found < 0) return r;

    std::vector<int> chain;
    for (int k = found; k >= 0 && lab[k].parent >= 0; k = lab[k].parent) chain.push_back(k);
    std::reverse(chain.begin(), chain.end());

    r.found = true;
    r.path.push_back(from);
    long prevArr = mulai;
    for (int k : chain) {
        const Label& L = lab[k];
        r.path.push_back(L.city);
        r.legs.push_back(tickets_[L.ticket]);
        r.tunggu.push_back((int)(L.dep - prevArr));
        r.depAbs.push_back(L.dep);
        r.arrAbs.push_back(L.arr);
        prevArr = L.arr;
    }
    r.elapsed = (int)(lab[found].arr - mulai);
    r.total   = byPrice ? lab[found].cost : r.elapsed;
    return r;
}

// ------------------------------------------------------------------ keranjang
void Engine::eraseFromCart(const std::string& id) {
    cart_.erase(std::remove(cart_.begin(), cart_.end(), id), cart_.end());
    pilihanKursi_.erase(id);
    if (cart_.empty()) cartTanggal_.clear();
}

bool Engine::addToCart(const std::string& id, std::string& msg) {
    const Ticket* t = findById(id);
    if (!t) { msg = "Tiket tidak ditemukan."; return false; }
    if (std::find(cart_.begin(), cart_.end(), id) != cart_.end()) {
        msg = "Tiket " + id + " sudah ada di keranjang."; return false;
    }
    if (cart_.empty()) {                               // tiket pertama mengunci tanggal & jumlah penumpang
        cartTanggal_ = tanggal_;
        cartPax_ = pax_;
    } else if (tanggal_ != cartTanggal_ || pax_ != cartPax_) {
        msg = "Keranjang berisi tiket untuk " + cartTanggal_ + " (" + std::to_string(cartPax_) +
              " penumpang). Kosongkan keranjang atau selesaikan pesanan dulu untuk mengubah tanggal atau jumlah penumpang.";
        return false;
    }
    cart_.push_back(id);
    undo_.push({true, id});
    msg = "Tiket " + id + " ditambahkan ke keranjang.";
    if (kursiTersedia(id, cartTanggal_) == 0) msg += " (Kursi habis untuk tanggal ini - akan masuk waiting list)";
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
    if (a.added) {
        eraseFromCart(a.ticketId);
        msg = "Undo: penambahan " + a.ticketId + " dibatalkan.";
    } else {
        if (cart_.empty()) { cartTanggal_ = tanggal_; cartPax_ = pax_; }
        else if (tanggal_ != cartTanggal_ || pax_ != cartPax_) {
            msg = "Undo tidak bisa: tanggal atau jumlah penumpang sudah berbeda dengan keranjang.";
            return false;
        }
        cart_.push_back(a.ticketId);
        msg = "Undo: " + a.ticketId + " dikembalikan ke keranjang.";
    }
    return true;
}

long Engine::cartTotalWith(const std::string& kodePromo, int prioritas) const {
    const PromoDef* p = kodePromo.empty() ? nullptr : findPromo(kodePromo);
    long s = 0;
    for (const std::string& id : cart_) if (const Ticket* t = findById(id)) s += hargaSetelahPromo(*t, p, prioritas);
    return s * cartPassengers();
}

bool Engine::validatePromo(const std::string& kodePromo, int prioritas, std::string& msg) const {
    if (kodePromo.empty()) return true;
    const PromoDef* p = findPromo(kodePromo);
    if (!p) { msg = "Kode promo \"" + kodePromo + "\" tidak dikenal."; return false; }
    for (const std::string& id : cart_) {
        const Ticket* t = findById(id);
        if (t && promoBerlaku(*p, *t, prioritas)) return true;
    }
    msg = "Kode promo " + p->kode + " tidak berlaku untuk tiket atau kelas keanggotaan yang dipilih.";
    return false;
}

// ------------------------------------------------------------------ pemesanan
bool Engine::checkout(const std::string& nama, int prioritas, const std::string& kodePromo, std::string& msg) {
    if (cart_.empty()) { msg = "Keranjang masih kosong."; return false; }
    if (nama.empty())  { msg = "Nama penumpang wajib diisi."; return false; }
    if (!validatePromo(kodePromo, prioritas, msg)) return false;

    BookingRequest req;
    req.seq = ++seq_;
    char buf[16];
    std::snprintf(buf, sizeof buf, "BK%03d", req.seq);
    req.idBooking = buf;
    req.nama = nama;
    req.tanggal = cartDate();                 // tanggal & penumpang dari keranjang, bukan pencarian terakhir
    req.penumpang = cartPassengers();
    req.prioritas = prioritas;
    req.ticketIds = cart_;
    for (const std::string& tid : cart_) {
        auto it = pilihanKursi_.find(tid);
        if (it != pilihanKursi_.end()) req.kursiPilihan[tid] = it->second;
    }
    req.kodePromo = kodePromo.empty() ? "" : findPromo(kodePromo)->kode;
    pending_.push(req);
    cart_.clear();
    cartTanggal_.clear();
    pilihanKursi_.clear();
    undo_.clear();
    msg = "Checkout berhasil. ID Booking: " + req.idBooking + " (prioritas " + namaPrioritas(prioritas) + ")";
    if (!req.kodePromo.empty()) msg += " | Promo " + req.kodePromo + " diterapkan";
    return true;
}

BookingRecord* Engine::findRecord(const std::string& id) {
    for (BookingRecord& r : history_) if (r.idBooking == id) return &r;
    return nullptr;
}

bool Engine::processNext(std::string& msg) {
    if (pending_.empty()) { msg = "Antrean pemesanan kosong."; return false; }
    BookingRequest req = pending_.pop();
    const PromoDef* promo = req.kodePromo.empty() ? nullptr : findPromo(req.kodePromo);

    BookingRecord rec;
    rec.idBooking = req.idBooking;
    rec.nama = req.nama;
    rec.tanggal = req.tanggal;
    rec.penumpang = req.penumpang;
    rec.prioritas = req.prioritas;
    rec.kodePromo = req.kodePromo;
    for (const std::string& tid : req.ticketIds) {
        Ticket* t = mutableTicket(tid);
        if (!t) continue;
        long harga = hargaSetelahPromo(*t, promo, req.prioritas);
        std::vector<std::string> pilih;
        auto itPilih = req.kursiPilihan.find(tid);
        if (itPilih != req.kursiPilihan.end()) pilih = itPilih->second;
        std::vector<std::string> dapat = takeSeats(tid, req.tanggal, req.penumpang, pilih);
        if (!dapat.empty()) {
            rec.confirmed.push_back(tid);
            rec.kursiDapat[tid] = dapat;
            rec.total += harga * req.penumpang;
        } else {
            rec.waiting.push_back(tid);
            WaitEntry w;
            w.idBooking = req.idBooking; w.nama = req.nama; w.ticketId = tid; w.tanggal = req.tanggal;
            w.penumpang = req.penumpang; w.prioritas = req.prioritas; w.seq = req.seq;
            w.hargaSatuan = harga;
            waiting_.enqueue(w);
        }
    }
    history_.push_back(rec);
    msg = "Booking " + rec.idBooking + " (" + rec.nama + ", " + namaPrioritas(rec.prioritas) + ") diproses.\n"
        + "Terkonfirmasi: " + std::to_string(rec.confirmed.size())
        + " tiket | Waiting list: " + std::to_string(rec.waiting.size()) + " tiket";
    return true;
}

// Kursi bebas (tiket & tanggal yang sama) diberikan ke:
//   1) prioritas tertinggi (VIP > Member > Reguler), lalu 2) urutan pesan (seq),
// hanya jika jumlah penumpangnya muat di kursi yang tersisa.
void Engine::promoteWaiting(const std::string& tid, const std::string& tanggal, std::string& msg) {
    for (;;) {
        const int bebas = kursiTersedia(tid, tanggal);
        std::vector<WaitEntry> antre = waiting_.toVector();
        int best = -1;
        for (int i = 0; i < (int)antre.size(); ++i) {
            const WaitEntry& e = antre[i];
            if (e.ticketId != tid || e.tanggal != tanggal || e.penumpang > bebas) continue;
            if (best < 0 || e.prioritas > antre[best].prioritas ||
               (e.prioritas == antre[best].prioritas && e.seq < antre[best].seq)) best = i;
        }
        if (best < 0) break;

        const WaitEntry w = antre[best];
        WaitEntry tmp;
        waiting_.removeFirstIf([&](const WaitEntry& e) {
            return e.idBooking == w.idBooking && e.ticketId == w.ticketId;
        }, tmp);

        BookingRecord* other = findRecord(w.idBooking);
        if (!other) continue;
        std::vector<std::string> dapat = takeSeats(tid, tanggal, w.penumpang, {});
        if (dapat.empty()) break;
        other->waiting.erase(std::remove(other->waiting.begin(), other->waiting.end(), tid), other->waiting.end());
        other->confirmed.push_back(tid);
        other->kursiDapat[tid] = dapat;
        other->total += w.hargaSatuan * w.penumpang;
        msg += "\nWaiting list: " + w.nama + " (" + w.idBooking + ", " + namaPrioritas(w.prioritas)
             + ") mendapat kursi " + tid + ".";
    }
}

bool Engine::cancelBooking(const std::string& idBooking, std::string& msg) {
    BookingRecord* rec = findRecord(idBooking);
    if (!rec)        { msg = "Booking tidak ditemukan."; return false; }
    if (!rec->aktif) { msg = "Booking sudah dibatalkan."; return false; }
    rec->aktif = false;
    msg = "Booking " + idBooking + " dibatalkan.";

    WaitEntry tmp;
    while (waiting_.removeFirstIf([&](const WaitEntry& e) { return e.idBooking == idBooking; }, tmp)) {}

    const std::vector<std::string> kembali = rec->confirmed;
    const std::string tanggal = rec->tanggal;
    for (const std::string& tid : kembali) {
        releaseSeats(tid, tanggal, rec->kursiDapat[tid]);
        promoteWaiting(tid, tanggal, msg);
    }
    return true;
}

// ------------------------------------------------------------------ dashboard
StatSummary Engine::statistik() const {
    StatSummary st;
    std::map<std::string, int> rute;
    for (const BookingRecord& r : history_) {
        ++st.totalBooking;
        if (!r.aktif) { ++st.dibatalkan; continue; }
        ++st.aktif;
        st.pendapatan += r.total;
        if (r.prioritas >= 1 && r.prioritas <= 3) st.prioritasCount[r.prioritas]++;
        for (const std::string& tid : r.confirmed) {
            const Ticket* t = findById(tid);
            if (!t) continue;
            ++st.tiketTerkonfirmasi;
            rute[cities_[t->from].nama + " -> " + cities_[t->to].nama]++;
        }
    }
    st.tiketWaiting = (int)waiting_.size();

    for (const auto& kv : seats_) {
        size_t p = kv.first.rfind('#');
        const Ticket* t = findById(p == std::string::npos ? kv.first : kv.first.substr(p + 1));
        if (!t) continue;
        int cap = 0, terisi = 0;
        for (const auto& row : kv.second.cell)
            for (char x : row) { if (x != 'N') ++cap; if (x == 'X') ++terisi; }
        if (t->mode == "Pesawat") { st.kapasitasPesawat += cap; st.terisiPesawat += terisi; }
        else                      { st.kapasitasKereta  += cap; st.terisiKereta  += terisi; }
    }

    std::vector<std::pair<std::string, int>> urut(rute.begin(), rute.end());
    std::sort(urut.begin(), urut.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });
    if (urut.size() > 5) urut.resize(5);
    st.rutePopuler = urut;
    return st;
}

// ------------------------------------------------------------------ e-ticket
std::string Engine::eTicket(const std::string& idBooking) const {
    const BookingRecord* rec = nullptr;
    for (const BookingRecord& r : history_) if (r.idBooking == idBooking) rec = &r;
    if (!rec) return "";

    const PromoDef* promo = rec->kodePromo.empty() ? nullptr : findPromo(rec->kodePromo);
    std::string o;
    o += "==========================================================\n";
    o += "                 SKYRAIL VOYAGER - E-TICKET\n";
    o += "==========================================================\n";
    o += "ID Booking : " + rec->idBooking + "\n";
    o += "Nama       : " + rec->nama + "\n";
    o += "Keanggotaan: " + namaPrioritas(rec->prioritas) + "\n";
    o += "Tanggal    : " + rec->tanggal + "\n";
    o += "Penumpang  : " + std::to_string(rec->penumpang) + " orang\n";
    o += "Status     : " + std::string(rec->aktif ? "AKTIF" : "DIBATALKAN") + "\n";
    o += "----------------------------------------------------------\n";

    int no = 1;
    for (const std::string& tid : rec->confirmed) {
        const Ticket* t = findById(tid);
        if (!t) continue;
        bool pes = t->mode == "Pesawat";
        std::string kursi;
        auto it = rec->kursiDapat.find(tid);
        if (it != rec->kursiDapat.end()) kursi = joinComma(it->second);
        int arr = t->berangkat + t->durasi;
        o += std::to_string(no++) + ". " + t->mode + " - " + t->operatorName + " " + t->kode + " (" + t->id + ")\n";
        o += "   Rute      : " + cities_[t->from].nama + " (" + cityCode(t->from, pes) + ")  ->  "
           + cities_[t->to].nama + " (" + cityCode(t->to, pes) + ")\n";
        o += "   Berangkat : " + formatJam(t->berangkat) + "   Tiba: " + formatJam(arr)
           + (arr >= 1440 ? " (+" + std::to_string(arr / 1440) + " hari)" : std::string()) + "\n";
        o += "   Durasi    : " + formatDurasi(t->durasi) + "   Kelas: " + t->kelas + "\n";
        o += "   Kursi     : " + (kursi.empty() ? std::string("-") : kursi) + "\n";
        o += "   Harga     : " + formatRupiah(hargaSetelahPromo(*t, promo, rec->prioritas)) + " / pax\n\n";
    }
    for (const std::string& tid : rec->waiting) {
        const Ticket* t = findById(tid);
        o += "MENUNGGU kursi (waiting list): " + tid + (t ? " - " + t->operatorName + " " + t->kode : std::string()) + "\n";
    }
    if (rec->confirmed.empty() && rec->waiting.empty()) o += "(tidak ada tiket)\n";

    o += "----------------------------------------------------------\n";
    if (!rec->kodePromo.empty()) o += "Kode promo : " + rec->kodePromo + "\n";
    o += "Total      : " + formatRupiah(rec->total) + "\n";
    o += "==========================================================\n";
    o += "Tunjukkan e-ticket ini saat check-in. Harga dan jadwal adalah data simulasi.\n";
    return o;
}

bool Engine::saveETicket(const std::string& idBooking, const std::string& path, std::string& msg) const {
    std::string teks = eTicket(idBooking);
    if (teks.empty()) { msg = "Booking tidak ditemukan."; return false; }
    std::ofstream f(path);
    if (!f) { msg = "Gagal menulis file " + path; return false; }
    f << teks;
    msg = "E-ticket disimpan ke " + path;
    return f.good();
}

// ------------------------------------------------------------------ penyimpanan
// Satu baris per data, kolom dipisah '|', daftar dipisah ','.
bool Engine::saveState(const std::string& path, std::string& msg) const {
    std::ofstream f(path);
    if (!f) { msg = "Gagal menulis file " + path; return false; }
    auto bersih = [](std::string x) { for (char& c : x) if (c == '|' || c == '\n') c = '/'; return x; };

    f << "SEQ|" << seq_ << "\n";
    for (const auto& kv : seats_) {
        const SeatGrid& g = kv.second;
        std::string sel;
        for (int r = 0; r < g.rows; ++r) for (int c = 0; c < g.cols; ++c) sel += g.cell[r][c];
        f << "SEAT|" << kv.first << "|" << g.rows << "|" << g.cols << "|" << sel << "\n";
    }
    for (const BookingRecord& r : history_) {
        f << "BOOK|" << r.idBooking << "|" << bersih(r.nama) << "|" << bersih(r.tanggal) << "|" << r.kodePromo << "|"
          << r.prioritas << "|" << r.penumpang << "|" << r.total << "|" << (r.aktif ? 1 : 0) << "|"
          << joinComma(r.confirmed) << "|" << joinComma(r.waiting) << "\n";
        for (const auto& kd : r.kursiDapat)
            f << "KD|" << r.idBooking << "|" << kd.first << "|" << joinComma(kd.second) << "\n";
    }
    for (const BookingRequest& b : pending_.sortedCopy())
        f << "PEND|" << b.seq << "|" << b.idBooking << "|" << bersih(b.nama) << "|" << bersih(b.tanggal) << "|"
          << b.kodePromo << "|" << b.prioritas << "|" << b.penumpang << "|" << joinComma(b.ticketIds) << "\n";
    for (const WaitEntry& w : waiting_.toVector())
        f << "WAIT|" << w.idBooking << "|" << bersih(w.nama) << "|" << w.ticketId << "|" << w.penumpang << "|"
          << w.prioritas << "|" << w.seq << "|" << w.hargaSatuan << "|" << bersih(w.tanggal) << "\n";

    msg = "Data disimpan ke " + path;
    return f.good();
}

bool Engine::loadState(const std::string& path, std::string& msg) {
    std::ifstream f(path);
    if (!f) { msg = "Belum ada file data tersimpan; memakai data awal."; return false; }

    history_.clear();
    seats_.clear();
    WaitEntry tmp;
    while (waiting_.removeFirstIf([](const WaitEntry&) { return true; }, tmp)) {}
    pending_ = Heap<BookingRequest, BookingCmp>();

    try {
        std::string line;
        while (std::getline(f, line)) {
            std::vector<std::string> p = split(line, '|');
            if (p.empty()) continue;
            if (p[0] == "SEQ" && p.size() >= 2) {
                seq_ = std::stoi(p[1]);
            } else if (p[0] == "SEAT" && p.size() >= 5) {
                SeatGrid g;
                g.rows = std::stoi(p[2]);
                g.cols = std::stoi(p[3]);
                g.cell.assign(g.rows, std::vector<char>(g.cols, 'N'));
                for (int r = 0; r < g.rows; ++r)
                    for (int c = 0; c < g.cols; ++c) {
                        size_t idx = (size_t)(r * g.cols + c);
                        if (idx < p[4].size()) g.cell[r][c] = p[4][idx];
                    }
                seats_[p[1]] = g;
            } else if (p[0] == "BOOK" && p.size() >= 11) {
                BookingRecord r;
                r.idBooking = p[1]; r.nama = p[2]; r.tanggal = p[3]; r.kodePromo = p[4];
                r.prioritas = std::stoi(p[5]); r.penumpang = std::stoi(p[6]); r.total = std::stol(p[7]);
                r.aktif = p[8] == "1";
                r.confirmed = split(p[9], ',');
                r.waiting = split(p[10], ',');
                history_.push_back(r);
            } else if (p[0] == "KD" && p.size() >= 4) {
                if (BookingRecord* r = findRecord(p[1])) r->kursiDapat[p[2]] = split(p[3], ',');
            } else if (p[0] == "PEND" && p.size() >= 9) {
                BookingRequest b;
                b.seq = std::stoi(p[1]); b.idBooking = p[2]; b.nama = p[3]; b.tanggal = p[4];
                b.kodePromo = p[5]; b.prioritas = std::stoi(p[6]); b.penumpang = std::stoi(p[7]);
                b.ticketIds = split(p[8], ',');
                pending_.push(b);
            } else if (p[0] == "WAIT" && p.size() >= 8) {
                WaitEntry w;
                w.idBooking = p[1]; w.nama = p[2]; w.ticketId = p[3];
                w.penumpang = std::stoi(p[4]); w.prioritas = std::stoi(p[5]);
                w.seq = std::stoi(p[6]); w.hargaSatuan = std::stol(p[7]);
                if (p.size() >= 9) w.tanggal = p[8];
                waiting_.enqueue(w);
            }
        }
    } catch (...) {
        msg = "File data rusak; memakai data awal.";
        refreshAvailability();
        return false;
    }
    refreshAvailability();
    msg = "Data dimuat dari " + path;
    return true;
}
