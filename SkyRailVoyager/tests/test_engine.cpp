// =====================================================================
//  test_engine.cpp - uji otomatis logika engine (tanpa Qt)
//  Build & run (dari folder tests/):
//    g++ -std=c++17 -Wall -Wextra -I../src test_engine.cpp ../src/Engine.cpp ../src/DataStore.cpp -o test_engine
//    ./test_engine
// =====================================================================
#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <queue>
#include <cstdlib>

static int fails = 0;
#define CHECK(cond, pesan) do { if (!(cond)) { ++fails; std::printf("GAGAL: %s\n", pesan); } } while (0)

// ------------------------------------------------------------ oracle: pencarian per menit
// Keadaan: SIAP(kota, menit) = boleh naik tiket mulai menit itu,
//          TIBA(kota, menit) = sudah sampai di kota pada menit itu.
// Transisi: tunggu 1 menit; naik tiket yang berangkat tepat pada menit itu;
// dari TIBA ke SIAP setelah 45 menit. Ini brute force murni tanpa trik jadwal.
struct Oracle { bool ok; long nilai; long tiba; };
static Oracle oracle(const Engine& e, int from, int to, bool byPrice, const std::string& moda) {
    const auto& T = e.tickets();
    const int n = (int)e.cities().size();
    const long H = 3 * 1440;
    std::vector<std::vector<int>> dariKota(n);
    for (int i = 0; i < (int)T.size(); ++i) dariKota[T[i].from].push_back(i);

    auto id = [&](int tipe, int c, long m) { return ((long)tipe * n + c) * (H + 1) + m; };
    const long INF = (long)1e18;
    std::vector<long> dist(2L * n * (H + 1), INF);
    using P = std::pair<long, long>;
    std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
    dist[id(0, from, 0)] = 0;
    pq.push({0, id(0, from, 0)});
    while (!pq.empty()) {
        P top = pq.top(); pq.pop();
        long d = top.first, s = top.second;
        if (d > dist[s]) continue;
        long m = s % (H + 1);
        long rest = s / (H + 1);
        int c = (int)(rest % n);
        int tipe = (int)(rest / n);
        if (tipe == 1 && c == to) return {true, d, m};
        if (tipe == 0) {
            if (m + 1 <= H) {
                long ns = id(0, c, m + 1), nd = byPrice ? d : d + 1;
                if (nd < dist[ns]) { dist[ns] = nd; pq.push({nd, ns}); }
            }
            for (int ti : dariKota[c]) {
                const Ticket& t = T[ti];
                if (!moda.empty() && t.mode != moda) continue;
                if (m % 1440 != t.berangkat) continue;
                long arr = m + t.durasi;
                if (arr > H) continue;
                long nd = byPrice ? d + t.harga : arr;
                long ns = id(1, t.to, arr);
                if (nd < dist[ns]) { dist[ns] = nd; pq.push({nd, ns}); }
            }
        } else {
            long rm = m + 45;
            if (rm <= H) {
                long ns = id(0, c, rm), nd = byPrice ? d : d + 45;
                if (nd < dist[ns]) { dist[ns] = nd; pq.push({nd, ns}); }
            }
        }
    }
    return {false, 0, 0};
}

// ------------------------------------------------------------ 1. BST
static void uji_bst() {
    Engine e;
    const auto& semua = e.tickets();
    std::vector<std::pair<int,int>> rentang = {
        {300000, 700000}, {500000, 500000}, {0, 100000000}, {1000000, 1000000}, {250000, 250000}
    };
    for (auto r : rentang) {
        auto hasil = e.tree().range(r.first, r.second);
        int harapan = 0;
        for (const Ticket& t : semua) if (t.harga >= r.first && t.harga <= r.second) ++harapan;
        CHECK((int)hasil.size() == harapan, "BST range: jumlah tiket tidak sesuai brute force");
    }
    auto lay = e.tree().layout();
    CHECK((int)lay.size() == e.tree().size(), "layout BST: jumlah node sama dengan pohon");
    std::vector<bool> dipakai(lay.size(), false);
    for (auto& nd : lay) {
        CHECK(nd.x >= 0 && nd.x < (int)lay.size() && !dipakai[nd.x], "layout BST: posisi x unik");
        if (nd.x >= 0 && nd.x < (int)lay.size()) dipakai[nd.x] = true;
    }
    auto io = e.tree().inorder();
    for (size_t i = 1; i < io.size(); ++i) {
        bool urut = io[i-1].harga < io[i].harga || (io[i-1].harga == io[i].harga && io[i-1].id < io[i].id);
        CHECK(urut, "BST in-order tidak terurut (harga,id)");
    }
    std::printf("[BST] selesai\n");
}

