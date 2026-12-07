#pragma once
#include <QMainWindow>
#include <QDate>
#include <QString>
#include <vector>
#include <utility>
#include "Engine.h"

class QTableWidget;
class QComboBox;
class QLineEdit;
class QSpinBox;
class QLabel;
class QPlainTextEdit;
class QTextBrowser;
class QStackedWidget;
class QPushButton;
class QCheckBox;
class QDateEdit;
class QSlider;
class QVBoxLayout;
class QHBoxLayout;
class QFrame;
class QWidget;
class GraphView;
class BstView;
class StatChart;
class LabPage;

// Antarmuka bergaya aplikasi pemesanan tiket (Traveloka-like):
//   Beranda (form pencarian) -> Hasil (kartu tiket + filter) -> Keranjang -> Pesanan
// ditambah halaman akademik: Katalog (sorting/searching), Rute (graph), Indeks Harga (BST).
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    // navigasi
    void goPage(int idx);
    // Beranda
    void onModeChanged();
    void onSwapCities();
    void onRoundTripToggled(bool on);
    void onSearchTickets();
    // Hasil pencarian
    void onFiltersChanged();
    void onResetFilters();
    void onEditSearch();
    void onShowTransitRoute();
    // Katalog
    void onSort();
    void onShowAll();
    void onSearchCity();
    void onSearchId();
    void onSearchPrice();
    void onAddToCart();
    // Rute
    void onRoute();
    void onShowGraph();
    void onBookRoute();
    // Keranjang & pesanan
    void onRemoveFromCart();
    void onUndo();
    void onCheckout();
    void onApplyPromo();
    void onProcess();
    void onCancel();
    // Pohon
    void onTreeStructure();
    void onTreeInorder();
    void onTreeMinMax();
    void onTreeRange();
    void onShowETicket();

private:
    // ---- pembangun halaman ----
    QWidget* buildHeader();
    QWidget* buildHomePage();
    QWidget* buildResultsPage();
    QWidget* buildCatalogPage();
    QWidget* buildRoutePage();
    QWidget* buildCartPage();
    QWidget* buildOrdersPage();
    QWidget* buildTreePage();
    QWidget* buildGraphPage();
    QWidget* buildLabPage();
    QWidget* buildDashboardPage();
    void refreshDashboard();
    void saveAll();

    // ---- pencarian & hasil ----
    void fillCityCombos();
    void applyPreset(int from, int to, bool pesawat);
    void runSearch();
    void rebuildDateStrip();
    void rebuildFilterWidgets();
    void applyFilters();
    void renderCards();
    void refreshPromo();
    QWidget* makeTicketCard(const Ticket& t);
    void pickTicket(const QString& id);
    bool isPesawat() const;
    QString routeTitle(int from, int to, bool pesawat) const;
    QString cityLabel(int idx, bool pesawat) const;

    // ---- tabel & penyegaran ----
    void showTickets(const std::vector<Ticket>& v);
    void syncSeats();
    void refreshCart();
    void refreshBooking();
    QString cityName(int idx) const;
    QString selectedId(QTableWidget* t) const;

    GraphView* graphView_ = nullptr;
    BstView* bstView_ = nullptr;
    QSpinBox* bstCount_ = nullptr;
    QVBoxLayout* dashBody_ = nullptr;

    Engine engine_;
    std::vector<Ticket> view_;      // data yang tampil di tabel katalog

    // ---- navigasi ----
    QStackedWidget* stack_ = nullptr;
    std::vector<std::pair<QPushButton*, int>> navBtns_;
    QPushButton* navCart_ = nullptr;

    // ---- Beranda ----
    QPushButton *pesawatBtn_ = nullptr, *keretaBtn_ = nullptr;
    QComboBox *fromBox_ = nullptr, *toBox_ = nullptr, *classBox2_ = nullptr;
    QDateEdit *dateOut_ = nullptr, *dateBack_ = nullptr;
    QCheckBox* roundTrip_ = nullptr;
    QSpinBox* paxBox_ = nullptr;
    QPushButton* popularBtns_[8] = {};

    // ---- Hasil ----
    struct SearchState {
        int from = 3, to = 7;
        bool pesawat = true;
        QDate date, dateBack;
        bool roundTrip = false;
        int pax = 1;
        QString kelas;          // kosong = semua kelas
        int phase = 0;          // 0 = tiket pergi, 1 = tiket pulang
    } st_;
    bool searched_ = false;
    bool building_ = false;
    std::vector<Ticket> base_, shown_;
    QLabel *resRoute_ = nullptr, *resMeta_ = nullptr, *resStep_ = nullptr, *resInfo_ = nullptr, *priceLabel_ = nullptr;
    QHBoxLayout* dateLay_ = nullptr;
    QWidget* resBanner_ = nullptr;
    QVBoxLayout* cardsLay_ = nullptr;
    QVBoxLayout* opLay_ = nullptr;
    QCheckBox* tm_[4] = {};
    QCheckBox *fBag_ = nullptr, *fMeal_ = nullptr;
    std::vector<QCheckBox*> opChecks_;
    QSlider* priceSlider_ = nullptr;
    QComboBox *sortBox_ = nullptr, *sortAlgo_ = nullptr;

    // ---- Katalog ----
    QTableWidget* ticketTable_ = nullptr;
    QComboBox *critBox_ = nullptr, *orderBox_ = nullptr, *algoBox_ = nullptr;
    QComboBox *srcFromBox_ = nullptr, *srcToBox_ = nullptr, *srcModeBox_ = nullptr;
    QLineEdit* idEdit_ = nullptr;
    QSpinBox *minPrice_ = nullptr, *maxPrice_ = nullptr;
    QLabel* infoLabel_ = nullptr;

    // ---- Rute ----
    QComboBox *routeFrom_ = nullptr, *routeTo_ = nullptr, *routeMode_ = nullptr, *routeModa_ = nullptr;
    QTextBrowser* routeOut_ = nullptr;
    QPushButton* bookRouteBtn_ = nullptr;

    // ---- Keranjang & pesanan ----
    QTableWidget *cartTable_ = nullptr, *pendingTable_ = nullptr, *waitTable_ = nullptr, *historyTable_ = nullptr;
    QLabel *cartTotal_ = nullptr, *stackLabel_ = nullptr, *cartMeta_ = nullptr;
    QLineEdit* nameEdit_ = nullptr;
    QComboBox* classBox_ = nullptr;
    QLineEdit* promoEdit_ = nullptr;
    QLabel* promoInfo_ = nullptr;

    // ---- Pohon ----
    QPlainTextEdit* treeOut_ = nullptr;
    QLabel* treeInfo_ = nullptr;
    QSpinBox *treeMin_ = nullptr, *treeMax_ = nullptr;
};
