# Perbaikan Projek Akhir (SkyRail Voyager)

## 1. Bug BST (indeks harga)
- **Masalah:** `PriceTree::range()` memangkas cabang dengan `<` dan `>`. Tiket yang harganya sama dengan batas bawah/atas
  (kunci berupa (harga, id), sehingga harga yang sama bisa ada di kedua sisi) ikut hilang.
  Contoh: query Rp 500.000 - Rp 500.000 hanya menampilkan 1 dari 3 tiket.
- **Perbaikan:** pemangkasan memakai `<=` dan `>=`.
- **Bukti:** uji dibandingkan dengan pencarian brute force (5 rentang uji, semua cocok).

## 2. Logika jadwal transit (Dijkstra)
- **Masalah:** rute dibentuk dengan memilih tiket termurah/tercepat untuk tiap ruas secara terpisah. Jam tiba ruas
  sebelumnya tidak dicek, sehingga 97 dari 1860 kombinasi rute memiliki sambungan 0 menit atau sudah terlewat.
- **Perbaikan:** Dijkstra berbasis waktu. Label = (kota, waktu tiba, biaya). Tiket berikutnya hanya boleh berangkat
  setelah waktu sambung minimal 45 menit; jika jadwal hari itu sudah lewat, dipakai jadwal esok hari. Maksimal
  2 kali transit dan waktu tunggu maksimal 12 jam (cadangan 24 jam jika tidak ada rute lain).
  Label didominasi per kota (Pareto biaya dan waktu) agar mode termurah tetap memperhitungkan jadwal.
- **Hasil:** 0 pelanggaran jadwal dari 1860 rute; semua pasangan kota terhubung; rute tercepat tidak pernah lebih
  lambat dari tiket langsung terbaik. Waktu hitung ±150 ms untuk seluruh pasangan kota.
- Halaman Rute kini menampilkan kolom **Tunggu** dan **Lama perjalanan** (termasuk waktu tunggu).

## 3. Logika pemesanan & waiting list
- **Masalah:** kursi yang dibebaskan diberikan ke waiting list secara FIFO murni, tanpa memperhatikan prioritas kelas
  (VIP/Member/Reguler). Harga pada waiting list juga tidak memperhitungkan promo.
- **Perbaikan:** saat kursi bebas, diberikan ke entri dengan prioritas tertinggi, lalu urutan pesan (FIFO di dalam
  prioritas yang sama), dan hanya jika jumlah penumpangnya muat. Entri waiting list menyimpan prioritas, urutan, dan
  harga per penumpang.
- **Bukti:** uji skenario VIP dan Reguler menunggu kursi yang sama: VIP yang mendapat kursi lebih dulu.

## 4. Rute terbaik langsung bisa di-checkout
- Tombol **Pesan Rute Ini** di halaman Rute Terbaik memasukkan semua ruas rute ke keranjang dan membuka halaman
  Keranjang untuk checkout. Ruas yang sudah ada di keranjang dilaporkan, tidak dimasukkan dua kali.

## 5. Promo & keunggulan yang berfungsi
- Kode promo **MEMBER10**, **VIP15**, dan **KERETA20** sekarang benar-benar memotong harga di keranjang
  (pratinjau total real-time) dan di booking. Kode dicek terhadap kelas keanggotaan dan moda tiket.
- Kartu promo di beranda kini punya tombol aksi: Ke Keranjang, Cari Whoosh (Jakarta-Bandung), dan Lihat Pesanan.
- Harga "mulai" Whoosh dihitung dari data tiket, bukan ditulis manual.
- Kolom prioritas ditambahkan di tabel waiting list, dan kolom promo di riwayat pesanan.

## Pengujian
`tests/test_engine.cpp` (lihat README). Semua pengujian logika lulus.
Catatan: perubahan antarmuka (MainWindow) belum dikompilasi di lingkungan ini karena Qt tidak tersedia.
Silakan build dengan Qt Creator dan cek halaman Beranda, Rute, Keranjang, dan Pesanan.