// ------------------------------------------------------------ 2. Rute
static void uji_rute() {
    Engine e;
    const int n = (int)e.cities().size();
    int ditemukan = 0, tanpaRute = 0, lintasMalam = 0;
    auto t0 = std::chrono::steady_clock::now();

    for (int a = 0; a < n; ++a) for (int b = 0; b < n; ++b) {
        if (a == b) continue;
        for (int m = 0; m < 2; ++m) {
            RouteResult r = e.route(a, b, m == 0);
            if (!r.found) { ++tanpaRute; continue; }
            ++ditemukan;
            CHECK(r.path.front() == a && r.path.back() == b, "rute: ujung path salah");
            CHECK(r.legs.size() + 1 == r.path.size(), "rute: jumlah ruas tidak cocok path");
            CHECK(r.tunggu.size() == r.legs.size() && r.depAbs.size() == r.legs.size() && r.arrAbs.size() == r.legs.size(),
                  "rute: data per ruas tidak lengkap");
            for (size_t i = 0; i < r.legs.size(); ++i) {
                const Ticket& t = r.legs[i];
                CHECK(t.from == r.path[i] && t.to == r.path[i+1], "rute: ruas tidak menyambung");
                CHECK(r.depAbs[i] % 1440 == t.berangkat, "rute: jam berangkat sesuai jadwal tiket");
                CHECK(r.arrAbs[i] == r.depAbs[i] + t.durasi, "rute: tiba = berangkat + durasi");
                if (i > 0) {
                    CHECK(r.depAbs[i] - r.arrAbs[i-1] >= 45, "rute: waktu sambung minimal 45 menit");
                    CHECK(r.tunggu[i] == r.depAbs[i] - r.arrAbs[i-1], "rute: tunggu konsisten");
                }
                if (r.arrAbs[i] >= 1440) ++lintasMalam;
            }
            if (m == 1) CHECK(r.total == r.elapsed, "rute tercepat: total = lama perjalanan");
            if (m == 0) {
                long c = 0;
                for (auto& l : r.legs) c += l.harga;
                CHECK(c == r.total, "rute termurah: total = jumlah harga ruas");
            }
        }
    }
    CHECK(tanpaRute == 0, "rute: ada pasangan kota yang seharusnya terhubung");

    // rute tercepat tidak boleh lebih lambat dari tiket langsung terbaik
    for (int a = 0; a < n; ++a) for (int b = 0; b < n; ++b) {
        if (a == b) continue;
        long terbaik = -1;
        for (const Ticket& t : e.tickets())
            if (t.from == a && t.to == b) { long c = t.berangkat + t.durasi; if (terbaik < 0 || c < terbaik) terbaik = c; }
        if (terbaik < 0) continue;
        RouteResult r = e.route(a, b, false);
        CHECK(r.found && r.elapsed <= terbaik, "rute tercepat lebih lambat dari tiket langsung");
    }

    // optimalitas dibandingkan oracle pencarian per menit (sampel pasangan kota)
    const std::vector<std::pair<int,int>> sampel = {{0,30},{3,7},{0,3},{18,24},{6,13},{3,30},{1,25},{12,4},{21,9},{17,28}};
    int salah = 0;
    for (auto [a, b] : sampel) {
        if (a >= n || b >= n) continue;
        RouteResult murah = e.route(a, b, true);
        Oracle om = oracle(e, a, b, true, "");
        CHECK(murah.found == om.ok && (!om.ok || murah.total == om.nilai), "Dijkstra termurah tidak sama dengan oracle");
        RouteResult cepat = e.route(a, b, false);
        Oracle oc = oracle(e, a, b, false, "");
        CHECK(cepat.found == oc.ok && (!oc.ok || cepat.elapsed == oc.tiba), "Dijkstra tercepat tidak sama dengan oracle");
        if (!oc.ok || cepat.elapsed != oc.tiba || !om.ok || murah.total != om.nilai) ++salah;
    }

    // filter moda: hasil tidak boleh mencampur moda yang tidak dipilih
    for (auto [a, b] : sampel) {
        if (a >= n || b >= n) continue;
        for (std::string moda : {"Pesawat", "Kereta"}) {
            RouteResult r = e.route(a, b, true, moda);
            if (!r.found) continue;
            for (auto& l : r.legs) CHECK(l.mode == moda, "filter moda: ada ruas dari moda lain");
        }
    }
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    std::printf("[RUTE] ditemukan=%d, tanpa rute=%d, sampel oracle salah=%d, ruas lewat tengah malam=%d, waktu=%lld ms\n",
                ditemukan, tanpaRute, salah, lintasMalam, (long long)ms);
}

