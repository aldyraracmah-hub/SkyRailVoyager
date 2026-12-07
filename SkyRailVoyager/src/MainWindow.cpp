#include "MainWindow.h"
#include "Sorting.h"
#include "Searching.h"
#include "Visual.h"
#include <QDialog>

static const char* DATA_FILE = "skyrail_data.txt";

#include <QStackedWidget>
#include <QScrollArea>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTextBrowser>
#include <QCheckBox>
#include <QDateEdit>
#include <QCalendarWidget>
#include <QSlider>
#include <QFrame>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QStatusBar>
#include <QFontDatabase>
#include <QLocale>
#include <chrono>
#include <set>
#include <map>
#include <algorithm>
#include <functional>

// ====================================================================
//  Helper tampilan
// ====================================================================
namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString rp(long v) { return q(formatRupiah(v)); }

const char* HARI[]  = {"Min", "Sen", "Sel", "Rab", "Kam", "Jum", "Sab"};
const char* BULAN[] = {"Jan", "Feb", "Mar", "Apr", "Mei", "Jun", "Jul", "Agu", "Sep", "Okt", "Nov", "Des"};

QString hariSingkat(const QDate& d) { return QString::fromUtf8(HARI[d.dayOfWeek() % 7]); }
QString tglLengkap(const QDate& d) {
    return hariSingkat(d) + ", " + QString::number(d.day()) + " " +
           QString::fromUtf8(BULAN[d.month() - 1]) + " " + QString::number(d.year());
}

QLabel* mkLabel(const QString& text, const char* obj = nullptr) {
    auto* l = new QLabel(text);
    if (obj) l->setObjectName(obj);
    return l;
}

QFrame* mkCard(const char* obj = "card") {
    auto* f = new QFrame;
    f->setObjectName(obj);
    f->setFrameShape(QFrame::NoFrame);
    return f;
}

QFrame* mkSep() {
    auto* f = new QFrame;
    f->setObjectName("hsep");
    f->setFrameShape(QFrame::NoFrame);
    return f;
}

