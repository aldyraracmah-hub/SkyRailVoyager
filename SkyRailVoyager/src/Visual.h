#pragma once
// =====================================================================
//  Visual.h - widget visualisasi: Graf kota, pohon BST, grafik dashboard,
//  dan Algorithm Lab (benchmark sorting, searching, dan Dijkstra).
//  Header-only dan tanpa Q_OBJECT, jadi tidak perlu moc.
// =====================================================================
#include <QWidget>
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QFontDatabase>
#include <cmath>
#include <chrono>
#include <memory>
#include <algorithm>
#include <vector>
#include "Engine.h"
#include "Sorting.h"
#include "Searching.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ---------------------------------------------------------------- 1. Graf kota
class GraphView : public QWidget {
public:
    explicit GraphView(const Engine& e, QWidget* parent = nullptr) : QWidget(parent), e_(e) {
        setMinimumSize(640, 520);
    }
    void setPath(const std::vector<int>& p) { path_ = p; update(); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#F2F5F9"));
        const int n = (int)e_.cities().size();
        if (n == 0) return;

        const double cx = width() / 2.0, cy = height() / 2.0;
        const double rad = std::min(width(), height()) / 2.0 - 70;
        std::vector<QPointF> pos(n);
        for (int i = 0; i < n; ++i) {                       // kota disusun melingkar
            double a = 2 * M_PI * i / n - M_PI / 2;
            pos[i] = QPointF(cx + rad * std::cos(a), cy + rad * std::sin(a));
        }

        // semua sisi graf (berarah, bobot = harga termurah)
        p.setPen(QPen(QColor("#C9D3DF"), 1));
        for (int u = 0; u < n; ++u)
            for (const Edge& ed : e_.graph(true).neighbors(u))
                p.drawLine(pos[u], pos[ed.to]);

        // jalur rute terakhir
        p.setPen(QPen(QColor("#FF5E1F"), 3));
        for (size_t i = 0; i + 1 < path_.size(); ++i)
            p.drawLine(pos[path_[i]], pos[path_[i + 1]]);

        std::vector<bool> dilalui(n, false);
        for (int c : path_) if (c >= 0 && c < n) dilalui[c] = true;

        QFont f = font();
        f.setPointSize(9);
        p.setFont(f);
        for (int i = 0; i < n; ++i) {
            p.setPen(Qt::NoPen);
            p.setBrush(dilalui[i] ? QColor("#FF5E1F") : QColor("#0770CD"));
            p.drawEllipse(pos[i], 7, 7);

            // label di luar lingkaran
            QPointF dir = pos[i] - QPointF(cx, cy);
            double len = std::hypot(dir.x(), dir.y());
            if (len > 0) dir /= len;
            QPointF lbl = pos[i] + dir * 18.0;
            p.setPen(QColor("#1A2B3C"));
            p.drawText(QRectF(lbl.x() - 70, lbl.y() - 10, 140, 20), Qt::AlignCenter,
                       QString::fromStdString(e_.cityName(i)));
        }
    }

private:
    const Engine& e_;
    std::vector<int> path_;
};

// ---------------------------------------------------------------- 2. Visualisasi BST
class BstView : public QWidget {
public:
    explicit BstView(QWidget* parent = nullptr) : QWidget(parent) { setMinimumHeight(420); }