// ------------------------------------------------------------ 3. Tanggal & jumlah penumpang keranjang
static void uji_keranjang_tanggal() {
    Engine e; std::string msg;
    std::string t1, t2;
    for (const Ticket& t : e.tickets()) if (t.kursi >= 3) { if (t1.empty()) t1 = t.id; else if (t2.empty()) { t2 = t.id; break; } }
    CHECK(!t2.empty(), "perlu dua tiket dengan kursi >= 3");

    e.setTravelContext("Senin, 20 Des 2026", 2);
    CHECK(e.addToCart(t1, msg), "tambah tiket pertama");
    e.setTravelContext("Selasa, 21 Des 2026", 3);       // pencarian baru
    CHECK(e.cartDate() == "Senin, 20 Des 2026", "keranjang tetap pada tanggal semula setelah pencarian baru");
    CHECK(e.cartPassengers() == 2, "keranjang tetap 2 penumpang setelah pencarian baru");
    CHECK(!e.addToCart(t2, msg), "tiket dengan tanggal/penumpang berbeda ditolak");
    CHECK(e.cartTotal() == e.sumPrice({t1}) * 2, "total keranjang memakai jumlah penumpang keranjang");

    CHECK(e.checkout("Rina", REGULER, "", msg), "checkout keranjang");
    e.processNext(msg);
    const BookingRecord& r = e.history().back();
    CHECK(r.tanggal == "Senin, 20 Des 2026", "booking memakai tanggal keranjang");
    CHECK(r.penumpang == 2, "booking memakai jumlah penumpang keranjang");

    e.setTravelContext("Selasa, 21 Des 2026", 3);
    CHECK(e.addToCart(t2, msg), "setelah keranjang kosong, tanggal & penumpang baru boleh dipakai");
    CHECK(e.cartDate() == "Selasa, 21 Des 2026" && e.cartPassengers() == 3, "keranjang baru mengikuti pencarian baru");
    std::printf("[KERANJANG] tanggal & penumpang terkunci dengan benar\n");
}

// ------------------------------------------------------------ 4. Ketersediaan kursi per tanggal
static void uji_kursi_per_tanggal() {
    Engine e; std::string msg;
    std::string tid;
    int cap = 0;
    for (const Ticket& t : e.tickets()) if (t.kursi >= 2) { tid = t.id; cap = t.kursi; break; }
    CHECK(!tid.empty(), "perlu tiket dengan kursi >= 2");

    e.setTravelContext("Senin, 20 Des 2026", 1);
    e.addToCart(tid, msg); e.checkout("Andi", REGULER, "", msg); e.processNext(msg);
    CHECK(e.kursiTersedia(tid, "Senin, 20 Des 2026") == cap - 1, "tanggal A berkurang 1 kursi");
    CHECK(e.kursiTersedia(tid, "Selasa, 21 Des 2026") == cap, "tanggal B tidak terpengaruh");
    CHECK(e.findById(tid)->kursi == cap - 1, "tampilan tiket menunjukkan kursi tanggal aktif");
    e.setTravelContext("Selasa, 21 Des 2026", 1);
    CHECK(e.findById(tid)->kursi == cap, "setelah ganti tanggal, tampilan kursi ikut tanggal baru");
    std::printf("[KURSI-TANGGAL] tiket %s kapasitas %d\n", tid.c_str(), cap);
}