QPushButton* mkButton(const QString& text, const char* obj) {
    auto* b = new QPushButton(text);
    b->setObjectName(obj);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

void clearLayout(QLayout* lay) {
    while (QLayoutItem* it = lay->takeAt(0)) {
        if (QWidget* w = it->widget()) { w->hide(); w->deleteLater(); }
        else if (QLayout* sub = it->layout()) { clearLayout(sub); }
        delete it;
    }
}

QTableWidget* makeTable(const QStringList& headers) {
    auto* t = new QTableWidget;
    t->setColumnCount(headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(34);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    return t;
}

void setCell(QTableWidget* t, int r, int c, const QString& text, bool center = false) {
    auto* it = new QTableWidgetItem(text);
    if (center) it->setTextAlignment(Qt::AlignCenter);
    t->setItem(r, c, it);
}

QWidget* pageWrap(QWidget* inner) {          // bungkus halaman dengan scroll area
    auto* sc = new QScrollArea;
    sc->setWidgetResizable(true);
    sc->setFrameShape(QFrame::NoFrame);
    inner->setObjectName("page");
    sc->setWidget(inner);
    return sc;
}

const char* STYLE = R"QSS(
QMainWindow { background: #F2F5F9; }
QWidget { color: #1A2B3C; font-size: 13px; }
QWidget#page { background: #F2F5F9; }
QScrollArea { border: none; background: #F2F5F9; }
QLabel { background: transparent; }
QToolTip { background: #1A2B3C; color: white; border: none; padding: 4px 8px; }
/* dialog pesan (QMessageBox): paksa latar terang & teks kontras, supaya tidak ikut tema gelap Windows */
QMessageBox, QDialog { background: #FFFFFF; }
QMessageBox QLabel { color: #1A2B3C; background: transparent; font-size: 13px; }
QMessageBox QPushButton { background: #0770CD; color: white; border: none; border-radius: 8px;
    padding: 7px 18px; min-width: 80px; font-weight: 700; }
QMessageBox QPushButton:hover { background: #0A84F0; }
QMessageBox QPushButton:pressed { background: #055AA5; }

/* ---------- header ---------- */
QFrame#header { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #0194F3, stop:1 #0770CD); }
QLabel#logo { color: white; font-size: 22px; font-weight: 800; }
QLabel#logoSub { color: #CFE8FF; font-size: 11px; }
QPushButton#nav { background: transparent; color: #EAF5FF; border: none; padding: 9px 14px;
                  font-size: 13px; font-weight: 600; border-radius: 8px; }
QPushButton#nav:hover { background: rgba(255,255,255,45); }
QPushButton#nav:checked { background: white; color: #0770CD; }

/* ---------- hero & pencarian ---------- */
QFrame#hero { background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #0194F3, stop:1 #0A5CB8); border-radius: 18px; }
QLabel#heroTitle { color: white; font-size: 28px; font-weight: 800; }
QLabel#heroSub { color: #D6ECFF; font-size: 14px; }
QPushButton#pill { background: rgba(255,255,255,45); color: white; border: 1px solid rgba(255,255,255,120);
                   border-radius: 18px; padding: 8px 22px; font-weight: 700; font-size: 14px; }
QPushButton#pill:hover { background: rgba(255,255,255,80); }
QPushButton#pill:checked { background: white; color: #0770CD; border: 1px solid white; }
QFrame#searchCard { background: white; border: none; border-radius: 16px; }
QLabel#fieldLabel { color: #687176; font-size: 11px; font-weight: 700; }
QCheckBox#fieldCheck { color: #687176; font-size: 11px; font-weight: 700; }

/* ---------- kartu umum ---------- */
QFrame#card { background: white; border: 1px solid #E3E8EE; border-radius: 14px; }
QFrame#ticketCard { background: white; border: 1px solid #E3E8EE; border-radius: 14px; }
QFrame#ticketCard:hover { border: 1px solid #0770CD; }
QFrame#summaryCard { background: white; border: 1px solid #E3E8EE; border-radius: 14px; }
QFrame#stepBanner { background: #FFF4E5; border: 1px solid #FFD9A8; border-radius: 10px; }
QFrame#promo1 { background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #FF8A3D, stop:1 #FF5E1F); border-radius: 14px; }
QFrame#promo2 { background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #22B8CF, stop:1 #0B7285); border-radius: 14px; }
QFrame#promo3 { background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #7950F2, stop:1 #4C2FB8); border-radius: 14px; }
QLabel#promoTitle { color: white; font-size: 16px; font-weight: 800; }
QLabel#promoText { color: rgba(255,255,255,230); font-size: 12px; }
QFrame#flightLine { background: #CDD6DF; border: none; max-height: 2px; min-height: 2px; }
QFrame#vsep { background: #E3E8EE; border: none; max-width: 1px; min-width: 1px; }
QFrame#hsep { background: #E3E8EE; border: none; max-height: 1px; min-height: 1px; }

/* ---------- teks ---------- */
QLabel#h1 { font-size: 22px; font-weight: 800; color: #1A2B3C; }
QLabel#h2 { font-size: 16px; font-weight: 800; color: #1A2B3C; }
QLabel#h3 { font-size: 13px; font-weight: 700; color: #1A2B3C; }
QLabel#muted { color: #687176; font-size: 12px; }
QLabel#opName { font-size: 14px; font-weight: 700; }
QLabel#timeBig { font-size: 22px; font-weight: 800; }
QLabel#codeBold { font-size: 13px; font-weight: 700; color: #3C5166; }
QLabel#price { color: #FF5E1F; font-size: 21px; font-weight: 800; }
QLabel#priceBig { color: #FF5E1F; font-size: 26px; font-weight: 800; }
QLabel#info { color: #0770CD; font-size: 12px; font-weight: 600; }
QLabel#warn { color: #B45309; font-size: 12px; font-weight: 700; }
QLabel#sectionTitle { font-size: 18px; font-weight: 800; color: #1A2B3C; }
QLabel#badge { background: #EEF2F6; color: #3C5166; border-radius: 6px; padding: 3px 8px; font-size: 11px; font-weight: 600; }
QLabel#badgeBlue { background: #E6F3FD; color: #0770CD; border-radius: 6px; padding: 3px 8px; font-size: 11px; font-weight: 700; }
QLabel#badgeGreen { background: #E3F7EE; color: #0A8F5B; border-radius: 6px; padding: 3px 8px; font-size: 11px; font-weight: 700; }
QLabel#badgeRed { background: #FDECEA; color: #D93025; border-radius: 6px; padding: 3px 8px; font-size: 11px; font-weight: 700; }
QLabel#badgeOrange { background: #FFF1E8; color: #E8500F; border-radius: 6px; padding: 3px 8px; font-size: 11px; font-weight: 700; }

/* ---------- tombol ---------- */
QPushButton#cta { background: #FF5E1F; color: white; border: none; border-radius: 10px;
                  padding: 11px 24px; font-weight: 800; font-size: 14px; }
QPushButton#cta:hover { background: #E8500F; }
QPushButton#cta:pressed { background: #C94409; }
QPushButton#primary { background: #0770CD; color: white; border: none; border-radius: 8px; padding: 8px 16px; font-weight: 700; }
QPushButton#primary:hover { background: #0A84F0; }
QPushButton#primary:pressed { background: #055AA5; }
QPushButton#ghost { background: white; color: #0770CD; border: 1px solid #0770CD; border-radius: 8px; padding: 7px 16px; font-weight: 700; }
QPushButton#ghost:hover { background: #E6F3FD; }
QPushButton#danger { background: white; color: #D93025; border: 1px solid #D93025; border-radius: 8px; padding: 7px 16px; font-weight: 700; }
QPushButton#danger:hover { background: #FDECEA; }
QPushButton#swap { background: white; color: #0770CD; border: 1px solid #CDD6DF; border-radius: 18px;
                   min-width: 36px; max-width: 36px; min-height: 36px; max-height: 36px; font-size: 16px; font-weight: 800; }
QPushButton#swap:hover { background: #E6F3FD; border: 1px solid #0770CD; }
QPushButton#dateBtn { background: white; border: 1px solid #E3E8EE; border-radius: 10px; padding: 7px 10px; color: #3C5166; font-weight: 600; }
QPushButton#dateBtn:hover { border: 1px solid #0770CD; }
QPushButton#dateBtn:checked { background: #E6F3FD; border: 2px solid #0770CD; color: #0770CD; }
QPushButton#routeCard { text-align: left; background: white; border: 1px solid #E3E8EE; border-radius: 12px;
                        padding: 14px 16px; font-weight: 600; font-size: 13px; }
QPushButton#routeCard:hover { border: 1px solid #0770CD; background: #F5FAFF; }

/* ---------- input ---------- */
QComboBox, QDateEdit, QSpinBox, QLineEdit { background: white; border: 1px solid #CDD6DF; border-radius: 8px;
                                           padding: 7px 10px; min-height: 22px; selection-background-color: #0770CD; }
QComboBox:focus, QDateEdit:focus, QSpinBox:focus, QLineEdit:focus { border: 1px solid #0770CD; }
QComboBox QAbstractItemView { background: white; border: 1px solid #CDD6DF; selection-background-color: #E6F3FD;
                              selection-color: #0770CD; outline: 0; }
QCheckBox { spacing: 8px; background: transparent; }
QSlider::groove:horizontal { height: 4px; background: #DCE3EA; border-radius: 2px; }
QSlider::sub-page:horizontal { background: #0770CD; border-radius: 2px; }
QSlider::handle:horizontal { background: #0770CD; width: 16px; height: 16px; margin: -6px 0; border-radius: 8px; }

/* ---------- tabel & teks panjang ---------- */
QTableWidget { background: white; alternate-background-color: #F7F9FC; gridline-color: #EDF1F5; border: 1px solid #E3E8EE;
               border-radius: 10px; selection-background-color: #D6EBFF; selection-color: #0B3D6B; }
QHeaderView::section { background: #F2F6FA; color: #3C5166; padding: 8px; border: none; border-bottom: 1px solid #E3E8EE; font-weight: 700; }
QPlainTextEdit, QTextBrowser { background: white; border: 1px solid #E3E8EE; border-radius: 10px; padding: 8px; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #C5CED8; border-radius: 4px; min-height: 30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #C5CED8; border-radius: 4px; min-width: 30px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QStatusBar { background: white; color: #687176; border-top: 1px solid #E3E8EE; }
)QSS";
}   // namespace

// ====================================================================
//  Konstruktor & navigasi
// ====================================================================
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    std::string msgLoad;
    engine_.loadState(DATA_FILE, msgLoad);
    setWindowTitle("SkyRail Voyager - Pesan Tiket Pesawat & Kereta Api");
    resize(1280, 820);
    setMinimumSize(1100, 700);
    setStyleSheet(STYLE);

    st_.date = QDate::currentDate().addDays(3);
    st_.dateBack = st_.date.addDays(3);

    auto* central = new QWidget;
    auto* lay = new QVBoxLayout(central);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    lay->addWidget(buildHeader());

    stack_ = new QStackedWidget;
    stack_->addWidget(buildHomePage());      // 0
    stack_->addWidget(buildResultsPage());   // 1
    stack_->addWidget(buildCatalogPage());   // 2
    stack_->addWidget(buildRoutePage());     // 3
    stack_->addWidget(buildCartPage());      // 4
    stack_->addWidget(buildOrdersPage());    // 5
    stack_->addWidget(buildTreePage());      // 6
    stack_->addWidget(buildGraphPage());     // 7
    stack_->addWidget(buildLabPage());       // 8
    stack_->addWidget(buildDashboardPage()); // 9
    lay->addWidget(stack_, 1);
    setCentralWidget(central);

    engine_.setTravelContext(tglLengkap(st_.date).toStdString(), 1);
    statusBar()->showMessage(QString("Selamat datang di SkyRail Voyager! %1 tiket dari %2 kota tersedia.")
                                 .arg(engine_.tickets().size()).arg(engine_.cities().size()));

    fillCityCombos();
    onShowAll();
    refreshCart();
    refreshBooking();
    onTreeStructure();
    goPage(0);
}

QWidget* MainWindow::buildHeader() {
    auto* header = new QFrame;
    header->setObjectName("header");
    auto* h = new QHBoxLayout(header);
    h->setContentsMargins(28, 10, 28, 10);
    h->setSpacing(6);

    auto* brand = new QVBoxLayout;
    brand->setSpacing(0);
    brand->addWidget(mkLabel(QStringLiteral("\u2708  SkyRail Voyager"), "logo"));
    brand->addWidget(mkLabel("Pesawat & Kereta Api ke seluruh Nusantara", "logoSub"));
    h->addLayout(brand);
    h->addSpacing(28);

    struct Item { const char* text; int page; };
    const Item items[] = {
        {"Beranda", 0}, {"Katalog Tiket", 2}, {"Rute Terbaik", 3},
        {"Keranjang", 4}, {"Pesanan Saya", 5}, {"Indeks Harga", 6},
        {"Graf", 7}, {"Algoritma Lab", 8}, {"Dashboard", 9},
    };
    for (const Item& it : items) {
        QPushButton* b = mkButton(QString::fromUtf8(it.text), "nav");
        b->setCheckable(true);
        int page = it.page;
        connect(b, &QPushButton::clicked, this, [this, page]() { goPage(page); });
        navBtns_.push_back({b, page});
        if (page == 4) navCart_ = b;
        h->addWidget(b);
    }
    h->addStretch();
    return header;
}

void MainWindow::goPage(int idx) {
    stack_->setCurrentIndex(idx);
    if (idx == 9) refreshDashboard();
    for (auto& p : navBtns_) {
        bool on = (p.second == idx) || (idx == 1 && p.second == 0);   // halaman hasil -> sorot "Beranda"
        p.first->setChecked(on);
    }
}

QString MainWindow::cityName(int idx) const { return q(engine_.cityName(idx)); }

QString MainWindow::selectedId(QTableWidget* t) const {
    int r = t->currentRow();
    if (r < 0 || !t->item(r, 0)) return QString();
    return t->item(r, 0)->text();
}

bool MainWindow::isPesawat() const { return pesawatBtn_ && pesawatBtn_->isChecked(); }

QString MainWindow::cityLabel(int idx, bool pesawat) const {
    return cityName(idx) + " (" + q(engine_.cityCode(idx, pesawat)) + ")";
}

QString MainWindow::routeTitle(int from, int to, bool pesawat) const {
    return cityLabel(from, pesawat) + QStringLiteral("  \u2192  ") + cityLabel(to, pesawat);
}

// ====================================================================
//  BERANDA - form pencarian bergaya Traveloka
// ====================================================================
QWidget* MainWindow::buildHomePage() {
    auto* page = new QWidget;
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(48, 26, 48, 36);
    root->setSpacing(26);

    // ---------------- hero + kartu pencarian ----------------
    auto* hero = mkCard("hero");
    auto* hl = new QVBoxLayout(hero);
    hl->setContentsMargins(34, 28, 34, 30);
    hl->setSpacing(10);
    hl->addWidget(mkLabel("Mau ke mana hari ini?", "heroTitle"));
    hl->addWidget(mkLabel("Bandingkan harga tiket pesawat dan kereta api, pilih jadwal terbaikmu, lalu pesan dalam hitungan menit.", "heroSub"));

    auto* pills = new QHBoxLayout;
    pesawatBtn_ = mkButton(QStringLiteral("\u2708  Pesawat"), "pill");
    keretaBtn_  = mkButton(QStringLiteral("\U0001F686  Kereta Api"), "pill");
    pesawatBtn_->setCheckable(true);
    keretaBtn_->setCheckable(true);
    pesawatBtn_->setAutoExclusive(true);
    keretaBtn_->setAutoExclusive(true);
    pesawatBtn_->setChecked(true);
    pills->addWidget(pesawatBtn_);
    pills->addWidget(keretaBtn_);
    pills->addStretch();
    hl->addSpacing(6);
    hl->addLayout(pills);

    auto* sc = mkCard("searchCard");
    auto* g = new QGridLayout(sc);
    g->setContentsMargins(22, 18, 22, 20);
    g->setHorizontalSpacing(12);
    g->setVerticalSpacing(6);

    fromBox_ = new QComboBox;  toBox_ = new QComboBox;
    fromBox_->setMaxVisibleItems(14); toBox_->setMaxVisibleItems(14);
    auto* swapBtn = mkButton(QStringLiteral("\u21C4"), "swap");
    swapBtn->setToolTip("Tukar asal & tujuan");

    QLocale idLocale(QLocale::Indonesian, QLocale::Indonesia);
    dateOut_ = new QDateEdit(st_.date);
    dateBack_ = new QDateEdit(st_.dateBack);
    for (QDateEdit* d : {dateOut_, dateBack_}) {
        d->setCalendarPopup(true);
        d->setLocale(idLocale);
        d->setDisplayFormat("ddd, d MMM yyyy");
        d->setMinimumDate(QDate::currentDate());
        d->setMaximumDate(QDate::currentDate().addYears(1));
        if (d->calendarWidget()) d->calendarWidget()->setLocale(idLocale);
    }
    roundTrip_ = new QCheckBox("Pulang-pergi");
    roundTrip_->setObjectName("fieldCheck");
    dateBack_->setEnabled(false);

    paxBox_ = new QSpinBox;
    paxBox_->setRange(1, 9);
    paxBox_->setSuffix(" penumpang");
    classBox2_ = new QComboBox;

    auto* bSearch = mkButton(QStringLiteral("Cari Tiket  \u2192"), "cta");
    bSearch->setMinimumHeight(44);

    g->addWidget(mkLabel("DARI", "fieldLabel"), 0, 0);
    g->addWidget(mkLabel("KE", "fieldLabel"), 0, 2);
    g->addWidget(mkLabel("TANGGAL PERGI", "fieldLabel"), 0, 3);
    g->addWidget(roundTrip_, 0, 4);
    g->addWidget(fromBox_, 1, 0);
    g->addWidget(swapBtn, 1, 1, Qt::AlignCenter);
    g->addWidget(toBox_, 1, 2);
    g->addWidget(dateOut_, 1, 3);
    g->addWidget(dateBack_, 1, 4);
    g->addWidget(mkLabel("PENUMPANG", "fieldLabel"), 2, 0);
    g->addWidget(mkLabel("KELAS", "fieldLabel"), 2, 2);
    g->addWidget(paxBox_, 3, 0);
    g->addWidget(classBox2_, 3, 2);
    g->addWidget(bSearch, 3, 3, 1, 2);
    g->setColumnStretch(0, 3); g->setColumnStretch(2, 3); g->setColumnStretch(3, 2); g->setColumnStretch(4, 2);
    g->setRowMinimumHeight(1, 40);
    hl->addWidget(sc);
    root->addWidget(hero);

    connect(pesawatBtn_, &QPushButton::toggled, this, [this](bool on) { if (on) onModeChanged(); });
    connect(keretaBtn_,  &QPushButton::toggled, this, [this](bool on) { if (on) onModeChanged(); });
    connect(swapBtn, &QPushButton::clicked, this, &MainWindow::onSwapCities);
    connect(roundTrip_, &QCheckBox::toggled, this, &MainWindow::onRoundTripToggled);
    connect(bSearch, &QPushButton::clicked, this, &MainWindow::onSearchTickets);
    connect(dateOut_, &QDateEdit::dateChanged, this, [this](const QDate& d) {
        if (dateBack_->date() < d) dateBack_->setDate(d);
        dateBack_->setMinimumDate(d);
    });

    // ---------------- rute populer ----------------
    root->addWidget(mkLabel("Rute Populer", "sectionTitle"));
    struct Pop { int a, b; bool pesawat; };
    const Pop pops[8] = {
        {3, 7, true}, {3, 0, true}, {3, 18, true}, {3, 26, true},
        {3, 4, false}, {3, 5, false}, {3, 6, false}, {4, 6, false},
    };
    auto* pg = new QGridLayout;
    pg->setHorizontalSpacing(14);
    pg->setVerticalSpacing(14);
    for (int i = 0; i < 8; ++i) {
        const Pop& p = pops[i];
        std::string mode = p.pesawat ? "Pesawat" : "Kereta";
        long best = -1;
        for (const Ticket& t : engine_.tickets())
            if (t.mode == mode && t.from == p.a && t.to == p.b && (best < 0 || t.harga < best)) best = t.harga;
        QString txt = cityName(p.a) + QStringLiteral("  \u2192  ") + cityName(p.b) + "\n" +
                      (p.pesawat ? QStringLiteral("\u2708 Pesawat") : QStringLiteral("\U0001F686 Kereta")) +
                      QStringLiteral("  \u00B7  mulai ") + (best >= 0 ? rp(best) : QString("-"));
        QPushButton* b = mkButton(txt, "routeCard");
        b->setMinimumHeight(64);
        int a = p.a, bb = p.b; bool pes = p.pesawat;
        connect(b, &QPushButton::clicked, this, [this, a, bb, pes]() { applyPreset(a, bb, pes); });
        popularBtns_[i] = b;
        pg->addWidget(b, i / 4, i % 4);
    }
    root->addLayout(pg);

    // ---------------- promo & keunggulan ----------------
    root->addWidget(mkLabel("Promo & Keunggulan", "sectionTitle"));
    // harga termurah Whoosh Jakarta-Bandung dibaca dari data tiket, bukan ditulis manual
    long whooshMin = -1;
    for (const Ticket& t : engine_.tickets())
        if (t.operatorName.find("Whoosh") != std::string::npos &&
            ((t.from == 3 && t.to == 4) || (t.from == 4 && t.to == 3)))
            if (whooshMin < 0 || t.harga < whooshMin) whooshMin = t.harga;
    auto* promo = new QHBoxLayout;
    promo->setSpacing(14);
    auto addPromo = [&](const char* obj, const QString& title, const QString& text,
                        const QString& btn, std::function<void()> act) {
        auto* f = mkCard(obj);
        auto* fl = new QVBoxLayout(f);
        fl->setContentsMargins(20, 18, 20, 18);
        fl->setSpacing(6);
        fl->addWidget(mkLabel(title, "promoTitle"));
        auto* t = mkLabel(text, "promoText");
        t->setWordWrap(true);
        fl->addWidget(t);
        fl->addStretch();
        auto* b = mkButton(btn, "pill");
        fl->addWidget(b, 0, Qt::AlignLeft);
        connect(b, &QPushButton::clicked, this, [act]() { act(); });
        f->setMinimumHeight(150);
        promo->addWidget(f);
    };
    addPromo("promo1", "Kode Promo Member & VIP",
             "Masukkan MEMBER10 (Member, potongan 10%) atau VIP15 (VIP, potongan 15%) di keranjang. Kelas VIP juga diproses lebih dulu.",
             "Ke Keranjang", [this]() { goPage(4); });
    addPromo("promo2", "Kereta Cepat Whoosh",
             whooshMin > 0
                 ? QString("Jakarta - Bandung mulai %1. Pakai KERETA20 untuk diskon 20%% tiket kereta.").arg(rp(whooshMin))
                 : QString("Jakarta - Bandung. Pakai KERETA20 untuk diskon 20% tiket kereta."),
             "Cari Whoosh", [this]() { applyPreset(3, 4, false); });
    addPromo("promo3", "Waiting List Otomatis",
             "Kursi penuh? Kamu masuk antrean. Saat ada pembatalan, kursi diberikan ke VIP dulu, lalu Member, lalu urutan pesan.",
             "Lihat Pesanan", [this]() { goPage(5); });
    root->addLayout(promo);

    auto* note = mkLabel("Harga & jadwal pada aplikasi ini adalah data simulasi untuk keperluan tugas Struktur Data.", "muted");
    note->setAlignment(Qt::AlignCenter);
    root->addWidget(note);
    root->addStretch();
    return pageWrap(page);
}

void MainWindow::fillCityCombos() {
    bool pes = isPesawat();
    int prevFrom = fromBox_->count() ? fromBox_->currentData().toInt() : (pes ? 3 : 3);
    int prevTo   = toBox_->count()   ? toBox_->currentData().toInt()   : 7;

    fromBox_->blockSignals(true); toBox_->blockSignals(true);
    fromBox_->clear(); toBox_->clear();
    for (int i = 0; i < (int)engine_.cities().size(); ++i) {
        if (pes ? !engine_.hasAirport(i) : !engine_.hasStation(i)) continue;
        QString label = cityLabel(i, pes);
        QString tip = q(engine_.terminalName(i, pes));
        fromBox_->addItem(label, i);  fromBox_->setItemData(fromBox_->count() - 1, tip, Qt::ToolTipRole);
        toBox_->addItem(label, i);    toBox_->setItemData(toBox_->count() - 1, tip, Qt::ToolTipRole);
    }
    int fi = fromBox_->findData(prevFrom);
    int ti = toBox_->findData(prevTo);
    if (fi < 0) fi = fromBox_->findData(3);                         // Jakarta
    if (ti < 0) ti = toBox_->findData(pes ? 7 : 5);                 // Denpasar / Yogyakarta
    if (ti == fi) ti = (fi + 1) % toBox_->count();
    fromBox_->setCurrentIndex(fi < 0 ? 0 : fi);
    toBox_->setCurrentIndex(ti < 0 ? 0 : ti);
    fromBox_->blockSignals(false); toBox_->blockSignals(false);

    classBox2_->clear();
    classBox2_->addItem("Semua kelas", "");
    if (pes) {
        classBox2_->addItem("Ekonomi", "Ekonomi");
        classBox2_->addItem("Bisnis", "Bisnis");
    } else {
        classBox2_->addItem("Eksekutif", "Eksekutif");
        classBox2_->addItem("Ekonomi Premium", "Ekonomi Premium");
        classBox2_->addItem("Premium Economy (Whoosh)", "Premium Economy");
        classBox2_->addItem("Ekonomi", "Ekonomi");
    }
}

void MainWindow::onModeChanged() { fillCityCombos(); }

void MainWindow::onSwapCities() {
    int a = fromBox_->currentIndex(), b = toBox_->currentIndex();
    fromBox_->setCurrentIndex(b);
    toBox_->setCurrentIndex(a);
}

void MainWindow::onRoundTripToggled(bool on) { dateBack_->setEnabled(on); }

void MainWindow::applyPreset(int from, int to, bool pesawat) {
    if (pesawat) pesawatBtn_->setChecked(true); else keretaBtn_->setChecked(true);
    fillCityCombos();
    int fi = fromBox_->findData(from), ti = toBox_->findData(to);
    if (fi >= 0) fromBox_->setCurrentIndex(fi);
    if (ti >= 0) toBox_->setCurrentIndex(ti);
    onSearchTickets();
}

void MainWindow::onSearchTickets() {
    int from = fromBox_->currentData().toInt();
    int to   = toBox_->currentData().toInt();
    if (from == to) {
        QMessageBox::warning(this, "Pencarian", "Kota asal dan tujuan tidak boleh sama.");
        return;
    }
    st_.from = from; st_.to = to;
    st_.pesawat = isPesawat();
    st_.date = dateOut_->date();
    st_.dateBack = dateBack_->date();
    st_.roundTrip = roundTrip_->isChecked();
    st_.pax = paxBox_->value();
    st_.kelas = classBox2_->currentData().toString();
    st_.phase = 0;

    QString tgl = tglLengkap(st_.date);
    if (st_.roundTrip) tgl += " (pergi) / " + tglLengkap(st_.dateBack) + " (pulang)";
    engine_.setTravelContext(tgl.toStdString(), st_.pax);

    runSearch();
    goPage(1);
}

// ====================================================================
//  HASIL PENCARIAN - kartu tiket + filter + date strip
// ====================================================================
QWidget* MainWindow::buildResultsPage() {
    auto* page = new QWidget;
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(48, 22, 48, 28);
    root->setSpacing(14);

    // ---- ringkasan pencarian ----
    auto* sum = mkCard("summaryCard");
    auto* sl = new QHBoxLayout(sum);
    sl->setContentsMargins(22, 16, 22, 16);
    auto* sv = new QVBoxLayout;
    sv->setSpacing(2);
    resRoute_ = mkLabel("", "h1");
    resMeta_ = mkLabel("", "muted");
    sv->addWidget(resRoute_);
    sv->addWidget(resMeta_);
    sl->addLayout(sv, 1);
    auto* bEdit = mkButton("Ubah Pencarian", "ghost");
    sl->addWidget(bEdit, 0, Qt::AlignVCenter);
    root->addWidget(sum);
    connect(bEdit, &QPushButton::clicked, this, &MainWindow::onEditSearch);

    // ---- banner langkah (pulang-pergi) ----
    auto* banner = mkCard("stepBanner");
    auto* bl = new QHBoxLayout(banner);
    bl->setContentsMargins(16, 8, 16, 8);
    resStep_ = mkLabel("", "warn");
    bl->addWidget(resStep_);
    banner->setVisible(false);
    resBanner_ = banner;
    root->addWidget(banner);

    // ---- date strip ----
    auto* strip = new QWidget;
    dateLay_ = new QHBoxLayout(strip);
    dateLay_->setContentsMargins(0, 0, 0, 0);
    dateLay_->setSpacing(8);
    root->addWidget(strip);

    // ---- badan: filter (kiri) + hasil (kanan) ----
    auto* body = new QHBoxLayout;
    body->setSpacing(18);

    auto* fc = mkCard();
    fc->setFixedWidth(270);
    auto* fl = new QVBoxLayout(fc);
    fl->setContentsMargins(18, 16, 18, 16);
    fl->setSpacing(8);
    auto* fh = new QHBoxLayout;
    fh->addWidget(mkLabel("Filter & Urutkan", "h2"));
    fh->addStretch();
    auto* bReset = mkButton("Reset", "ghost");
    fh->addWidget(bReset);
    fl->addLayout(fh);

    fl->addWidget(mkLabel("Urutkan berdasarkan", "h3"));
    sortBox_ = new QComboBox;
    sortBox_->addItems({"Harga Terendah", "Harga Tertinggi", "Durasi Tersingkat", "Berangkat Paling Awal", "Berangkat Paling Akhir"});
    fl->addWidget(sortBox_);
    fl->addWidget(mkLabel("Algoritma sorting", "muted"));
    sortAlgo_ = new QComboBox;
    sortAlgo_->addItems({"Merge Sort", "Quick Sort"});
    fl->addWidget(sortAlgo_);

    fl->addWidget(mkSep());
    fl->addWidget(mkLabel("Waktu berangkat", "h3"));
    const char* waktu[4] = {"Dini hari  00:00 - 06:00", "Pagi  06:00 - 12:00", "Siang/Sore  12:00 - 18:00", "Malam  18:00 - 24:00"};
    for (int i = 0; i < 4; ++i) {
        tm_[i] = new QCheckBox(QString::fromUtf8(waktu[i]));
        fl->addWidget(tm_[i]);
        connect(tm_[i], &QCheckBox::toggled, this, &MainWindow::onFiltersChanged);
    }

    fl->addWidget(mkSep());
    fl->addWidget(mkLabel("Maskapai / Kereta", "h3"));
    auto* opHolder = new QWidget;
    opLay_ = new QVBoxLayout(opHolder);
    opLay_->setContentsMargins(0, 0, 0, 0);
    opLay_->setSpacing(6);
    fl->addWidget(opHolder);

    fl->addWidget(mkSep());
    fl->addWidget(mkLabel("Harga maksimum", "h3"));
    priceSlider_ = new QSlider(Qt::Horizontal);
    priceSlider_->setRange(0, 0);
    priceLabel_ = mkLabel("", "info");
    fl->addWidget(priceSlider_);
    fl->addWidget(priceLabel_);

    fl->addWidget(mkSep());
    fl->addWidget(mkLabel("Fasilitas", "h3"));
    fBag_ = new QCheckBox("Termasuk bagasi");
    fMeal_ = new QCheckBox("Termasuk makanan");
    fl->addWidget(fBag_);
    fl->addWidget(fMeal_);
    fl->addStretch();
    body->addWidget(fc, 0, Qt::AlignTop);

    auto* right = new QVBoxLayout;
    right->setSpacing(10);
    resInfo_ = mkLabel("", "info");
    resInfo_->setWordWrap(true);
    right->addWidget(resInfo_);
    auto* cardsHolder = new QWidget;
    cardsLay_ = new QVBoxLayout(cardsHolder);
    cardsLay_->setContentsMargins(0, 0, 0, 0);
    cardsLay_->setSpacing(12);
    right->addWidget(cardsHolder);
    right->addStretch();
    body->addLayout(right, 1);
    root->addLayout(body);

    connect(bReset, &QPushButton::clicked, this, &MainWindow::onResetFilters);
    connect(sortBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { onFiltersChanged(); });
    connect(sortAlgo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { onFiltersChanged(); });
    connect(priceSlider_, &QSlider::valueChanged, this, [this](int) { onFiltersChanged(); });
    connect(fBag_, &QCheckBox::toggled, this, &MainWindow::onFiltersChanged);
    connect(fMeal_, &QCheckBox::toggled, this, &MainWindow::onFiltersChanged);
    return pageWrap(page);
}

void MainWindow::onEditSearch() { goPage(0); }

void MainWindow::runSearch() {
    searched_ = true;
    const auto& all = engine_.tickets();
    const std::string mode = st_.pesawat ? "Pesawat" : "Kereta";
    const std::string kelas = st_.kelas.toStdString();

    // Linear Search: periksa seluruh tiket, ambil yang cocok rute + moda + kelas
    std::vector<int> idx = linearSearchAll(all, [&](const Ticket& t) {
        return t.mode == mode && t.from == st_.from && t.to == st_.to && (kelas.empty() || t.kelas == kelas);
    });
    base_.clear();
    for (int i : idx) base_.push_back(all[i]);

    resRoute_->setText(routeTitle(st_.from, st_.to, st_.pesawat));
    QString meta = tglLengkap(st_.phase == 0 ? st_.date : st_.dateBack) + QStringLiteral("  \u00B7  ") +
                   QString::number(st_.pax) + " penumpang" + QStringLiteral("  \u00B7  ") +
                   (st_.kelas.isEmpty() ? QString("Semua kelas") : st_.kelas) + QStringLiteral("  \u00B7  ") +
                   (st_.pesawat ? QString("Pesawat") : QString("Kereta Api"));
    resMeta_->setText(meta);

    // banner langkah pulang-pergi
    if (resBanner_) resBanner_->setVisible(st_.roundTrip);
    if (st_.roundTrip)
        resStep_->setText(st_.phase == 0 ? QString("Langkah 1 dari 2  \u00B7  Pilih tiket PERGI")
                                         : QString("Langkah 2 dari 2  \u00B7  Pilih tiket PULANG"));

    rebuildDateStrip();
    rebuildFilterWidgets();
    applyFilters();
}

void MainWindow::rebuildDateStrip() {
    clearLayout(dateLay_);
    QDate cur = st_.phase == 0 ? st_.date : st_.dateBack;
    QDate first = cur.addDays(-3);
    QDate minD = (st_.phase == 0) ? QDate::currentDate() : st_.date;
    if (first < minD) first = minD;
    for (int i = 0; i < 7; ++i) {
        QDate d = first.addDays(i);
        QString txt = hariSingkat(d) + "\n" + QString::number(d.day()) + " " + QString::fromUtf8(BULAN[d.month() - 1]);
        QPushButton* b = mkButton(txt, "dateBtn");
        b->setCheckable(true);
        b->setChecked(d == cur);
        b->setMinimumHeight(52);
        connect(b, &QPushButton::clicked, this, [this, d]() {
            if (st_.phase == 0) { st_.date = d; if (st_.dateBack < d) st_.dateBack = d; }
            else st_.dateBack = d;
            QString tgl = tglLengkap(st_.date);
            if (st_.roundTrip) tgl += " (pergi) / " + tglLengkap(st_.dateBack) + " (pulang)";
            engine_.setTravelContext(tgl.toStdString(), st_.pax);
            runSearch();
        });
        dateLay_->addWidget(b, 1);
    }
}

void MainWindow::rebuildFilterWidgets() {
    building_ = true;
    clearLayout(opLay_);
    opChecks_.clear();

    std::map<std::string, int> ops;                 // nama operator -> jumlah tiket
    long mn = 0, mx = 0;
    for (const Ticket& t : base_) {
        ++ops[t.operatorName];
        if (mn == 0 || t.harga < mn) mn = t.harga;
        if (t.harga > mx) mx = t.harga;
    }
    for (const auto& kv : ops) {
        auto* c = new QCheckBox(q(kv.first) + "  (" + QString::number(kv.second) + ")");
        c->setChecked(true);
        c->setProperty("op", q(kv.first));
        opLay_->addWidget(c);
        opChecks_.push_back(c);
        connect(c, &QCheckBox::toggled, this, &MainWindow::onFiltersChanged);
    }
    if (ops.empty()) opLay_->addWidget(mkLabel("(tidak ada)", "muted"));

    int lo = (int)(mn / 1000), hi = (int)((mx + 999) / 1000);
    priceSlider_->setRange(lo, hi);
    priceSlider_->setValue(hi);
    priceSlider_->setEnabled(hi > lo);
    priceLabel_->setText("Maks. " + rp((long)hi * 1000));
    building_ = false;
}

void MainWindow::onResetFilters() {
    building_ = true;
    for (QCheckBox* c : tm_) c->setChecked(false);
    fBag_->setChecked(false);
    fMeal_->setChecked(false);
    sortBox_->setCurrentIndex(0);
    sortAlgo_->setCurrentIndex(0);
    building_ = false;
    rebuildFilterWidgets();
    applyFilters();
}

void MainWindow::onFiltersChanged() { applyFilters(); }

void MainWindow::applyFilters() {
    if (building_ || !searched_) return;

    std::set<std::string> ops;
    for (QCheckBox* c : opChecks_)
        if (c->isChecked()) ops.insert(c->property("op").toString().toStdString());
    bool anyTime = false;
    for (QCheckBox* c : tm_) anyTime = anyTime || c->isChecked();
    long maxP = (long)priceSlider_->value() * 1000;
    priceLabel_->setText("Maks. " + rp(maxP));

    // Filter linear
    std::vector<Ticket> v;
    for (const Ticket& t : base_) {
        if (!ops.count(t.operatorName)) continue;
        if (priceSlider_->isEnabled() && t.harga > maxP) continue;
        if (anyTime) {
            int slot = std::min(3, t.berangkat / 360);
            if (!tm_[slot]->isChecked()) continue;
        }
        if (fBag_->isChecked() && !t.bagasi) continue;
        if (fMeal_->isChecked() && !t.makan) continue;
        v.push_back(t);
    }

    // Sorting (Merge Sort / Quick Sort buatan sendiri)
    int s = sortBox_->currentIndex();
    bool quick = sortAlgo_->currentIndex() == 1;
    long long cmpCount = 0;
    auto key = [s](const Ticket& t) -> long long {
        switch (s) {
        case 0: return t.harga;
        case 1: return -(long long)t.harga;
        case 2: return t.durasi;
        case 3: return t.berangkat;
        default: return -(long long)t.berangkat;
        }
    };
    auto cmp = [&](const Ticket& a, const Ticket& b) {
        ++cmpCount;
        long long ka = key(a), kb = key(b);
        if (ka != kb) return ka < kb;
        return a.id < b.id;
    };
    auto t0 = std::chrono::steady_clock::now();
    if (quick) quickSort(v, cmp); else mergeSort(v, cmp);
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count();

    shown_ = v;
    resInfo_->setText(QString("%1 tiket ditemukan  \u00B7  Linear Search memeriksa %2 data  \u00B7  %3: %4 perbandingan, %5 \u00B5s")
                          .arg(shown_.size()).arg(engine_.tickets().size())
                          .arg(quick ? QString("Quick Sort") : QString("Merge Sort")).arg(cmpCount).arg((long long)us));
    renderCards();
}

void MainWindow::renderCards() {
    clearLayout(cardsLay_);

    if (shown_.empty()) {
        auto* box = mkCard();
        auto* bl = new QVBoxLayout(box);
        bl->setContentsMargins(26, 24, 26, 24);
        bl->setSpacing(8);
        if (base_.empty()) {
            bl->addWidget(mkLabel(st_.pesawat ? "Belum ada penerbangan langsung untuk rute ini" : "Belum ada kereta langsung untuk rute ini", "h2"));
            RouteResult r = engine_.route(st_.from, st_.to, true, st_.pesawat ? "Pesawat" : "Kereta");
            if (r.found) {
                QStringList names;
                for (int c : r.path) names << cityName(c);
                auto* l = mkLabel("Tapi kamu bisa transit! Rute termurah (Dijkstra): " + names.join(QStringLiteral("  \u2192  ")) +
                                  "  \u00B7  total " + rp(r.total), "muted");
                l->setWordWrap(true);
                bl->addWidget(l);
                auto* b = mkButton("Lihat Rute Transit Lengkap", "primary");
                connect(b, &QPushButton::clicked, this, &MainWindow::onShowTransitRoute);
                bl->addWidget(b, 0, Qt::AlignLeft);
            } else {
                bl->addWidget(mkLabel("Tidak ada rute yang menghubungkan kedua kota. Coba ganti moda atau kota lain.", "muted"));
            }
        } else {
            bl->addWidget(mkLabel("Tidak ada tiket yang cocok dengan filter", "h2"));
            bl->addWidget(mkLabel("Coba longgarkan filter atau tekan Reset.", "muted"));
        }
        cardsLay_->addWidget(box);
        return;
    }
    for (const Ticket& t : shown_) cardsLay_->addWidget(makeTicketCard(t));
}

void MainWindow::onShowTransitRoute() {
    int a = routeFrom_->findData(st_.from), b = routeTo_->findData(st_.to);
    if (a >= 0) routeFrom_->setCurrentIndex(a);
    if (b >= 0) routeTo_->setCurrentIndex(b);
    routeMode_->setCurrentIndex(0);
    routeModa_->setCurrentIndex(st_.pesawat ? 1 : 2);
    goPage(3);
    onRoute();
}

QWidget* MainWindow::makeTicketCard(const Ticket& t) {
    const bool pes = (t.mode == "Pesawat");
    auto* card = mkCard("ticketCard");
    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(20, 14, 20, 14);
    outer->setSpacing(10);

    // ---- baris atas: operator + kelas ----
    auto* top = new QHBoxLayout;
    top->setSpacing(10);
    top->addWidget(mkLabel((pes ? QStringLiteral("\u2708  ") : QStringLiteral("\U0001F686  ")) + q(t.operatorName), "opName"));
    top->addWidget(mkLabel(q(t.kode), "muted"));
    top->addStretch();
    top->addWidget(mkLabel(q(t.kelas), "badgeBlue"));
    outer->addLayout(top);

    // ---- baris tengah ----
    auto* mid = new QHBoxLayout;
    mid->setSpacing(22);

    int arr = t.berangkat + t.durasi;
    auto* dep = new QVBoxLayout;
    dep->setSpacing(1);
    dep->addWidget(mkLabel(q(formatJam(t.berangkat)), "timeBig"));
    dep->addWidget(mkLabel(q(engine_.cityCode(t.from, pes)), "codeBold"));
    dep->addWidget(mkLabel(q(engine_.terminalName(t.from, pes)), "muted"));
    mid->addLayout(dep);

    auto* md = new QVBoxLayout;
    md->setSpacing(4);
    auto* dur = mkLabel(q(formatDurasi(t.durasi)), "muted");
    dur->setAlignment(Qt::AlignCenter);
    auto* line = new QFrame;
    line->setObjectName("flightLine");
    line->setMinimumWidth(110);
    auto* direct = mkLabel("Langsung", "muted");
    direct->setAlignment(Qt::AlignCenter);
    md->addStretch();
    md->addWidget(dur);
    md->addWidget(line);
    md->addWidget(direct);
    md->addStretch();
    mid->addLayout(md, 1);

    auto* ar = new QVBoxLayout;
    ar->setSpacing(1);
    QString arrTxt = q(formatJam(arr));
    if (arr >= 1440) arrTxt += "  (+" + QString::number(arr / 1440) + " hari)";
    ar->addWidget(mkLabel(arrTxt, "timeBig"));
    ar->addWidget(mkLabel(q(engine_.cityCode(t.to, pes)), "codeBold"));
    ar->addWidget(mkLabel(q(engine_.terminalName(t.to, pes)), "muted"));
    mid->addLayout(ar);

    auto* sep = new QFrame;
    sep->setObjectName("vsep");
    mid->addWidget(sep);

    auto* pr = new QVBoxLayout;
    pr->setSpacing(3);
    auto* price = mkLabel(rp(t.harga), "price");
    price->setAlignment(Qt::AlignRight);
    pr->addWidget(price);
    auto* per = mkLabel(st_.pax > 1 ? "/pax  \u00B7  total " + rp((long)t.harga * st_.pax) : QString("/pax"), "muted");
    per->setAlignment(Qt::AlignRight);
    pr->addWidget(per);
    QPushButton* pick = (t.kursi > 0) ? mkButton("Pilih", "cta") : mkButton("Waiting List", "ghost");
    pick->setMinimumWidth(130);
    QString id = q(t.id);
    connect(pick, &QPushButton::clicked, this, [this, id]() { pickTicket(id); });
    pr->addWidget(pick);
    mid->addLayout(pr);
    outer->addLayout(mid);

    // ---- baris bawah: fasilitas & kursi ----
    auto* sepH = new QFrame;
    sepH->setObjectName("hsep");
    outer->addWidget(sepH);
    auto* bot = new QHBoxLayout;
    bot->setSpacing(8);
    if (pes) bot->addWidget(mkLabel(t.bagasi ? QStringLiteral("\U0001F9F3 Bagasi 20 kg") : QString("Tanpa bagasi"), t.bagasi ? "badgeGreen" : "badge"));
    else     bot->addWidget(mkLabel("Bagasi gratis", "badgeGreen"));
    if (t.makan) bot->addWidget(mkLabel(QStringLiteral("\U0001F37D Makanan"), "badgeGreen"));
    if (t.kursi == 0)      bot->addWidget(mkLabel("Kursi habis  \u00B7  masuk waiting list", "badgeRed"));
    else if (t.kursi <= 3) bot->addWidget(mkLabel("Sisa " + QString::number(t.kursi) + " kursi!", "badgeOrange"));
    else                   bot->addWidget(mkLabel(QString::number(t.kursi) + " kursi tersedia", "badge"));
    bot->addStretch();
    bot->addWidget(mkLabel("ID " + q(t.id), "muted"));
    outer->addLayout(bot);
    return card;
}

void MainWindow::pickTicket(const QString& id) {
    std::string msg;
    bool ok = engine_.addToCart(id.toStdString(), msg);
    statusBar()->showMessage(q(msg));
    refreshCart();
    if (!ok) { QMessageBox::information(this, "Keranjang", q(msg)); return; }

    if (st_.roundTrip && st_.phase == 0) {          // lanjut pilih tiket pulang
        st_.phase = 1;
        std::swap(st_.from, st_.to);
        runSearch();
        statusBar()->showMessage(q(msg) + "  Sekarang pilih tiket pulang.");
    } else {
        goPage(4);
    }
}

// ====================================================================
//  KATALOG - semua tiket + sorting & searching (materi Struktur Data)
// ====================================================================
QWidget* MainWindow::buildCatalogPage() {
    auto* page = new QWidget;
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(48, 22, 48, 28);
    root->setSpacing(14);
    root->addWidget(mkLabel("Katalog Tiket", "h1"));
    root->addWidget(mkLabel("Jelajahi seluruh tiket, urutkan dengan Merge Sort / Quick Sort, dan cari dengan Linear Search atau Binary Search.", "muted"));

    // ---- sorting ----
    auto* cSort = mkCard();
    auto* hs = new QHBoxLayout(cSort);
    hs->setContentsMargins(18, 14, 18, 14);
    hs->setSpacing(10);
    critBox_ = new QComboBox;  critBox_->addItems({"Harga", "Waktu Keberangkatan", "Durasi Perjalanan"});
    orderBox_ = new QComboBox; orderBox_->addItems({"Naik (termurah / terawal)", "Turun (termahal / terakhir)"});
    algoBox_ = new QComboBox;  algoBox_->addItems({"Merge Sort", "Quick Sort"});
    auto* bSort = mkButton("Urutkan", "primary");
    auto* bAll  = mkButton("Tampilkan Semua", "ghost");
    hs->addWidget(mkLabel("Urutkan", "h3"));
    hs->addWidget(critBox_); hs->addWidget(orderBox_); hs->addWidget(algoBox_);
    hs->addWidget(bSort); hs->addWidget(bAll); hs->addStretch();
    root->addWidget(cSort);

    // ---- searching ----
    auto* cSearch = mkCard();
    auto* gl = new QGridLayout(cSearch);
    gl->setContentsMargins(18, 14, 18, 14);
    gl->setHorizontalSpacing(10);
    gl->setVerticalSpacing(8);
    srcFromBox_ = new QComboBox; srcToBox_ = new QComboBox; srcModeBox_ = new QComboBox;
    srcFromBox_->addItem("(Semua kota asal)"); srcToBox_->addItem("(Semua kota tujuan)");
    for (const City& c : engine_.cities()) { srcFromBox_->addItem(q(c.nama)); srcToBox_->addItem(q(c.nama)); }
    srcFromBox_->setMaxVisibleItems(15); srcToBox_->setMaxVisibleItems(15);
    srcModeBox_->addItems({"Semua moda", "Pesawat", "Kereta"});
    auto* bCity = mkButton("Cari (Linear Search)", "primary");
    gl->addWidget(mkLabel("Kota asal / tujuan / moda", "h3"), 0, 0);
    gl->addWidget(srcFromBox_, 0, 1); gl->addWidget(srcToBox_, 0, 2); gl->addWidget(srcModeBox_, 0, 3); gl->addWidget(bCity, 0, 4);

    idEdit_ = new QLineEdit; idEdit_->setPlaceholderText("contoh: TK0017");
    auto* bId = mkButton("Cari ID (Binary Search)", "primary");
    gl->addWidget(mkLabel("ID Tiket", "h3"), 1, 0);
    gl->addWidget(idEdit_, 1, 1, 1, 3); gl->addWidget(bId, 1, 4);

    minPrice_ = new QSpinBox; maxPrice_ = new QSpinBox;
    const int hMaks = ((int)engine_.hargaMaksimum() + 99999) / 100000 * 100000;   // dibulatkan ke atas per Rp 100.000
    for (QSpinBox* sp : {minPrice_, maxPrice_}) { sp->setRange(0, hMaks + 100000); sp->setSingleStep(50000); sp->setPrefix("Rp "); }
    minPrice_->setValue(0); maxPrice_->setValue(hMaks);
    auto* bPrice = mkButton("Cari Rentang (Binary Search)", "primary");
    gl->addWidget(mkLabel("Rentang harga", "h3"), 2, 0);
    gl->addWidget(minPrice_, 2, 1); gl->addWidget(maxPrice_, 2, 2); gl->addWidget(bPrice, 2, 4);
    gl->setColumnStretch(1, 2); gl->setColumnStretch(2, 2); gl->setColumnStretch(3, 1);
    root->addWidget(cSearch);

    // ---- tabel ----
    ticketTable_ = makeTable({"ID", "Moda", "Operator", "Kode", "Kelas", "Asal", "Tujuan", "Berangkat", "Tiba", "Durasi", "Harga", "Kursi"});
    ticketTable_->setMinimumHeight(380);
    root->addWidget(ticketTable_, 1);

    infoLabel_ = mkLabel("", "info");
    root->addWidget(infoLabel_);
    auto* bAdd = mkButton("Tambah Tiket Terpilih ke Keranjang", "cta");
    root->addWidget(bAdd, 0, Qt::AlignLeft);

    connect(bSort,  &QPushButton::clicked, this, &MainWindow::onSort);
    connect(bAll,   &QPushButton::clicked, this, &MainWindow::onShowAll);
    connect(bCity,  &QPushButton::clicked, this, &MainWindow::onSearchCity);
    connect(bId,    &QPushButton::clicked, this, &MainWindow::onSearchId);
    connect(idEdit_, &QLineEdit::returnPressed, this, &MainWindow::onSearchId);
    connect(bPrice, &QPushButton::clicked, this, &MainWindow::onSearchPrice);
    connect(bAdd,   &QPushButton::clicked, this, &MainWindow::onAddToCart);
    return pageWrap(page);
}

void MainWindow::showTickets(const std::vector<Ticket>& v) {
    view_ = v;
    ticketTable_->setRowCount((int)v.size());
    for (int r = 0; r < (int)v.size(); ++r) {
        const Ticket& t = v[r];
        bool pes = (t.mode == "Pesawat");
        setCell(ticketTable_, r, 0, q(t.id), true);
        setCell(ticketTable_, r, 1, q(t.mode), true);
        setCell(ticketTable_, r, 2, q(t.operatorName));
        setCell(ticketTable_, r, 3, q(t.kode), true);
        setCell(ticketTable_, r, 4, q(t.kelas), true);
        setCell(ticketTable_, r, 5, cityName(t.from) + " (" + q(engine_.cityCode(t.from, pes)) + ")");
        setCell(ticketTable_, r, 6, cityName(t.to) + " (" + q(engine_.cityCode(t.to, pes)) + ")");
        setCell(ticketTable_, r, 7, q(formatJam(t.berangkat)), true);
        setCell(ticketTable_, r, 8, q(formatJam(t.berangkat + t.durasi)), true);
        setCell(ticketTable_, r, 9, q(formatDurasi(t.durasi)), true);
        setCell(ticketTable_, r, 10, q(formatRupiah(t.harga)));
        setCell(ticketTable_, r, 11, QString::number(t.kursi), true);
    }
}

void MainWindow::syncSeats() {       // sinkronkan sisa kursi setelah booking / pembatalan
    std::vector<Ticket> v = view_;
    for (Ticket& t : v)
        if (const Ticket* p = engine_.findById(t.id)) t.kursi = p->kursi;
    showTickets(v);
    if (searched_) {                  // segarkan juga kartu hasil pencarian
        for (Ticket& t : base_)
            if (const Ticket* p = engine_.findById(t.id)) t.kursi = p->kursi;
        applyFilters();
    }
}

void MainWindow::onShowAll() {
    showTickets(engine_.tickets());
    infoLabel_->setText(QString("Menampilkan semua %1 tiket (urut berdasarkan ID).").arg(engine_.tickets().size()));
}

void MainWindow::onSort() {
    int crit = critBox_->currentIndex();
    bool asc = orderBox_->currentIndex() == 0;
    bool quick = algoBox_->currentIndex() == 1;

    std::vector<Ticket> v = engine_.tickets();
    long long cmpCount = 0;
    auto key = [crit](const Ticket& t) -> long long {
        return crit == 0 ? t.harga : (crit == 1 ? t.berangkat : t.durasi);
    };
    auto cmp = [&](const Ticket& a, const Ticket& b) {
        ++cmpCount;
        long long ka = key(a), kb = key(b);
        if (ka != kb) return asc ? ka < kb : ka > kb;
        return a.id < b.id;
    };

    auto t0 = std::chrono::steady_clock::now();
    if (quick) quickSort(v, cmp); else mergeSort(v, cmp);
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count();

    showTickets(v);
    infoLabel_->setText(QString("%1  \u00B7  kriteria: %2 (%3)  \u00B7  %4 data  \u00B7  %5 perbandingan  \u00B7  %6 mikrodetik")
        .arg(quick ? QString("Quick Sort") : QString("Merge Sort"), critBox_->currentText(), asc ? QString("naik") : QString("turun"))
        .arg(v.size()).arg(cmpCount).arg((long long)us));
}

void MainWindow::onSearchCity() {
    int f = srcFromBox_->currentIndex() - 1;   // -1 = semua
    int t = srcToBox_->currentIndex() - 1;
    int m = srcModeBox_->currentIndex();       // 0 semua, 1 pesawat, 2 kereta
    const auto& all = engine_.tickets();
    std::vector<int> idx = linearSearchAll(all, [&](const Ticket& k) {
        return (f < 0 || k.from == f) && (t < 0 || k.to == t) &&
               (m == 0 || (m == 1 ? k.mode == "Pesawat" : k.mode == "Kereta"));
    });
    std::vector<Ticket> out;
    for (int i : idx) out.push_back(all[i]);
    showTickets(out);
    infoLabel_->setText(QString("Linear Search: %1 data diperiksa, %2 tiket ditemukan.").arg(all.size()).arg(out.size()));
}

void MainWindow::onSearchId() {
    std::string id = idEdit_->text().trimmed().toUpper().toStdString();
    int steps = 0;
    const Ticket* p = engine_.findById(id, &steps);
    std::vector<Ticket> out;
    if (p) out.push_back(*p);
    showTickets(out);
    infoLabel_->setText(p ? QString("Binary Search: tiket %1 ditemukan dalam %2 langkah (dari %3 data).")
                                .arg(q(id)).arg(steps).arg(engine_.tickets().size())
                          : QString("Binary Search: tiket \"%1\" tidak ditemukan (%2 langkah).").arg(q(id)).arg(steps));
}

void MainWindow::onSearchPrice() {
    int lo = minPrice_->value(), hi = maxPrice_->value();
    if (lo > hi) std::swap(lo, hi);
    std::vector<Ticket> v = engine_.tickets();
    mergeSort(v, [](const Ticket& a, const Ticket& b) {          // binary search butuh data terurut
        if (a.harga != b.harga) return a.harga < b.harga;
        return a.id < b.id;
    });
    auto kf = [](const Ticket& t) { return t.harga; };
    int s1 = 0, s2 = 0;
    int li = lowerBoundKey(v, lo, kf, &s1);
    int ri = upperBoundKey(v, hi, kf, &s2);
    std::vector<Ticket> out(v.begin() + li, v.begin() + ri);
    showTickets(out);
    infoLabel_->setText(QString("Binary Search rentang %1 - %2: batas bawah index %3, batas atas index %4 (%5 langkah) -> %6 tiket.")
        .arg(rp(lo), rp(hi)).arg(li).arg(ri).arg(s1 + s2).arg(out.size()));
}

void MainWindow::onAddToCart() {
    QString id = selectedId(ticketTable_);
    if (id.isEmpty()) { statusBar()->showMessage("Pilih satu tiket pada tabel terlebih dahulu."); return; }
    std::string msg;
    engine_.addToCart(id.toStdString(), msg);
    statusBar()->showMessage(q(msg));
    refreshCart();
}

// ====================================================================
//  RUTE TERBAIK - Graph + Dijkstra (termasuk rute transit lintas moda)
// ====================================================================
QWidget* MainWindow::buildRoutePage() {
    auto* page = new QWidget;
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(48, 22, 48, 28);
    root->setSpacing(14);
    root->addWidget(mkLabel("Rute Terbaik antar Kota", "h1"));
    root->addWidget(mkLabel("Tidak ada penerbangan langsung? Cari kombinasi transit termurah atau tercepat dengan algoritma Dijkstra + Min-Heap.", "muted"));

    auto* c = mkCard();
    auto* h = new QHBoxLayout(c);
    h->setContentsMargins(18, 14, 18, 14);
    h->setSpacing(10);
    routeFrom_ = new QComboBox; routeTo_ = new QComboBox; routeMode_ = new QComboBox;
    for (int i = 0; i < (int)engine_.cities().size(); ++i) {
        routeFrom_->addItem(cityName(i), i);
        routeTo_->addItem(cityName(i), i);
    }
    routeFrom_->setMaxVisibleItems(15); routeTo_->setMaxVisibleItems(15);
    routeFrom_->setCurrentIndex(routeFrom_->findData(0));    // Medan
    routeTo_->setCurrentIndex(routeTo_->findData(30));       // Banyuwangi
    routeMode_->addItems({"Termurah (biaya)", "Tercepat (durasi)"});
    routeModa_ = new QComboBox;
    routeModa_->addItems({"Semua moda", "Pesawat", "Kereta"});
    auto* bGo = mkButton("Hitung Rute", "cta");
    auto* bGraph = mkButton("Lihat Graf", "ghost");
    h->addWidget(mkLabel("Asal", "h3"));   h->addWidget(routeFrom_, 1);
    h->addWidget(mkLabel("Tujuan", "h3")); h->addWidget(routeTo_, 1);
    h->addWidget(mkLabel("Kriteria", "h3")); h->addWidget(routeMode_, 1);
    h->addWidget(mkLabel("Moda", "h3")); h->addWidget(routeModa_, 1);
    h->addWidget(bGo); h->addWidget(bGraph);
    root->addWidget(c);

    routeOut_ = new QTextBrowser;
    routeOut_->setMinimumHeight(420);
    routeOut_->setHtml("<p style='color:#687176'>Pilih kota asal, tujuan, dan kriteria, lalu tekan <b>Hitung Rute</b>.</p>");
    root->addWidget(routeOut_, 1);

    bookRouteBtn_ = mkButton("Pesan Rute Ini  \u2192", "cta");
    bookRouteBtn_->setEnabled(false);
    auto* bookRow = new QHBoxLayout;
    bookRow->addStretch();
    bookRow->addWidget(bookRouteBtn_);
    root->addLayout(bookRow);

    connect(bGo,    &QPushButton::clicked, this, &MainWindow::onRoute);
    connect(bGraph, &QPushButton::clicked, this, &MainWindow::onShowGraph);
    connect(bookRouteBtn_, &QPushButton::clicked, this, &MainWindow::onBookRoute);
    return pageWrap(page);
}

static std::string modaDipilih(QComboBox* box) {
    if (box->currentIndex() == 1) return "Pesawat";
    if (box->currentIndex() == 2) return "Kereta";
    return "";
}

void MainWindow::onRoute() {
    int a = routeFrom_->currentData().toInt(), b = routeTo_->currentData().toInt();
    bool byPrice = routeMode_->currentIndex() == 0;
    if (a == b) {
        bookRouteBtn_->setEnabled(false);
        routeOut_->setHtml("<p style='color:#D93025'>Kota asal dan tujuan tidak boleh sama.</p>");
        return;
    }

    RouteResult r = engine_.route(a, b, byPrice, modaDipilih(routeModa_));
    bookRouteBtn_->setEnabled(r.found);
    if (graphView_) graphView_->setPath(r.found ? r.path : std::vector<int>{});
    if (!r.found) {
        routeOut_->setHtml("<p style='color:#D93025'>Tidak ada rute yang menghubungkan kedua kota untuk moda ini.</p>");
        return;
    }

    // tanggal tiap ruas: hari ke-0 = tanggal pencarian, lintas tengah malam -> hari berikutnya
    const QDate base = st_.date;
    auto tgl = [&](long menit) {
        return QLocale().toString(base.addDays((int)(menit / 1440)), "ddd dd MMM");
    };

    QString out = "<div style='font-size:14px'>";
    out += QString("<h2 style='color:#0770CD'>Rute %1 (%2)</h2>")
               .arg(byPrice ? "Termurah" : "Tercepat", routeModa_->currentText());
    QStringList names;
    for (int c : r.path) names << ("<b>" + cityName(c) + "</b>");
    out += "<p style='font-size:15px'>" + names.join("  &#10140;  ") + "</p>";

    out += "<table width='100%' cellspacing='0' cellpadding='9'>";
    out += "<tr bgcolor='#F2F6FA'><th align='left'>No</th><th align='left'>Perjalanan</th><th align='left'>Tiket</th>"
           "<th align='left'>Berangkat</th><th align='left'>Tiba</th><th align='left'>Tunggu</th>"
           "<th align='left'>Durasi</th><th align='right'>Harga</th></tr>";
    long totalHarga = 0;
    for (size_t i = 0; i < r.legs.size(); ++i) {
        const Ticket& t = r.legs[i];
        bool pes = (t.mode == "Pesawat");
        QString row = (i % 2 == 1) ? " bgcolor='#F9FBFD'" : "";
        out += "<tr" + row + ">";
        out += "<td>" + QString::number(i + 1) + "</td>";
        out += "<td><b>" + cityLabel(t.from, pes) + "</b> &#10140; <b>" + cityLabel(t.to, pes) + "</b></td>";
        out += "<td>" + q(t.mode) + " &middot; " + q(t.operatorName) + " " + q(t.kode) + "<br><span style='color:#687176'>"
               + q(t.id) + " &middot; " + q(t.kelas) + "</span></td>";
        out += "<td>" + q(formatJam((int)(r.depAbs[i] % 1440))) + "<br><span style='color:#687176'>" + tgl(r.depAbs[i]) + "</span></td>";
        out += "<td>" + q(formatJam((int)(r.arrAbs[i] % 1440))) + "<br><span style='color:#687176'>" + tgl(r.arrAbs[i]) + "</span></td>";
        out += "<td>" + (i == 0 ? QString("-") : q(formatDurasi(r.tunggu[i]))) + "</td>";
        out += "<td>" + q(formatDurasi(t.durasi)) + "</td>";
        out += "<td align='right' style='color:#FF5E1F'><b>" + rp(t.harga) + "</b></td></tr>";
        totalHarga += t.harga;
    }
    out += "</table><br>";
    out += "<table cellspacing='0' cellpadding='6'>";
    out += QString("<tr><td>Jumlah transit</td><td>: <b>%1 kali</b></td></tr>").arg((int)r.legs.size() - 1);
    out += "<tr><td>Total biaya</td><td>: <b style='color:#FF5E1F'>" + rp(totalHarga) + "</b></td></tr>";
    out += "<tr><td>Lama perjalanan</td><td>: <b>" + q(formatDurasi(r.elapsed)) + "</b> "
           "<span style='color:#687176'>(sudah termasuk waktu tunggu transit)</span></td></tr>";
    out += "</table></div>";
    routeOut_->setHtml(out);
}

// Pesan rute yang sedang ditampilkan: semua ruasnya masuk keranjang lalu dibawa ke Checkout.
void MainWindow::onBookRoute() {
    int a = routeFrom_->currentData().toInt(), b = routeTo_->currentData().toInt();
    bool byPrice = routeMode_->currentIndex() == 0;
    RouteResult r = engine_.route(a, b, byPrice, modaDipilih(routeModa_));
    if (!r.found) { statusBar()->showMessage("Hitung rute terlebih dahulu."); return; }

    int masuk = 0;
    QStringList dilewati;
    for (const Ticket& t : r.legs) {
        std::string msg;
        if (engine_.addToCart(t.id, msg)) ++masuk;
        else dilewati << q(msg);
    }
    refreshCart();
    if (masuk == 0) {
        QMessageBox::information(this, "Rute tidak bisa dipesan", dilewati.join("\n"));
        goPage(4);
        return;
    }
    if (!dilewati.isEmpty())
        QMessageBox::information(this, "Sebagian ruas dilewati", dilewati.join("\n"));
    statusBar()->showMessage(QString("%1 ruas rute ditambahkan ke keranjang. Lengkapi nama lalu checkout.").arg(masuk));
    goPage(4);
}

MainWindow::~MainWindow() {
    saveAll();
}

void MainWindow::onShowGraph() {
    bool byPrice = routeMode_->currentIndex() == 0;
    const Graph& g = engine_.graph(byPrice);
    QString out = QString("<h2 style='color:#0770CD'>Daftar Adjacency</h2><p style='color:#687176'>Bobot sisi = %1</p>")
                      .arg(byPrice ? "harga termurah" : "durasi tersingkat");
    for (int u = 0; u < g.size(); ++u) {
        out += "<p><b>" + cityName(u) + "</b> (" + QString::number((int)g.neighbors(u).size()) + " tujuan)<br>";
        QStringList parts;
        for (const Edge& e : g.neighbors(u))
            parts << (cityName(e.to) + " <span style='color:#687176'>[" + (byPrice ? rp(e.w) : q(formatDurasi(e.w))) + "]</span>");
        out += parts.join(" &nbsp;&middot;&nbsp; ") + "</p>";
    }
    routeOut_->setHtml(out);
}

// ====================================================================
//  KERANJANG & CHECKOUT
// ====================================================================
QWidget* MainWindow::buildCartPage() {
    auto* page = new QWidget;
    auto* root = new QHBoxLayout(page);
    root->setContentsMargins(48, 22, 48, 28);
    root->setSpacing(20);

    // ---------------- kiri: isi keranjang ----------------
    auto* left = mkCard();
    auto* lv = new QVBoxLayout(left);
    lv->setContentsMargins(22, 18, 22, 18);
    lv->setSpacing(10);
    lv->addWidget(mkLabel("Keranjang Perjalanan", "h1"));
    lv->addWidget(mkLabel("Daftar tiket pilihanmu (Array) dengan riwayat aksi untuk Undo (Stack).", "muted"));
    cartTable_ = makeTable({"ID", "Rute", "Moda", "Berangkat", "Harga / pax"});
    cartTable_->setMinimumHeight(260);
    lv->addWidget(cartTable_, 1);
    stackLabel_ = mkLabel("", "muted");
    stackLabel_->setWordWrap(true);
    lv->addWidget(stackLabel_);
    auto* hb = new QHBoxLayout;
    auto* bRemove = mkButton("Hapus Terpilih", "danger");
    auto* bUndo = mkButton("Undo (Stack)", "ghost");
    auto* bMore = mkButton("+ Cari Tiket Lain", "ghost");
    hb->addWidget(bRemove); hb->addWidget(bUndo); hb->addStretch(); hb->addWidget(bMore);
    lv->addLayout(hb);
    root->addWidget(left, 3);

    // ---------------- kanan: detail pemesan & ringkasan ----------------
    auto* right = mkCard();
    auto* rv = new QVBoxLayout(right);
    rv->setContentsMargins(22, 18, 22, 18);
    rv->setSpacing(8);
    rv->addWidget(mkLabel("Detail Pemesan", "h2"));
    rv->addWidget(mkLabel("NAMA PENUMPANG", "fieldLabel"));
    nameEdit_ = new QLineEdit;
    nameEdit_->setPlaceholderText("Sesuai KTP / paspor");
    rv->addWidget(nameEdit_);
    rv->addWidget(mkLabel("KEANGGOTAAN", "fieldLabel"));
    classBox_ = new QComboBox;
    classBox_->addItems({"Reguler", "Member", "VIP"});
    rv->addWidget(classBox_);
    auto* hint = mkLabel("VIP > Member > Reguler: pesananmu diproses lebih dulu lewat Priority Queue (Heap).", "muted");
    hint->setWordWrap(true);
    rv->addWidget(hint);
    rv->addWidget(mkLabel("KODE PROMO", "fieldLabel"));
    auto* promoRow = new QHBoxLayout;
    promoEdit_ = new QLineEdit;
    promoEdit_->setPlaceholderText("contoh: MEMBER10");
    auto* bPromo = mkButton("Terapkan", "ghost");
    promoRow->addWidget(promoEdit_, 1);
    promoRow->addWidget(bPromo);
    rv->addLayout(promoRow);
    promoInfo_ = mkLabel("", "muted");
    promoInfo_->setWordWrap(true);
    rv->addWidget(promoInfo_);
    rv->addWidget(mkSep());
    rv->addWidget(mkLabel("Ringkasan Pesanan", "h3"));
    cartMeta_ = mkLabel("", "muted");
    cartMeta_->setWordWrap(true);
    rv->addWidget(cartMeta_);
    rv->addSpacing(4);
    rv->addWidget(mkLabel("Total Pembayaran", "muted"));
    cartTotal_ = mkLabel("", "priceBig");
    rv->addWidget(cartTotal_);
    rv->addSpacing(6);
    auto* bCheckout = mkButton("Checkout  \u2192", "cta");
    bCheckout->setMinimumHeight(46);
    rv->addWidget(bCheckout);
    rv->addStretch();
    root->addWidget(right, 2);

    connect(bRemove,   &QPushButton::clicked, this, &MainWindow::onRemoveFromCart);
    connect(bUndo,     &QPushButton::clicked, this, &MainWindow::onUndo);
    connect(bMore,     &QPushButton::clicked, this, &MainWindow::onEditSearch);
    connect(bCheckout, &QPushButton::clicked, this, &MainWindow::onCheckout);
    connect(bPromo,    &QPushButton::clicked, this, &MainWindow::onApplyPromo);
    connect(promoEdit_, &QLineEdit::returnPressed, this, &MainWindow::onApplyPromo);
    connect(promoEdit_, &QLineEdit::textChanged, this, [this](const QString&) { refreshPromo(); });
    connect(classBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { refreshPromo(); });
    return pageWrap(page);
}

void MainWindow::refreshCart() {
    const auto& c = engine_.cart();
    cartTable_->setRowCount((int)c.size());
    for (int r = 0; r < (int)c.size(); ++r) {
        const Ticket* t = engine_.findById(c[r]);
        bool pes = t && t->mode == "Pesawat";
        setCell(cartTable_, r, 0, q(c[r]), true);
        setCell(cartTable_, r, 1, t ? cityLabel(t->from, pes) + QStringLiteral("  \u2192  ") + cityLabel(t->to, pes) : QString("?"));
        setCell(cartTable_, r, 2, t ? q(t->mode + " - " + t->operatorName) : QString("?"));
        setCell(cartTable_, r, 3, t ? q(formatJam(t->berangkat)) : QString("?"), true);
        setCell(cartTable_, r, 4, t ? rp(t->harga) : QString("?"));
    }
    refreshPromo();
    cartMeta_->setText(QString("%1 tiket  \u00B7  %2 penumpang\nTanggal: %3")
                           .arg(c.size()).arg(engine_.cartPassengers()).arg(q(engine_.cartDate())));

    QStringList parts;
    for (const CartAction& a : engine_.undoView())
        parts << (QString(a.added ? "tambah " : "hapus ") + q(a.ticketId));
    stackLabel_->setText("Stack undo (atas \u2192 bawah): " + (parts.isEmpty() ? QString("(kosong)") : parts.join(", ")));

    if (navCart_) navCart_->setText(c.empty() ? QString("Keranjang") : QString("Keranjang (%1)").arg(c.size()));
}

// Pratinjau total keranjang setelah kode promo (kelas keanggotaan ikut dihitung).
void MainWindow::refreshPromo() {
    if (!promoEdit_ || !promoInfo_ || !cartTotal_) return;
    std::string kode = promoEdit_->text().trimmed().toStdString();
    int prio = classBox_->currentIndex() + 1;
    std::string msg;
    long total  = engine_.cartTotalWith(kode, prio);
    long normal = engine_.cartTotalWith("", prio);
    cartTotal_->setText(rp(total));
    if (kode.empty()) {
        promoInfo_->setText("Kode tersedia: MEMBER10 (Member, -10%), VIP15 (VIP, -15%), KERETA20 (tiket kereta, -20%).");
    } else if (engine_.validatePromo(kode, prio, msg)) {
        const PromoDef* p = findPromo(kode);
        promoInfo_->setText(QString("Kode %1 aktif. Kamu hemat %2.").arg(q(p ? p->kode : kode)).arg(rp(normal - total)));
    } else {
        promoInfo_->setText(q(msg));
    }
}

void MainWindow::onApplyPromo() {
    std::string kode = promoEdit_->text().trimmed().toStdString(), msg;
    if (kode.empty() || engine_.validatePromo(kode, classBox_->currentIndex() + 1, msg))
        statusBar()->showMessage("Pengaturan promo diperbarui.");
    else
        statusBar()->showMessage(q(msg));
    refreshPromo();
}

void MainWindow::onRemoveFromCart() {
    QString id = selectedId(cartTable_);
    if (id.isEmpty()) { statusBar()->showMessage("Pilih tiket di keranjang terlebih dahulu."); return; }
    std::string msg;
    engine_.removeFromCart(id.toStdString(), msg);
    statusBar()->showMessage(q(msg));
    refreshCart();
}

void MainWindow::onUndo() {
    std::string msg;
    engine_.undo(msg);
    statusBar()->showMessage(q(msg));
    refreshCart();
}

void MainWindow::onCheckout() {
    std::string msg;
    bool ok = engine_.checkout(nameEdit_->text().trimmed().toStdString(), classBox_->currentIndex() + 1,
                               promoEdit_->text().trimmed().toStdString(), msg);
    if (ok) {
        QMessageBox::information(this, "Checkout berhasil", q(msg) + "\n\nPesananmu masuk antrean dan akan diproses sesuai prioritas.");
        nameEdit_->clear();
        promoEdit_->clear();
        st_.phase = 0;
    } else {
        QMessageBox::warning(this, "Checkout gagal", q(msg));
    }
    refreshCart();
    refreshBooking();
    if (ok) { saveAll(); goPage(5); }
}

// ====================================================================
//  PESANAN SAYA - antrean prioritas, waiting list, riwayat
// ====================================================================
QWidget* MainWindow::buildOrdersPage() {
    auto* page = new QWidget;
    auto* grid = new QGridLayout(page);
    grid->setContentsMargins(48, 22, 48, 28);
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(18);

    auto* title = new QVBoxLayout;
    title->setSpacing(2);
    title->addWidget(mkLabel("Pesanan Saya", "h1"));
    title->addWidget(mkLabel("Pantau antrean pemesanan, waiting list kursi penuh, dan riwayat pesananmu.", "muted"));
    grid->addLayout(title, 0, 0, 1, 2);

    auto* cPend = mkCard();
    auto* vp = new QVBoxLayout(cPend);
    vp->setContentsMargins(20, 16, 20, 16);
    vp->setSpacing(8);
    vp->addWidget(mkLabel("Antrean Pemesanan", "h2"));
    vp->addWidget(mkLabel("Priority Queue (Heap): VIP > Member > Reguler", "muted"));
    pendingTable_ = makeTable({"ID Booking", "Nama", "Kelas", "Pax", "Tiket", "Total"});
    vp->addWidget(pendingTable_, 1);
    auto* bProcess = mkButton("Proses Pesanan Berikutnya", "primary");
    vp->addWidget(bProcess, 0, Qt::AlignLeft);
    grid->addWidget(cPend, 1, 0);

    auto* cWait = mkCard();
    auto* vw = new QVBoxLayout(cWait);
    vw->setContentsMargins(20, 16, 20, 16);
    vw->setSpacing(8);
    vw->addWidget(mkLabel("Waiting List", "h2"));
    vw->addWidget(mkLabel("Queue: kursi penuh. Saat ada pembatalan, kursi diberikan ke VIP dulu, lalu Member, lalu urutan pesan.", "muted"));
    waitTable_ = makeTable({"ID Booking", "Nama", "Tiket", "Pax", "Prioritas"});
    vw->addWidget(waitTable_, 1);
    grid->addWidget(cWait, 1, 1);

    auto* cHist = mkCard();
    auto* vh = new QVBoxLayout(cHist);
    vh->setContentsMargins(20, 16, 20, 16);
    vh->setSpacing(8);
    vh->addWidget(mkLabel("Riwayat Pemesanan", "h2"));
    historyTable_ = makeTable({"ID Booking", "Nama", "Kelas", "Pax", "Terkonfirmasi", "Menunggu", "Total", "Status", "Promo"});
    historyTable_->setMinimumHeight(200);
    vh->addWidget(historyTable_);
    auto* bCancel = mkButton("Batalkan Pesanan Terpilih", "danger");
    auto* bTicket = mkButton("Lihat E-Ticket", "primary");
    auto* rowBtn = new QHBoxLayout;
    rowBtn->addWidget(bCancel);
    rowBtn->addWidget(bTicket);
    rowBtn->addStretch();
    vh->addLayout(rowBtn);
    grid->addWidget(cHist, 2, 0, 1, 2);

    grid->setRowStretch(1, 3);
    grid->setRowStretch(2, 3);

    connect(bProcess, &QPushButton::clicked, this, &MainWindow::onProcess);
    connect(bCancel,  &QPushButton::clicked, this, &MainWindow::onCancel);
    connect(bTicket, &QPushButton::clicked, this, &MainWindow::onShowETicket);
    return pageWrap(page);
}

void MainWindow::refreshBooking() {
    // antrean prioritas
    auto pend = engine_.pendingView();
    pendingTable_->setRowCount((int)pend.size());
    for (int r = 0; r < (int)pend.size(); ++r) {
        const BookingRequest& b = pend[r];
        setCell(pendingTable_, r, 0, q(b.idBooking), true);
        setCell(pendingTable_, r, 1, q(b.nama));
        setCell(pendingTable_, r, 2, q(namaPrioritas(b.prioritas)), true);
        setCell(pendingTable_, r, 3, QString::number(b.penumpang), true);
        setCell(pendingTable_, r, 4, QString::number(b.ticketIds.size()), true);
        setCell(pendingTable_, r, 5, rp(engine_.sumPrice(b.ticketIds) * b.penumpang));
    }
    // waiting list
    auto wl = engine_.waitingView();
    waitTable_->setRowCount((int)wl.size());
    for (int r = 0; r < (int)wl.size(); ++r) {
        setCell(waitTable_, r, 0, q(wl[r].idBooking), true);
        setCell(waitTable_, r, 1, q(wl[r].nama));
        setCell(waitTable_, r, 2, q(wl[r].ticketId), true);
        setCell(waitTable_, r, 3, QString::number(wl[r].penumpang), true);
        setCell(waitTable_, r, 4, q(namaPrioritas(wl[r].prioritas)), true);
    }
    // riwayat
    const auto& h = engine_.history();
    historyTable_->setRowCount((int)h.size());
    for (int r = 0; r < (int)h.size(); ++r) {
        const BookingRecord& b = h[r];
        QStringList conf, wait;
        for (const auto& s : b.confirmed) conf << q(s);
        for (const auto& s : b.waiting)   wait << q(s);
        setCell(historyTable_, r, 0, q(b.idBooking), true);
        setCell(historyTable_, r, 1, q(b.nama));
        setCell(historyTable_, r, 2, q(namaPrioritas(b.prioritas)), true);
        setCell(historyTable_, r, 3, QString::number(b.penumpang), true);
        setCell(historyTable_, r, 4, conf.isEmpty() ? QString("-") : conf.join(", "));
        setCell(historyTable_, r, 5, wait.isEmpty() ? QString("-") : wait.join(", "));
        setCell(historyTable_, r, 6, rp(b.total));
        setCell(historyTable_, r, 7, b.aktif ? QString("Aktif") : QString("Dibatalkan"), true);
        setCell(historyTable_, r, 8, b.kodePromo.empty() ? QString("-") : q(b.kodePromo), true);
    }
}

void MainWindow::onProcess() {
    std::string msg;
    bool ok = engine_.processNext(msg);
    if (ok) QMessageBox::information(this, "Pemesanan diproses", q(msg));
    else    statusBar()->showMessage(q(msg));
    refreshBooking();
    syncSeats();
    saveAll();
}

void MainWindow::onCancel() {
    QString id = selectedId(historyTable_);
    if (id.isEmpty()) { statusBar()->showMessage("Pilih pesanan pada tabel riwayat terlebih dahulu."); return; }
    std::string msg;
    bool ok = engine_.cancelBooking(id.toStdString(), msg);
    if (ok) QMessageBox::information(this, "Pembatalan", q(msg));
    else    statusBar()->showMessage(q(msg));
    refreshBooking();
    syncSeats();
    saveAll();
}

// ====================================================================
//  INDEKS HARGA - Binary Search Tree
// ====================================================================
QWidget* MainWindow::buildTreePage() {
    auto* page = new QWidget;
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(48, 22, 48, 28);
    root->setSpacing(14);
    root->addWidget(mkLabel("Indeks Harga Tiket (BST)", "h1"));
    root->addWidget(mkLabel("Binary Search Tree dengan kunci (harga, ID): kiri = lebih murah, kanan = lebih mahal.", "muted"));

    auto* c = mkCard();
    auto* h = new QHBoxLayout(c);
    h->setContentsMargins(18, 14, 18, 14);
    h->setSpacing(10);
    auto* b1 = mkButton("Struktur Pohon", "primary");
    auto* b2 = mkButton("In-order (terurut)", "primary");
    auto* b3 = mkButton("Termurah & Termahal", "primary");
    treeMin_ = new QSpinBox; treeMax_ = new QSpinBox;
    for (QSpinBox* s : {treeMin_, treeMax_}) { s->setRange(0, 20000000); s->setSingleStep(50000); s->setPrefix("Rp "); }
    treeMin_->setValue(300000); treeMax_->setValue(700000);
    auto* b4 = mkButton("Query Rentang", "cta");
    h->addWidget(b1); h->addWidget(b2); h->addWidget(b3);
    h->addStretch();
    h->addWidget(treeMin_); h->addWidget(treeMax_); h->addWidget(b4);
    root->addWidget(c);

    treeInfo_ = mkLabel("", "info");
    treeInfo_->setText(QString("Jumlah node: %1  \u00B7  Tinggi pohon: %2")
                           .arg(engine_.tree().size()).arg(engine_.tree().height()));
    root->addWidget(treeInfo_);

    treeOut_ = new QPlainTextEdit;
    treeOut_->setReadOnly(true);
    treeOut_->setLineWrapMode(QPlainTextEdit::NoWrap);
    treeOut_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    treeOut_->setMinimumHeight(460);
    root->addWidget(treeOut_, 1);

    bstCount_ = new QSpinBox;
    bstCount_->setRange(3, 540);
    bstCount_->setValue(15);
    auto* bGambar = mkButton("Gambar Pohon", "primary");
    bstView_ = new BstView;
    bstView_->rebuild(engine_.tickets(), 15);
    auto* hh = new QHBoxLayout;
    hh->addWidget(mkLabel("Jumlah tiket di pohon:", "h3"));
    hh->addWidget(bstCount_);
    hh->addWidget(bGambar);
    hh->addStretch();
    root->addLayout(hh);
    root->addWidget(bstView_);
    connect(bGambar, &QPushButton::clicked, this, [this]() { bstView_->rebuild(engine_.tickets(), bstCount_->value()); });
    connect(b1, &QPushButton::clicked, this, &MainWindow::onTreeStructure);
    connect(b2, &QPushButton::clicked, this, &MainWindow::onTreeInorder);
    connect(b3, &QPushButton::clicked, this, &MainWindow::onTreeMinMax);
    connect(b4, &QPushButton::clicked, this, &MainWindow::onTreeRange);
    return pageWrap(page);
}

namespace {
QString describeTicket(const Ticket& t, const Engine& e) {
    bool pes = (t.mode == "Pesawat");
    return QString("%1 | %2 -> %3 | %4 %5 %6 | %7")
        .arg(q(t.id), q(e.cityCode(t.from, pes)), q(e.cityCode(t.to, pes)), q(t.mode), q(t.operatorName), q(t.kelas), q(formatRupiah(t.harga)));
}
}

void MainWindow::onTreeStructure() {
    QString out = "STRUKTUR BST (kanan di atas, kiri di bawah - miringkan kepala ke kiri untuk melihat pohonnya)\n";
    out += "Akar = tiket yang pertama kali dimasukkan; kiri = lebih murah, kanan = lebih mahal.\n\n";
    for (const std::string& line : engine_.tree().outline()) out += q(line) + "\n";
    treeOut_->setPlainText(out);
}

void MainWindow::onTreeInorder() {
    QString out = "TRAVERSAL IN-ORDER (kiri - akar - kanan) = tiket terurut dari termurah\n\n";
    int no = 1;
    for (const Ticket& t : engine_.tree().inorder()) out += QString("%1. ").arg(no++, 3) + describeTicket(t, engine_) + "\n";
    treeOut_->setPlainText(out);
}

void MainWindow::onTreeMinMax() {
    const Ticket* lo = engine_.tree().minimum();
    const Ticket* hi = engine_.tree().maximum();
    QString out = "Pencarian min/max dengan menelusuri anak kiri / kanan sampai ujung pohon.\n\n";
    if (lo) out += "TERMURAH : " + describeTicket(*lo, engine_) + "\n";
    if (hi) out += "TERMAHAL : " + describeTicket(*hi, engine_) + "\n";
    treeOut_->setPlainText(out);
}

void MainWindow::onTreeRange() {
    int lo = treeMin_->value(), hi = treeMax_->value();
    if (lo > hi) std::swap(lo, hi);
    auto res = engine_.tree().range(lo, hi);
    QString out = QString("QUERY RENTANG %1 - %2 : %3 tiket\n\n").arg(rp(lo), rp(hi)).arg(res.size());
    for (const Ticket& t : res) out += describeTicket(t, engine_) + "\n";
    treeOut_->setPlainText(out);
}

// ====================================================================
//  VISUALISASI GRAF, ALGORITMA LAB, E-TICKET, DASHBOARD
// ====================================================================
QWidget* MainWindow::buildGraphPage() {
    auto* page = new QWidget;
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(48, 22, 48, 28);
    root->addWidget(mkLabel("Visualisasi Graf Kota", "h1"));
    root->addWidget(mkLabel("Titik = kota, garis = tiket. Jalur oranye = rute terakhir dari halaman Rute Terbaik.", "muted"));
    graphView_ = new GraphView(engine_);
    root->addWidget(graphView_, 1);
    return pageWrap(page);
}

QWidget* MainWindow::buildLabPage() {
    return pageWrap(new LabPage(engine_));
}

void MainWindow::saveAll() {
    std::string m;
    engine_.saveState(DATA_FILE, m);
}

void MainWindow::onShowETicket() {
    QString id = selectedId(historyTable_);
    if (id.isEmpty()) { statusBar()->showMessage("Pilih pesanan pada tabel riwayat terlebih dahulu."); return; }
    std::string teks = engine_.eTicket(id.toStdString());
    if (teks.empty()) { statusBar()->showMessage("E-ticket tidak ditemukan."); return; }

    QDialog dlg(this);
    dlg.setWindowTitle("E-Ticket " + id);
    dlg.setMinimumSize(660, 560);
    auto* v = new QVBoxLayout(&dlg);
    v->setContentsMargins(20, 18, 20, 18);
    auto* kotak = new QPlainTextEdit;
    kotak->setReadOnly(true);
    kotak->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    kotak->setPlainText(q(teks));
    v->addWidget(kotak, 1);

    auto* row = new QHBoxLayout;
    auto* bSimpan = mkButton("Simpan ke File (.txt)", "primary");
    auto* bTutup = mkButton("Tutup", "ghost");
    row->addStretch();
    row->addWidget(bSimpan);
    row->addWidget(bTutup);
    v->addLayout(row);

    connect(bTutup, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(bSimpan, &QPushButton::clicked, this, [this, id]() {
        std::string msg;
        engine_.saveETicket(id.toStdString(), "E-Ticket_" + id.toStdString() + ".txt", msg);
        statusBar()->showMessage(q(msg));
    });
    dlg.exec();
}

QWidget* MainWindow::buildDashboardPage() {
    auto* page = new QWidget;
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(48, 22, 48, 28);
    root->setSpacing(16);
    root->addWidget(mkLabel("Dashboard Statistik", "h1"));
    root->addWidget(mkLabel("Ringkasan pemesanan, okupansi kursi, dan rute terpopuler. Data diperbarui setiap halaman ini dibuka.", "muted"));
    auto* body = new QWidget;
    dashBody_ = new QVBoxLayout(body);
    dashBody_->setContentsMargins(0, 0, 0, 0);
    dashBody_->setSpacing(16);
    root->addWidget(body);
    root->addStretch();
    return pageWrap(page);
}

void MainWindow::refreshDashboard() {
    if (!dashBody_) return;
    clearLayout(dashBody_);
    StatSummary st = engine_.statistik();
    auto pct = [](int a, int b) { return b > 0 ? (a * 100) / b : 0; };
    const int terisi = st.terisiPesawat + st.terisiKereta;
    const int kapasitas = st.kapasitasPesawat + st.kapasitasKereta;

    auto kartu = [](const QString& judul, const QString& nilai, const QString& ket) {
        QFrame* f = mkCard();
        auto* fl = new QVBoxLayout(f);
        fl->setContentsMargins(20, 16, 20, 16);
        fl->setSpacing(4);
        fl->addWidget(mkLabel(judul, "muted"));
        fl->addWidget(mkLabel(nilai, "priceBig"));
        fl->addWidget(mkLabel(ket, "muted"));
        return f;
    };

    auto* cards = new QGridLayout;
    cards->setSpacing(14);
    cards->addWidget(kartu("Total Booking", QString::number(st.totalBooking),
                           QString("%1 aktif, %2 dibatalkan").arg(st.aktif).arg(st.dibatalkan)), 0, 0);
    cards->addWidget(kartu("Pendapatan", rp(st.pendapatan), "dari booking yang aktif"), 0, 1);
    cards->addWidget(kartu("Tiket Terkonfirmasi", QString::number(st.tiketTerkonfirmasi),
                           QString("%1 tiket menunggu di waiting list").arg(st.tiketWaiting)), 0, 2);
    cards->addWidget(kartu("Okupansi Kursi", QString("%1%").arg(pct(terisi, kapasitas)),
                           QString("%1 dari %2 kursi terisi").arg(terisi).arg(kapasitas)), 0, 3);
    dashBody_->addLayout(cards);

    auto* okup = new StatChart;
    okup->setBars({{"Pesawat", (double)pct(st.terisiPesawat, st.kapasitasPesawat)},
                   {"Kereta",  (double)pct(st.terisiKereta,  st.kapasitasKereta)}}, "%");
    auto* kelas = new StatChart;
    kelas->setBars({{"Reguler", (double)st.prioritasCount[1]},
                    {"Member",  (double)st.prioritasCount[2]},
                    {"VIP",     (double)st.prioritasCount[3]}}, " booking");

    auto* baris = new QHBoxLayout;
    baris->setSpacing(14);
    QFrame* c1 = mkCard();
    auto* l1 = new QVBoxLayout(c1);
    l1->setContentsMargins(20, 16, 20, 16);
    l1->addWidget(mkLabel("Okupansi kursi per moda", "h2"));
    l1->addWidget(okup);
    QFrame* c2 = mkCard();
    auto* l2 = new QVBoxLayout(c2);
    l2->setContentsMargins(20, 16, 20, 16);
    l2->addWidget(mkLabel("Booking per keanggotaan", "h2"));
    l2->addWidget(kelas);
    baris->addWidget(c1, 1);
    baris->addWidget(c2, 1);
    dashBody_->addLayout(baris);

    QFrame* c3 = mkCard();
    auto* l3 = new QVBoxLayout(c3);
    l3->setContentsMargins(20, 16, 20, 16);
    l3->addWidget(mkLabel("Rute terpopuler (tiket terkonfirmasi)", "h2"));
    QString html;
    if (st.rutePopuler.empty()) {
        html = "Belum ada tiket terkonfirmasi.";
    } else {
        for (size_t i = 0; i < st.rutePopuler.size(); ++i)
            html += QString("%1. <b>%2</b> &nbsp; %3 tiket<br>")
                        .arg((qulonglong)(i + 1)).arg(q(st.rutePopuler[i].first)).arg(st.rutePopuler[i].second);
    }
    QLabel* daftar = mkLabel(html, "muted");
    daftar->setTextFormat(Qt::RichText);
    daftar->setWordWrap(true);
    l3->addWidget(daftar);
    dashBody_->addWidget(c3);
}