## 6. Fitur tambahan
- **Visualisasi Graf** (`Visual.h`, halaman "Graf"): kota digambar melingkar, sisi dari tiket, jalur rute terakhir disorot.
- **Algorithm Lab** (`Visual.h`, halaman "Algoritma Lab"): benchmark Merge vs Quick Sort (perbandingan & waktu), linear vs binary search, dan rute Dijkstra termurah vs tercepat.
- **Visualisasi BST** (halaman Indeks Harga): pohon digambar dari N tiket pertama, posisi horizontal mengikuti urutan in-order.
- **Penyimpanan data permanen** (`Engine::saveState/loadState`, file `skyrail_data.txt`): riwayat pesanan, antrean, waiting list, dan kursi dimuat saat aplikasi dibuka.
- **Pemilihan kursi dengan Array 2D** (`SeatGrid`): setiap tiket punya peta kursi baris 1..n × kolom A-D. Pilihan kursi di keranjang dipakai saat pesanan diproses; pembatalan melepas kursinya.

## Pengujian
`tests/test_engine.cpp` ditambah uji peta kursi (pilihan, pembatalan, label tidak valid) dan uji simpan-muat.
Kode `Visual.h` dan `MainWindow.cpp` belum dikompilasi di sandbox (Qt tidak tersedia).

## 7. Fitur tambahan (versi final)
- **E-Ticket:** di halaman Pesanan Saya, pilih riwayat lalu klik "Lihat E-Ticket". Tiket menampilkan ID booking, rute, jam, kursi, harga, dan status. Bisa disimpan ke file .txt (`Engine::eTicket`, `saveETicket`).
- **Dashboard Statistik:** halaman baru berisi kartu ringkasan (total booking, pendapatan, tiket terkonfirmasi, okupansi kursi), grafik batang okupansi per moda, grafik booking per keanggotaan, dan daftar rute terpopuler (`Engine::statistik`).
- **Rapi UI:** dialog memakai latar terang yang konsisten, dan pilihan kursi dihapus dari antarmuka sesuai ketentuan (fitur kursi tidak wajib). Data kursi tetap dikelola otomatis di engine.


## 8. Perbaikan final (bug & logika)
1. **Dijkstra:** rute termurah dan tercepat sekarang optimal terhadap jadwal sebenarnya. Pencarian memakai
   waktu siap (tiba + 45 menit), keberangkatan terdekat setiap tiket, dan label Pareto (biaya & waktu).
   Batas buatan (maksimal 2 transit dan tunggu 12 jam) dihapus. Dicocokkan dengan oracle pencarian per menit.
2. **Keranjang:** tanggal dan jumlah penumpang dikunci saat tiket pertama masuk keranjang. Pencarian baru
   tidak mengubah keranjang. Tiket dengan tanggal/penumpang berbeda ditolak sampai keranjang kosong.
3. **Ketersediaan kursi:** peta kursi disimpan per tiket DAN per tanggal. Booking pada satu tanggal
   tidak mengurangi kursi tanggal lain.
4. **Batas harga:** batas maksimum mengikuti harga tertinggi data (Rp 11.500.000), bukan Rp 800.000.
5. **Pemesanan:**
   - Nomor kursi tersimpan di file dan dimuat kembali. Data disimpan juga saat aplikasi ditutup.
   - Halaman Rute Terbaik dan rute transit dari pencarian mengikuti moda (Semua / Pesawat / Kereta).
   - Tanggal tiba dan berangkat setiap ruas ditampilkan, termasuk jika melewati tengah malam (+N hari).
   - Pembatalan melepas kursi tanggal yang bersangkutan, lalu waiting list tanggal itu diisi sesuai prioritas.

## Pengujian
- `tests/test_engine.cpp`: BST, rute (termasuk oracle per menit), keranjang, kursi per tanggal,
  waiting list & pembatalan, promo, batas harga, simpan kursi, statistik, e-ticket, dan simpan-muat.
- Catatan: jika ada `skyrail_data.txt` dari versi sebelumnya, hapus dulu file itu agar data kursi
  mengikuti format tanggal yang baru.