// ------------------------------------------------------------ 5. Waiting list & pembatalan per tanggal
static void uji_waiting_batal() {
    Engine e; std::string msg;
    std::string tid; int cap = 0;
    for (const Ticket& t : e.tickets()) if (t.kursi == 1) { tid = t.id; cap = t.kursi; break; }
    CHECK(!tid.empty(), "perlu tiket dengan tepat 1 kursi");
    const std::string tgl = "Senin, 20 Des 2026";

    e.setTravelContext(tgl, cap);                       // penuhi semua kursi
    e.addToCart(tid, msg); e.checkout("Pengisi", REGULER, "", msg); e.processNext(msg);
    const std::string idPenuh = e.history().back().idBooking;
    CHECK(e.kursiTersedia(tid, tgl) == 0, "kursi tanggal A habis");

    e.setTravelContext(tgl, 1);
    e.addToCart(tid, msg); e.checkout("Vip", VIP, "", msg); e.processNext(msg);
    e.setTravelContext(tgl, 1);
    e.addToCart(tid, msg); e.checkout("Reguler", REGULER, "", msg); e.processNext(msg);
    CHECK(e.waitingView().size() == 2, "dua entri waiting list untuk tanggal A");

    // tanggal lain tidak ikut mengantre
    e.setTravelContext("Selasa, 21 Des 2026", 1);
    e.addToCart(tid, msg); e.checkout("Tanggal B", REGULER, "", msg); e.processNext(msg);
    CHECK(e.waitingView().size() == 2, "tanggal B tidak masuk waiting list tanggal A");
    CHECK(e.history().back().confirmed.size() == 1, "tanggal B langsung dapat kursi");

    // batalkan pemesan penuh: kursi tanggal A harus diberikan ke VIP lebih dulu
    CHECK(e.cancelBooking(idPenuh, msg), "pembatalan pesanan penuh");
    const BookingRecord *vip = nullptr, *reg = nullptr;
    for (const BookingRecord& r : e.history()) {
        if (r.nama == "Vip") vip = &r;
        if (r.nama == "Reguler") reg = &r;
    }
    CHECK(vip && vip->confirmed.size() == 1, "VIP mendapat kursi setelah pembatalan");
    CHECK(reg && reg->waiting.size() == 1, "Reguler tetap menunggu");
    CHECK(e.waitingView().size() == 1, "waiting list berkurang 1");
    CHECK(e.kursiTersedia(tid, tgl) == 0, "kursi tanggal A terpakai kembali oleh VIP");

    // batalkan pesanan VIP: Reguler yang menunggu sekarang dapat kursi
    CHECK(e.cancelBooking(vip->idBooking, msg), "pembatalan VIP");
    reg = nullptr;
    for (const BookingRecord& r : e.history()) if (r.nama == "Reguler") reg = &r;
    CHECK(reg && reg->confirmed.size() == 1, "Reguler dapat kursi setelah pembatalan kedua");
    CHECK(e.waitingView().empty(), "waiting list kosong");
    std::printf("[WAITING] %s\n", msg.c_str());
}

