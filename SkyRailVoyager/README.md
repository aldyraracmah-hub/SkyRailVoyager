# SkyRail Voyager
Sistem pemesanan tiket pesawat & kereta api (C++ / Qt Widgets) - Projek Akhir Struktur Data.
Tampilan bergaya aplikasi pemesanan tiket modern (terinspirasi Traveloka): header biru, form pencarian,
kartu tiket, filter, date strip, keranjang, dan antrean pesanan.

## Alur aplikasi
1. **Beranda** - pilih moda (Pesawat / Kereta Api), kota asal & tujuan (tombol tukar), tanggal, pulang-pergi,
   jumlah penumpang, dan kelas. Ada rute populer & promo.
2. **Hasil Pencarian** - kartu tiket (jam berangkat/tiba, durasi, kode bandara/stasiun, bagasi, makanan, sisa kursi),
   date strip 7 hari, filter (waktu, maskapai/kereta, harga maks, fasilitas) dan sorting.
   Jika tidak ada tiket langsung, aplikasi menawarkan rute transit (Dijkstra).
3. **Keranjang** - ringkasan, undo, lalu checkout dengan keanggotaan Reguler / Member / VIP.
4. **Pesanan Saya** - antrean prioritas, waiting list, riwayat, pembatalan.
5. **Katalog / Rute Terbaik / Indeks Harga** - halaman materi Struktur Data (tabel penuh, graf, BST).

## Data
- 31 kota (bandara + stasiun): Medan, Pekanbaru, Padang, Jakarta, Bandung, Yogyakarta, Surabaya, Denpasar, Semarang,
  Solo, Malang, Cirebon, Palembang, Bandar Lampung, Batam, Pontianak, Balikpapan, Banjarmasin, Makassar, Manado,
  Lombok, Banda Aceh, Jambi, Jayapura, Ambon, Kupang, Labuan Bajo, Pangkal Pinang, Tanjung Pinang, Purwokerto, Banyuwangi.
- 11 maskapai: Garuda Indonesia, Citilink, Lion Air, Batik Air, Super Air Jet, Pelita Air, TransNusa, AirAsia,
  Wings Air, Sriwijaya Air, NAM Air (Garuda juga punya kelas Bisnis).
- 37 rute kereta api: Whoosh, Argo Parahyangan, Argo Bromo Anggrek, Argo Lawu, Argo Dwipangga, Argo Sindoro,
  Argo Muria, Argo Semeru, Argo Wilis, Taksaka, Gajayana, Sancaka, Turangga, Lodaya, Mutiara Selatan, Malabar,
  Sembrani, Gumarang, Cirebon Ekspres, Purwojaya, Menoreh, Kalijaga, Sri Tanjung, Mutiara Timur, dst.
- Total 540 tiket (466 pesawat + 74 kereta). **Harga & jadwal adalah data simulasi.**

## Struktur Data yang dipakai
| Materi | File | Dipakai untuk |
|---|---|---|
| Sorting (Merge, Quick) | Sorting.h | urut tiket by harga / jam / durasi (halaman Hasil & Katalog) |
| Searching (Linear, Binary) | Searching.h | cari rute/moda/kelas (linear), cari ID & rentang harga (binary) |
| Graph + Dijkstra (berbasis jadwal) | Graph.h, Engine.cpp | rute transit termurah / tercepat; sambung 45 menit s/d 24 jam |
| Tree (BST) | BST.h | indeks harga tiket |
| Stack | Stack.h | undo keranjang |
| Queue | Queue.h | waiting list kursi penuh; kursi bebas diberikan ke prioritas tertinggi lalu urutan pesan |
| Heap / Priority Queue | Heap.h | antrean pemesanan VIP > Member > Reguler, min-heap Dijkstra |

## Kode promo (dipakai saat checkout)
| Kode | Potongan | Syarat |
|---|---|---|
| MEMBER10 | 10% | semua tiket, kelas Member & VIP |
| VIP15 | 15% | semua tiket, kelas VIP |
| KERETA20 | 20% | semua tiket kereta api, semua kelas |

## Pengujian
Logika engine (tanpa Qt) diuji otomatis: BST vs brute force, validitas jadwal transit,
rute tercepat vs tiket langsung, prioritas waiting list, dan perhitungan promo.

    cd tests
    g++ -std=c++17 -Wall -Wextra -I../src test_engine.cpp ../src/Engine.cpp ../src/DataStore.cpp -o test_engine
    ./test_engine

## Build
    cmake -S . -B build
    cmake --build build
    ./build/SkyRailVoyager      (Windows: build\SkyRailVoyager.exe)
Atau buka CMakeLists.txt di Qt Creator, lalu klik Run. Mendukung Qt5 dan Qt6.
