// =====================================================================
//  DataStore.cpp - data awal: 31 kota (bandara & stasiun), 11 maskapai,
//  puluhan rute pesawat + kereta api (Whoosh, Argo, Taksaka, Gajayana, dst.)
//  Catatan: harga & jadwal adalah DATA SIMULASI untuk keperluan tugas.
// =====================================================================
#include "DataStore.h"
#include <cstring>

const std::vector<City>& cityList() {
    // nama, kode bandara, nama bandara, kode stasiun, nama stasiun
    static const std::vector<City> kota = {
        /* 0*/ {"Medan",          "KNO", "Kualanamu",                  "MDN", "Medan"},
        /* 1*/ {"Pekanbaru",      "PKU", "Sultan Syarif Kasim II",     "",    ""},
        /* 2*/ {"Padang",         "PDG", "Minangkabau",                "",    ""},
        /* 3*/ {"Jakarta",        "CGK", "Soekarno-Hatta",             "GMR", "Gambir"},
        /* 4*/ {"Bandung",        "BDO", "Husein Sastranegara",        "BD",  "Bandung"},
        /* 5*/ {"Yogyakarta",     "YIA", "Yogyakarta Intl. (YIA)",     "YK",  "Yogyakarta"},
        /* 6*/ {"Surabaya",       "SUB", "Juanda",                     "SGU", "Surabaya Gubeng"},
        /* 7*/ {"Denpasar",       "DPS", "I Gusti Ngurah Rai",         "",    ""},
        /* 8*/ {"Semarang",       "SRG", "Ahmad Yani",                 "SMT", "Semarang Tawang"},
        /* 9*/ {"Solo",           "SOC", "Adi Soemarmo",               "SLO", "Solo Balapan"},
        /*10*/ {"Malang",         "MLG", "Abdul Rachman Saleh",        "ML",  "Malang"},
        /*11*/ {"Cirebon",        "",    "",                           "CN",  "Cirebon"},
        /*12*/ {"Palembang",      "PLM", "Sultan Mahmud Badaruddin II","KPT", "Kertapati"},
        /*13*/ {"Bandar Lampung", "TKG", "Radin Inten II",             "TNK", "Tanjung Karang"},
        /*14*/ {"Batam",          "BTH", "Hang Nadim",                 "",    ""},
        /*15*/ {"Pontianak",      "PNK", "Supadio",                    "",    ""},
        /*16*/ {"Balikpapan",     "BPN", "Sultan Aji Muhammad Sulaiman","",   ""},
        /*17*/ {"Banjarmasin",    "BDJ", "Syamsudin Noor",             "",    ""},
        /*18*/ {"Makassar",       "UPG", "Sultan Hasanuddin",          "",    ""},
        /*19*/ {"Manado",         "MDC", "Sam Ratulangi",              "",    ""},
        /*20*/ {"Lombok",         "LOP", "Zainuddin Abdul Madjid",     "",    ""},
        /*21*/ {"Banda Aceh",     "BTJ", "Sultan Iskandar Muda",       "",    ""},
        /*22*/ {"Jambi",          "DJB", "Sultan Thaha",               "",    ""},
        /*23*/ {"Jayapura",       "DJJ", "Sentani",                    "",    ""},
        /*24*/ {"Ambon",          "AMQ", "Pattimura",                  "",    ""},
        /*25*/ {"Kupang",         "KOE", "El Tari",                    "",    ""},
        /*26*/ {"Labuan Bajo",    "LBJ", "Komodo",                     "",    ""},
        /*27*/ {"Pangkal Pinang", "PGK", "Depati Amir",                "",    ""},
        /*28*/ {"Tanjung Pinang", "TNJ", "Raja Haji Fisabilillah",     "",    ""},
        /*29*/ {"Purwokerto",     "",    "",                           "PWT", "Purwokerto"},
        /*30*/ {"Banyuwangi",     "BWX", "Banyuwangi",                 "BW",  "Banyuwangi Baru"},
    };
    return kota;
}

std::vector<std::string> cityNameList() {
    std::vector<std::string> n;
    for (const City& c : cityList()) n.push_back(c.nama);
    return n;
}