// ------------------------------------------------------------ 6. Promo
static void uji_promo() {
    Engine e; std::string msg;
    e.setTravelContext("Senin, 20 Des 2026", 1);
    std::string kereta, pesawat;
    for (const Ticket& t : e.tickets()) {
        if (kereta.empty() && t.mode == "Kereta" && t.kursi >= 1) kereta = t.id;
        if (pesawat.empty() && t.mode == "Pesawat" && t.kursi >= 1) pesawat = t.id;
    }
    e.addToCart(pesawat, msg);
    CHECK(!e.validatePromo("KERETA20", REGULER, msg), "KERETA20 tidak berlaku untuk tiket pesawat");
    std::string m2;
    CHECK(!e.checkout("X", REGULER, "MEMBER10", m2), "MEMBER10 ditolak untuk kelas Reguler");
    CHECK(!e.checkout("X", REGULER, "NGAWUR", m2), "kode tidak dikenal ditolak");
    long penuh = e.cartTotalWith("", MEMBER), diskon = e.cartTotalWith("member10", MEMBER);
    CHECK(diskon < penuh, "promo MEMBER10 memotong harga");
    CHECK(e.checkout("X", MEMBER, "member10", msg), "checkout dengan promo MEMBER10");
    e.processNext(msg);
    CHECK(e.history().back().total == diskon, "total booking = total setelah promo");
    e.addToCart(kereta, msg);
    CHECK(e.checkout("Y", REGULER, "KERETA20", msg), "KERETA20 untuk tiket kereta berlaku");
    std::printf("[PROMO] penuh=%ld, setelah MEMBER10=%ld\n", penuh, diskon);
}

// ------------------------------------------------------------ 7. Batas harga
static void uji_batas_harga() {
    Engine e;
    long maks = 0;
    for (const Ticket& t : e.tickets()) maks = std::max(maks, (long)t.harga);
    CHECK(e.hargaMaksimum() == maks, "hargaMaksimum mencakup harga tertinggi");
    CHECK(e.hargaMinimum() <= e.tickets().front().harga, "hargaMinimum benar");
    int di = 0;
    for (const Ticket& t : e.tickets()) if (t.harga > 800000) ++di;
    CHECK(di > 0, "ada tiket di atas batas lama Rp 800.000 (batas baru harus mencakupnya)");
    std::printf("[HARGA] min=%ld, maks=%ld, tiket di atas Rp 800.000=%d\n", e.hargaMinimum(), maks, di);
}

// ------------------------------------------------------------ 8. Kursi tersimpan setelah aplikasi ditutup
static void uji_simpan_kursi() {
    const char* file = "/tmp/skyrail_test_kursi.txt";
    std::string tid, tgl = "Senin, 20 Des 2026";
    std::vector<std::string> pilihan;
    {
        Engine e; std::string m;
        for (const Ticket& t : e.tickets()) if (t.kursi >= 2) { tid = t.id; break; }
        e.setTravelContext(tgl, 2);
        e.addToCart(tid, m);
        auto bebas = e.freeSeatLabels(tid, tgl);
        pilihan = {bebas[1], bebas[2]};
        CHECK(e.setSeatChoice(tid, pilihan, m), "pilih kursi");
        e.checkout("Sinta", REGULER, "", m);
        e.processNext(m);
        CHECK(e.saveState(file, m), "simpan data");
    }
    Engine f; std::string m;
    CHECK(f.loadState(file, m), "muat data");
    CHECK(f.history().size() == 1, "riwayat termuat");
    CHECK(f.history()[0].kursiDapat.at(tid) == pilihan, "nomor kursi booking termuat");
    SeatGrid g = f.seatGrid(tid, tgl);
    int terisi = 0;
    for (auto& row : g.cell) for (char c : row) terisi += (c == 'X');
    CHECK(terisi == 2, "peta kursi tanggal tersimpan (2 terisi)");
    int kapasitas = 0;
    for (auto& row : g.cell) for (char c : row) kapasitas += (c != 'N');
    CHECK(f.kursiTersedia(tid, tgl) == kapasitas - 2, "kursi tersedia setelah muat = kapasitas - 2");
}