    // bangun pohon dari k tiket pertama (urut ID) agar tetap bisa dibaca
    void rebuild(const std::vector<Ticket>& semua, int k) {
        tree_ = std::make_unique<PriceTree>();
        for (int i = 0; i < k && i < (int)semua.size(); ++i) tree_->insert(semua[i]);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#FFFFFF"));
        if (!tree_ || tree_->size() == 0) { p.drawText(rect(), Qt::AlignCenter, "Pohon kosong"); return; }

        auto nodes = tree_->layout();
        const int n = (int)nodes.size();
        int maxDepth = 0;
        for (const auto& nd : nodes) maxDepth = std::max(maxDepth, nd.depth);

        const double dx = (width() - 40.0) / n;                  // posisi x = urutan in-order
        const double dy = (height() - 60.0) / (maxDepth + 1);    // posisi y = kedalaman
        const double R = std::max(3.0, std::min(14.0, dx * 0.4));
        auto pos = [&](const PriceTree::NodeLayout& nd) {
            return QPointF(20 + dx * (nd.x + 0.5), 30 + dy * (nd.depth + 0.5));
        };

        p.setPen(QPen(QColor("#9AA5B1"), 1.5));
        for (const auto& nd : nodes) {
            if (nd.left >= 0)  p.drawLine(pos(nd), pos(nodes[nd.left]));
            if (nd.right >= 0) p.drawLine(pos(nd), pos(nodes[nd.right]));
        }

        const bool beriLabel = n <= 20;                          // label hanya jika cukup lebar
        QFont f = font();
        f.setPointSize(8);
        p.setFont(f);
        for (const auto& nd : nodes) {
            QPointF c = pos(nd);
            p.setPen(Qt::NoPen);
            p.setBrush(nd.depth == 0 ? QColor("#FF5E1F") : QColor("#0770CD"));   // akar oranye
            p.drawEllipse(c, R, R);
            if (beriLabel) {
                p.setPen(QColor("#1A2B3C"));
                p.drawText(QRectF(c.x() - 80, c.y() + R + 2, 160, 16), Qt::AlignCenter,
                           QString::fromStdString(nd.label));
            }
        }
    }

private:
    std::unique_ptr<PriceTree> tree_;
};

// ---------------------------------------------------------------- 3. Grafik batang (dashboard)
class StatChart : public QWidget {
public:
    explicit StatChart(QWidget* parent = nullptr) : QWidget(parent) { setMinimumHeight(240); }

    void setBars(const std::vector<std::pair<QString, double>>& bars, const QString& satuan) {
        bars_ = bars;
        satuan_ = satuan;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#FFFFFF"));
        if (bars_.empty()) { p.drawText(rect(), Qt::AlignCenter, "Belum ada data"); return; }

        const char* palet[] = {"#0770CD", "#FF5E1F", "#22B8CF", "#7950F2"};
        double maks = 1.0;
        for (const auto& b : bars_) maks = std::max(maks, b.second);
        const int n = (int)bars_.size();
        const double slot = (width() - 40.0) / n;
        const double dasar = height() - 44.0;
        const double tinggi = dasar - 30.0;

        QFont f = font();
        f.setPointSize(9);
        p.setFont(f);
        for (int i = 0; i < n; ++i) {
            const double x = 20 + slot * i;
            const double h = tinggi * bars_[i].second / maks;
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(palet[i % 4]));
            p.drawRoundedRect(QRectF(x + slot * 0.2, dasar - h, slot * 0.6, h), 4, 4);
            p.setPen(QColor("#1A2B3C"));
            p.drawText(QRectF(x, dasar - h - 20, slot, 18), Qt::AlignCenter,
                       QString::number(bars_[i].second, 'f', 0) + satuan_);
            p.drawText(QRectF(x, dasar + 6, slot, 20), Qt::AlignCenter, bars_[i].first);
        }
    }

private:
    std::vector<std::pair<QString, double>> bars_;
    QString satuan_;
};

// ---------------------------------------------------------------- 4. Algorithm Lab
class LabPage : public QWidget {
public:
    explicit LabPage(const Engine& e, QWidget* parent = nullptr) : QWidget(parent), e_(e) {
        auto* v = new QVBoxLayout(this);
        v->setContentsMargins(48, 22, 48, 28);
        v->setSpacing(12);
        auto* h = new QHBoxLayout;
        auto* b1 = new QPushButton("Benchmark Pengurutan");
        auto* b2 = new QPushButton("Benchmark Pencarian");
        auto* b3 = new QPushButton("Benchmark Rute (Dijkstra)");
        for (QPushButton* b : {b1, b2, b3}) { b->setObjectName("primary"); h->addWidget(b); }
        h->addStretch();
        v->addLayout(h);
        out_ = new QPlainTextEdit;
        out_->setReadOnly(true);
        out_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        out_->setPlainText("Pilih salah satu benchmark di atas.");
        v->addWidget(out_, 1);
        connect(b1, &QPushButton::clicked, this, [this]() { benchPengurutan(); });
        connect(b2, &QPushButton::clicked, this, [this]() { benchPencarian(); });
        connect(b3, &QPushButton::clicked, this, [this]() { benchRute(); });
    }

private:
    static double ms(std::chrono::steady_clock::time_point t0) {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }

