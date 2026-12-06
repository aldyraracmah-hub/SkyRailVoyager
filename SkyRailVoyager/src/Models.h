#pragma once
// =====================================================================
//  Models.h - struktur data dasar + fungsi format tampilan
// =====================================================================
#include <string>
#include <cstdio>

struct City {
    std::string nama;       // nama kota
    std::string kodeBandara; // kode IATA (kosong jika tidak ada bandara)
    std::string bandara;    // nama bandara
    std::string kodeStasiun; // kode stasiun (kosong jika tidak ada stasiun KA)
    std::string stasiun;    // nama stasiun utama
};

struct Ticket {
    std::string id;            // contoh: TK001
    std::string mode;          // "Pesawat" / "Kereta"
    std::string operatorName;  // maskapai / nama kereta
    std::string kode;          // nomor penerbangan (GA 123) / nomor KA (KA 7)
    std::string kelas;         // Ekonomi / Bisnis / Eksekutif / Premium Economy
    int from;                  // index kota asal
    int to;                    // index kota tujuan
    int harga;                 // rupiah
    int berangkat;             // menit sejak 00:00
    int durasi;                // menit
    int kursi;                 // sisa kursi
    bool bagasi = true;        // termasuk bagasi (pesawat) / gratis (kereta)
    bool makan = false;        // termasuk makanan
};

inline std::string formatJam(int menit) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02d:%02d", (menit / 60) % 24, menit % 60);
    return buf;
}

inline std::string formatDurasi(int menit) {
    return std::to_string(menit / 60) + "j " + std::to_string(menit % 60) + "m";
}

inline std::string formatRupiah(long v) {
    std::string s = std::to_string(v), out;
    int c = 0;
    for (int i = (int)s.size() - 1; i >= 0; --i) {
        out.insert(out.begin(), s[i]);
        if (++c % 3 == 0 && i != 0) out.insert(out.begin(), '.');
    }
    return "Rp " + out;
}