// ------------------------------------------------------------ 9. Statistik & e-ticket
static void uji_statistik_eticket() {
    Engine e; std::string msg;
    e.setTravelContext("Senin, 20 Des 2026", 1);
    std::string tid;
    for (const Ticket& t : e.tickets()) if (t.kursi >= 1) { tid = t.id; break; }
    e.addToCart(tid, msg); e.checkout("Sari", VIP, "VIP15", msg); e.processNext(msg);
    e.addToCart(tid, msg); e.checkout("Dedi", REGULER, "", msg);  e.processNext(msg);
    StatSummary st = e.statistik();
    CHECK(st.totalBooking == 2 && st.aktif == 2, "statistik: 2 booking aktif");
    CHECK(st.prioritasCount[3] == 1 && st.prioritasCount[1] == 1, "statistik: hitung per kelas");
    CHECK(st.pendapatan > 0 && st.kapasitasPesawat + st.kapasitasKereta > 0, "statistik: pendapatan & kapasitas");
    std::string tiket = e.eTicket("BK001");
    CHECK(tiket.find("E-TICKET") != std::string::npos, "e-ticket: judul");
    CHECK(tiket.find("BK001") != std::string::npos && tiket.find("Kursi") != std::string::npos, "e-ticket: booking & kursi");
    CHECK(e.eTicket("BK999").empty(), "e-ticket: booking tak dikenal kosong");
}

// ------------------------------------------------------------ 10. Simpan & muat utuh
static void uji_simpan_muat() {
    const char* file = "/tmp/skyrail_test_state.txt";
    std::string msg, tid;
    {
        Engine e; std::string m;
        e.setTravelContext("Senin, 20 Des 2026", 1);
        for (const Ticket& t : e.tickets()) if (t.kursi == 1) { tid = t.id; break; }
        e.addToCart(tid, m);  e.checkout("Ayu", MEMBER, "MEMBER10", m);  e.processNext(m);
        e.addToCart(tid, m);  e.checkout("Budi", REGULER, "", m);        e.processNext(m);
        CHECK(e.saveState(file, msg), "simpan berhasil");
    }
    Engine f;
    CHECK(f.loadState(file, msg), "muat berhasil");
    CHECK(f.history().size() == 2 && f.waitingView().size() == 1, "riwayat 2 & waiting 1 termuat");
    CHECK(f.history()[0].kodePromo == "MEMBER10", "kode promo termuat");
    CHECK(f.kursiTersedia(tid, "Senin, 20 Des 2026") == 0, "kursi terisi termuat");
    std::printf("[SIMPAN] riwayat=%zu, waiting=%zu\n", f.history().size(), f.waitingView().size());
}

// ------------------------------------------------------------ 11. Kursi pilihan di keranjang (dipakai checkout)
static void uji_kursi_pilihan() {
    Engine e; std::string m;
    std::string tid;
    for (const Ticket& t : e.tickets()) if (t.kursi >= 3) { tid = t.id; break; }
    e.setTravelContext("Senin, 20 Des 2026", 2);
    e.addToCart(tid, m);
    auto bebas = e.freeSeatLabels(tid, "Senin, 20 Des 2026");
    std::vector<std::string> pilih = {bebas[1], bebas[2]};
    CHECK(e.setSeatChoice(tid, pilih, m), "pilihan kursi valid");
    CHECK(!e.setSeatChoice(tid, {"ZZ9", "1A"}, m), "kursi tidak valid ditolak");
    e.checkout("Kursi", REGULER, "", m); e.processNext(m);
    CHECK(e.history().back().kursiDapat.at(tid) == pilih, "kursi pilihan dipakai saat checkout");
    CHECK(e.seatGrid(tid, "Senin, 20 Des 2026").at(0, 1) == 'X', "sel pilihan terisi di peta");
    e.cancelBooking(e.history().back().idBooking, m);
    CHECK(e.seatGrid(tid, "Senin, 20 Des 2026").at(0, 1) == 'F', "pembatalan melepas kursi pilihan");
}

// ------------------------------------------------------------ main
int main() {
    uji_bst();
    uji_rute();
    uji_keranjang_tanggal();
    uji_kursi_per_tanggal();
    uji_waiting_batal();
    uji_promo();
    uji_batas_harga();
    uji_simpan_kursi();
    uji_statistik_eticket();
    uji_simpan_muat();
    uji_kursi_pilihan();
    std::printf(fails ? "HASIL: %d pengujian gagal\n" : "HASIL: semua pengujian lulus\n", fails);
    return fails ? 1 : 0;
}