    void benchPengurutan() {
        const auto& semua = e_.tickets();
        QString o = "PENGURUTAN HARGA TIKET: Merge Sort vs Quick Sort\n";
        o += "n      Merge: perbandingan  waktu(ms)   Quick: perbandingan  waktu(ms)   hasil\n";
        for (int n : {100, 300, (int)semua.size()}) {
            if (n > (int)semua.size()) continue;
            std::vector<Ticket> a(semua.begin(), semua.begin() + n);
            std::vector<Ticket> b = a;
            long long cm = 0, cq = 0;
            auto cmpM = [&cm](const Ticket& x, const Ticket& y) { ++cm; return x.harga < y.harga; };
            auto cmpQ = [&cq](const Ticket& x, const Ticket& y) { ++cq; return x.harga < y.harga; };

            auto t0 = std::chrono::steady_clock::now();
            mergeSort(a, cmpM);
            double msM = ms(t0);
            t0 = std::chrono::steady_clock::now();
            quickSort(b, cmpQ);
            double msQ = ms(t0);

            auto kecil = [](const Ticket& x, const Ticket& y) { return x.harga < y.harga; };
            bool ok = std::is_sorted(a.begin(), a.end(), kecil) && std::is_sorted(b.begin(), b.end(), kecil);
            o += QString("%1  %2  %3  %4  %5  %6\n")
                     .arg(n, -6).arg(cm, -19).arg(msM, -10, 'f', 3)
                     .arg(cq, -19).arg(msQ, -10, 'f', 3).arg(ok ? "OK" : "GAGAL");
        }
        o += "\nMerge Sort: O(n log n) dan stabil. Quick Sort: rata-rata O(n log n), terburuk O(n^2).";
        out_->setPlainText(o);
    }

    void benchPencarian() {
        const auto& semua = e_.tickets();
        const int n = (int)semua.size();
        QString o = "PENCARIAN ID TIKET\n";
        o += "Linear search : memeriksa semua data, O(n)\n";
        o += "Binary search : membagi dua ruang pencarian, O(log n), data harus terurut ID\n\n";
        for (int idx : {0, n / 2, n - 1}) {
            const std::string id = semua[idx].id;
            long long lin = 0;
            linearSearchAll(semua, [&](const Ticket& t) { ++lin; return t.id == id; });
            int steps = 0;
            e_.findById(id, &steps);
            o += QString("%1 : linear %2 perbandingan | binary %3 langkah\n")
                     .arg(QString::fromStdString(id)).arg(lin).arg(steps);
        }
        out_->setPlainText(o);
    }

    void benchRute() {
        const int n = (int)e_.cities().size();
        const std::vector<std::pair<int, int>> daftar = {{0, 30}, {3, 7}, {0, 3}, {18, 24}};
        QString o = "RUTE: Dijkstra berbasis jadwal (Termurah vs Tercepat)\n\n";
        for (auto [a, b] : daftar) {
            if (a >= n || b >= n) continue;
            o += QString("%1 -> %2\n").arg(QString::fromStdString(e_.cityName(a)))
                     .arg(QString::fromStdString(e_.cityName(b)));

            auto t0 = std::chrono::steady_clock::now();
            RouteResult murah = e_.route(a, b, true);
            double m1 = ms(t0);
            t0 = std::chrono::steady_clock::now();
            RouteResult cepat = e_.route(a, b, false);
            double m2 = ms(t0);

            if (!murah.found || !cepat.found) { o += "  tidak ada rute\n\n"; continue; }
            o += QString("  Termurah : biaya %1 | lama %2 | transit %3 kali | %4 ms\n")
                     .arg(QString::fromStdString(formatRupiah(murah.total)))
                     .arg(QString::fromStdString(formatDurasi(murah.elapsed)))
                     .arg((int)murah.legs.size() - 1).arg(m1, 0, 'f', 3);
            o += QString("  Tercepat : biaya %1 | lama %2 | transit %3 kali | %4 ms\n\n")
                     .arg(QString::fromStdString(formatRupiah(cepat.total)))
                     .arg(QString::fromStdString(formatDurasi(cepat.elapsed)))
                     .arg((int)cepat.legs.size() - 1).arg(m2, 0, 'f', 3);
        }
        out_->setPlainText(o);
    }

    const Engine& e_;
    QPlainTextEdit* out_ = nullptr;
};