namespace {
// ------------------------------------------------------------ maskapai
struct AirlineSpec { const char* nama; const char* kode; double mult; bool bagasi; bool makan; };
const AirlineSpec AIRLINES[] = {
    /*A*/ {"Garuda Indonesia", "GA", 1.30, true,  true },
    /*B*/ {"Citilink",         "QG", 0.92, true,  false},
    /*C*/ {"Lion Air",         "JT", 0.85, true,  false},
    /*D*/ {"Batik Air",        "ID", 1.05, true,  true },
    /*E*/ {"Super Air Jet",    "IU", 0.78, false, false},
    /*F*/ {"Pelita Air",       "IP", 1.00, true,  true },
    /*G*/ {"TransNusa",        "8B", 0.88, true,  false},
    /*H*/ {"AirAsia",          "QZ", 0.72, false, false},
    /*I*/ {"Wings Air",        "IW", 0.90, false, false},
    /*J*/ {"Sriwijaya Air",    "SJ", 0.88, true,  false},
    /*K*/ {"NAM Air",          "IN", 0.90, true,  false},
};

// ------------------------------------------------------------ rute pesawat
// airlines = huruf A..K (lihat tabel di atas). Setiap rute dibuat 2 arah.
struct FlightRoute { int a, b, harga, durasi; const char* airlines; };
const FlightRoute FLIGHTS[] = {
    // ---- dari / ke Jakarta ----
    {3, 0, 1250000, 150, "ABCDEJH"},  {3, 1,  900000, 110, "ABCDEJ"},   {3, 2,  850000, 105, "ABCDJ"},
    {3, 7, 1100000, 125, "ABCDEHJ"},  {3, 6,  900000,  95, "ABCDEJ"},   {3, 5,  750000,  75, "ABCDEH"},
    {3, 8,  700000,  75, "BCDJ"},     {3, 9,  650000,  80, "ABCD"},      {3, 10, 950000, 100, "BCD"},
    {3, 12, 600000,  60, "ABCDJ"},    {3, 14, 900000, 115, "ABCDJH"},    {3, 15, 950000,  90, "ABCDJ"},
    {3, 16,1400000, 135, "ABCD"},     {3, 17,1200000, 115, "ABCD"},      {3, 18,1500000, 150, "ABCDEH"},
    {3, 19,2200000, 210, "ACD"},      {3, 20,1300000, 145, "ABCD"},      {3, 21,1700000, 170, "ACD"},
    {3, 22, 850000,  85, "ABCJ"},     {3, 23,3800000, 360, "AC"},        {3, 24,3100000, 230, "AC"},
    {3, 25,2300000, 215, "AC"},       {3, 26,2000000, 170, "ABC"},       {3, 27, 750000,  60, "BCJ"},
    {3, 28,1100000, 125, "BD"},       {3, 30, 850000, 100, "B"},         {3, 13, 550000,  50, "BC"},
    // ---- Sumatera ----
    {0, 1,  650000,  70, "CI"},       {0, 2,  700000,  80, "CI"},        {0, 14, 950000,  80, "BCH"},
    {0, 21, 650000,  55, "BI"},       {2, 1,  480000,  55, "I"},         {2, 14, 700000,  70, "CI"},
    {1, 14, 600000,  60, "BCH"},      {12, 14, 650000, 65, "BC"},        {22, 14, 650000, 65, "BC"},
    {14, 15, 800000, 75, "B"},
    // ---- Jawa & Bali ----
    {6, 7,  600000,  60, "ABCDEHJ"},  {5, 7,  700000,  90, "BCE"},       {8, 7,  850000,  90, "BC"},
    {9, 7,  800000,  95, "BC"},       {10, 7, 650000,  65, "IG"},        {4, 6,  780000,  80, "BC"},
    {9, 14,1100000, 150, "C"},        {5, 14,1400000, 165, "B"},         {5, 0, 1400000, 200, "C"},
    // ---- Kalimantan / Sulawesi / Nusa Tenggara / Maluku / Papua ----
    {6, 18,1100000, 105, "ABCDE"},    {6, 16,1100000, 105, "ABCDK"},     {6, 17, 900000,  85, "BC"},
    {6, 20, 850000,  80, "ABC"},      {6, 15,1200000, 125, "BC"},        {6, 26,1500000, 115, "G"},
    {6, 25,1500000, 140, "BC"},       {5, 16,1100000, 135, "BC"},        {5, 18,1300000, 140, "C"},
    {5, 20, 750000, 100, "BG"},       {8, 17, 900000,  90, "C"},         {8, 16,1000000, 110, "BC"},
    {7, 18,1100000, 105, "ABCD"},     {7, 20, 450000,  40, "CI"},        {7, 26,1100000,  90, "BCG"},
    {7, 25,1100000, 115, "C"},        {18,16,1000000,  85, "ABCD"},      {18,19,1300000, 115, "ABC"},
    {18,24,1100000, 115, "AB"},       {18,23,3300000, 210, "AC"},        {18,17,1000000,  90, "C"},
    {18,26,1200000, 100, "BG"},       {18,20,1000000,  95, "C"},         {18,25,1300000, 130, "C"},
    {16,17, 650000,  50, "I"},        {16,15,1100000,  95, "C"},         {24,23,2100000, 150, "AC"},
    {25,26, 600000,  55, "I"},
};

// ------------------------------------------------------------ rute kereta api
struct TrainRoute { int a, b; const char* nama; const char* no; const char* kelas; int harga; int durasi; int jam; };
const TrainRoute TRAINS[] = {
    // Jakarta - Bandung (termasuk kereta cepat Whoosh)
    {3, 4, "Whoosh (KCIC)",      "G 1201", "Ekonomi",          200000,  45, 6*60+0 },
    {3, 4, "Whoosh (KCIC)",      "G 1217", "Premium Economy",  300000,  45, 9*60+30},
    {3, 4, "Argo Parahyangan",   "KA 21",  "Eksekutif",        170000, 180, 7*60+0 },
    {3, 4, "Argo Parahyangan",   "KA 23",  "Ekonomi Premium",  130000, 190, 12*60+10},
    // Jakarta - Cirebon / Semarang / Purwokerto
    {3, 11,"Cirebon Ekspres",    "KA 73",  "Eksekutif",        160000, 185, 7*60+20},
    {3, 11,"Cirebon Ekspres",    "KA 75",  "Ekonomi Premium",  110000, 195, 14*60+0},
    {3, 8, "Argo Sindoro",       "KA 11",  "Eksekutif",        400000, 330, 8*60+0 },
    {3, 8, "Argo Muria",         "KA 13",  "Eksekutif",        420000, 320, 20*60+30},
    {3, 8, "Menoreh",            "KA 321", "Ekonomi",          180000, 400, 21*60+0},
    {3, 29,"Purwojaya",          "KA 87",  "Eksekutif",        380000, 330, 9*60+10},
    // Jakarta - Yogyakarta / Solo
    {3, 5, "Taksaka",            "KA 63",  "Eksekutif",        490000, 420, 8*60+15},
    {3, 5, "Argo Semeru",        "KA 9",   "Eksekutif",        560000, 450, 20*60+0},
    {3, 5, "Fajar Utama Yogya",  "KA 161", "Ekonomi Premium",  300000, 480, 21*60+45},
    {3, 9, "Argo Lawu",          "KA 7",   "Eksekutif",        600000, 465, 20*60+20},
    {3, 9, "Argo Dwipangga",     "KA 5",   "Eksekutif",        650000, 480, 8*60+45},
    // Jakarta - Surabaya / Malang
    {3, 6, "Argo Bromo Anggrek", "KA 1",   "Eksekutif",        650000, 520, 8*60+30},
    {3, 6, "Sembrani",           "KA 53",  "Eksekutif",        480000, 570, 19*60+0},
    {3, 6, "Gumarang",           "KA 117", "Ekonomi Premium",  340000, 600, 18*60+15},
    {3, 10,"Gajayana",           "KA 59",  "Eksekutif",        700000, 840, 17*60+30},
    // Bandung - Jawa Tengah / Jawa Timur
    {4, 5, "Lodaya",             "KA 81",  "Eksekutif",        380000, 420, 7*60+30},
    {4, 5, "Mutiara Selatan",    "KA 91",  "Ekonomi Premium",  280000, 435, 18*60+45},
    {4, 9, "Lodaya",             "KA 83",  "Eksekutif",        420000, 480, 15*60+0},
    {4, 6, "Turangga",           "KA 85",  "Eksekutif",        650000, 660, 19*60+30},
    {4, 6, "Argo Wilis",         "KA 33",  "Eksekutif",        640000, 630, 8*60+0 },
    {4, 6, "Mutiara Selatan",    "KA 93",  "Ekonomi Premium",  450000, 720, 17*60+30},
    {4, 10,"Malabar",            "KA 37",  "Ekonomi Premium",  500000, 900, 16*60+15},
    // Jawa Tengah & Timur
    {5, 9, "Commuter Line Jogja-Solo", "KRL", "Ekonomi",        10000,  65, 7*60+0 },
    {5, 6, "Sancaka",            "KA 129", "Eksekutif",        280000, 270, 8*60+10},
    {5, 10,"Malioboro Express",  "KA 345", "Ekonomi Premium",  280000, 480, 6*60+30},
    {5, 29,"Joglosemarkerto",    "KA 424", "Ekonomi Premium",  100000, 220, 9*60+0 },
    {5, 30,"Sri Tanjung",        "KA 247", "Ekonomi",          150000, 750, 7*60+0 },
    {8, 9, "Kalijaga",           "KA 441", "Ekonomi",           60000, 180, 7*60+50},
    {8, 6, "Argo Bromo Anggrek", "KA 3",   "Eksekutif",        450000, 270, 6*60+20},
    {8, 11,"Argo Muria",         "KA 15",  "Eksekutif",        300000, 150, 11*60+0},
    {6, 10,"Tumapel",            "KA 410", "Ekonomi",           60000, 120, 7*60+15},
    {6, 30,"Mutiara Timur",      "KA 275", "Ekonomi Premium",  320000, 540, 8*60+0 },
    // Sumatera Selatan - Lampung
    {12,13,"Rajabasa",           "KA 160", "Ekonomi",           75000, 480, 7*60+40},
};

unsigned mix(unsigned x) {          // hash deterministik sederhana (bukan random -> data selalu sama)
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
int roundTo(double v, int step) { return ((int)(v / step + 0.5)) * step; }

const int SLOT[] = {330, 375, 460, 535, 620, 695, 790, 885, 965, 1050, 1140, 1225}; // jam keberangkatan
const int SEAT[] = {0, 1, 2, 3, 5, 6, 7, 8, 9, 4, 5, 7};
}

std::vector<Ticket> buildTickets() {
    std::vector<Ticket> out;
    int counter = 0;
    auto push = [&](Ticket t) {
        ++counter;
        char buf[16];
        std::snprintf(buf, sizeof buf, "TK%04d", counter);   // 4 digit -> tetap terurut untuk Binary Search
        t.id = buf;
        t.kursi = SEAT[mix(counter * 31u + 7u) % 12];
        out.push_back(t);
    };

    // ---------------------------------------------------------- pesawat
    int routeNo = 0;
    for (const FlightRoute& r : FLIGHTS) {
        ++routeNo;
        for (const char* p = r.airlines; *p; ++p) {
            int ai = *p - 'A';
            const AirlineSpec& al = AIRLINES[ai];
            for (int arah = 0; arah < 2; ++arah) {
                Ticket t;
                t.mode = "Pesawat";
                t.operatorName = al.nama;
                t.from = arah == 0 ? r.a : r.b;
                t.to   = arah == 0 ? r.b : r.a;
                unsigned h = mix(routeNo * 131u + ai * 17u + arah * 5u);
                t.berangkat = SLOT[h % 12];
                t.durasi = r.durasi + (int)(h / 13 % 3) * 5;
                t.harga = roundTo(r.harga * al.mult + (int)(h / 7 % 5) * 15000, 5000);
                t.kelas = "Ekonomi";
                t.bagasi = al.bagasi;
                t.makan = al.makan;
                char kode[16];
                std::snprintf(kode, sizeof kode, "%s %u", al.kode, 100 + h % 880);
                t.kode = kode;
                push(t);

                if (ai == 0 && r.durasi >= 90) {           // Garuda juga punya kelas Bisnis
                    Ticket b = t;
                    b.kelas = "Bisnis";
                    b.berangkat = SLOT[(h / 5 + 4) % 12];
                    b.harga = roundTo(t.harga * 2.3, 10000);
                    b.bagasi = true; b.makan = true;
                    std::snprintf(kode, sizeof kode, "%s %u", al.kode, 100 + (h / 3) % 880);
                    b.kode = kode;
                    push(b);
                }
            }
        }
    }

    // ---------------------------------------------------------- kereta api
    int trainNo = 0;
    for (const TrainRoute& r : TRAINS) {
        ++trainNo;
        for (int arah = 0; arah < 2; ++arah) {
            Ticket t;
            t.mode = "Kereta";
            t.operatorName = r.nama;
            t.kode = r.no;
            t.kelas = r.kelas;
            t.from = arah == 0 ? r.a : r.b;
            t.to   = arah == 0 ? r.b : r.a;
            t.harga = r.harga;
            t.durasi = r.durasi;
            t.berangkat = arah == 0 ? r.jam : (r.jam + 9 * 60 + (int)(mix(trainNo * 3u) % 5) * 25) % 1440;
            t.bagasi = true;
            t.makan = (std::strcmp(r.kelas, "Eksekutif") == 0);
            push(t);
        }
    }
    return out;
}
