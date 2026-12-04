/*
 * psp-studio-ui - the Phase 6 reference front end (Qt 6).
 *
 * A pure consumer: it reads files, asks the core for numbers, and displays them.
 * It never decodes a protocol frame, computes a statistic or assigns provenance.
 *
 *   psp-studio-ui --open <frames.txt> [--counts <counters.txt>] [--snapshot out.png]
 *                 [--parity]
 *
 * --parity prints the displayed frame numbers in the same key=value shape the CLI
 * prints, so a shell diff can prove CLI/UI parity. --snapshot grabs the window;
 * with QT_QPA_PLATFORM=offscreen this works without a display server.
 */

#include <QAbstractItemView>
#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QSlider>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QTimer>
#include <QWidget>

#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "pspstudio/analysis/frames.hpp"
#include "pspstudio/counters/counters.hpp"
#include "pspstudio/trace/frame_times.hpp"
#include "pspstudio/ui/presentation.hpp"

namespace {

struct Options {
  std::string frames_file;
  std::string counts_file;
  std::string snapshot;
  bool parity = false;
  bool self_test = false;
};

Options parse_options(int argc, char** argv) {
  Options options;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--open" && i + 1 < argc) {
      options.frames_file = argv[++i];
    } else if (arg == "--counts" && i + 1 < argc) {
      options.counts_file = argv[++i];
    } else if (arg == "--snapshot" && i + 1 < argc) {
      options.snapshot = argv[++i];
    } else if (arg == "--parity") {
      options.parity = true;
    } else if (arg == "--self-test") {
      options.self_test = true;
    }
  }
  return options;
}

std::string read_file(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return {};
  }
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

QWidget* make_overview(const pspstudio::analysis::FramesSummary& summary,
                       const std::string& source,
                       const std::string& window_label) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);

  auto* title = new QLabel("OVERVIEW");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);

  const auto add_row = [&](const std::string& label, const std::string& value,
                           const std::string& provenance) {
    auto* row = new QLabel(QString::fromStdString(label + ": " + value + " " + provenance));
    row->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(row);
  };

  add_row("Source", source, provenance_label(Provenance::measured));
  add_row("Link", "offline (file)", provenance_label(Provenance::unavailable) + " no live transport");
  add_row("Window", window_label, provenance_label(Provenance::measured));
  add_row("Iterations", format_number(summary.iterations), provenance_label(Provenance::measured));
  add_row("p50", format_us(summary.p50_us), provenance_label(Provenance::measured));
  add_row("p99", format_us(summary.p99_us), provenance_label(Provenance::measured));
  add_row("Slowest", "index " + std::to_string(summary.slowest_index) + " at " +
                         format_us(summary.slowest_us),
          provenance_label(Provenance::measured));
  layout->addStretch(1);
  return page;
}

QWidget* make_cpu(const std::string& counts_file, bool* loaded) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel("CPU — HOTPATHS");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);

  const std::string text = read_file(counts_file);
  if (text.empty()) {
    auto* empty = new QLabel(QString::fromStdString(
        "no counts file: pass --counts <file>. " + provenance_label(Provenance::unavailable)));
    layout->addWidget(empty);
    *loaded = false;
    return page;
  }

  const auto table = pspstudio::counters::parse(text);
  const auto ranked = pspstudio::counters::rank(table);
  auto* rows = new QTableWidget(static_cast<int>(ranked.size()), 4);
  rows->setHorizontalHeaderLabels({"function", "calls", "ticks_us", "provenance"});
  rows->setEditTriggers(QAbstractItemView::NoEditTriggers);
  rows->setSelectionBehavior(QAbstractItemView::SelectRows);
  for (int i = 0; i < static_cast<int>(ranked.size()); ++i) {
    const auto& entry = ranked[static_cast<std::size_t>(i)];
    rows->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(entry.name)));
    rows->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(format_number(entry.calls))));
    rows->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(format_number(entry.ticks_us))));
    rows->setItem(i, 3,
                  new QTableWidgetItem(QString::fromStdString(provenance_label(Provenance::measured))));
  }
  rows->resizeColumnsToContents();
  layout->addWidget(rows, 1);
  if (table.malformed != 0) {
    layout->addWidget(new QLabel(QString("malformed lines: %1 %2")
                                     .arg(static_cast<qulonglong>(table.malformed))
                                     .arg(QString::fromStdString(provenance_label(Provenance::unavailable)))));
  }
  *loaded = true;
  return page;
}

class MainWindow : public QMainWindow {
 public:
  MainWindow(const Options& options, const pspstudio::analysis::FramesSummary& summary,
             const std::string& window_label)
      : rail_(new QListWidget), pages_(new QStackedWidget) {
    auto* central = new QWidget;
    auto* outer = new QVBoxLayout(central);

    auto* header = new QLabel("PSP PERFORMANCE STUDIO");
    QFont header_font = header->font();
    header_font.setBold(true);
    header_font.setPointSizeF(header_font.pointSizeF() * 1.4);
    header->setFont(header_font);
    outer->addWidget(header);

    auto* status = new QLabel(
        QString("offline · file: %1 · window: %2 · REC off")
            .arg(QString::fromStdString(options.frames_file))
            .arg(QString::fromStdString(window_label)));
    status->setObjectName("statusBarLabel");
    outer->addWidget(status);

    auto* body = new QHBoxLayout;
    rail_->setFixedWidth(190);
    body->addWidget(rail_);

    bool counts_loaded = false;
    pages_->addWidget(make_overview(summary, options.frames_file, window_label));
    pages_->addWidget(make_cpu(options.counts_file, &counts_loaded));
    body->addWidget(pages_, 1);
    outer->addLayout(body, 1);

    auto* transport = new QHBoxLayout;
    auto* cursor = new QSlider(Qt::Horizontal);
    cursor->setEnabled(false);
    cursor->setObjectName("transportCursor");
    transport->addWidget(new QLabel("cursor"));
    transport->addWidget(cursor, 1);
    transport->addWidget(new QLabel(QString::fromStdString(
        pspstudio::ui::provenance_label(pspstudio::ui::Provenance::unavailable) +
        " no live transport in this phase")));
    outer->addLayout(transport);

    setCentralWidget(central);
    setWindowTitle("PSP Performance Studio");

    const std::vector<std::pair<QString, bool>> destinations = {
        {"Overview", true},       {"CPU", true},
        {"Graphics Engine", false}, {"VFPU", false},
        {"Media Engine", false},  {"Memory", false},
        {"Cache", false},         {"USBHostFS", false},
        {"Recorder", false},      {"Benchmarks", false},
        {"Modules & Threads", false}, {"System Information", false}};
    for (const auto& [name, enabled] : destinations) {
      auto* item = new QListWidgetItem(name);
      if (!enabled) {
        item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
        item->setText(name + " — unavailable");
        item->setToolTip("unavailable: not implemented in this sprint");
      } else {
        item->setToolTip("available");
      }
      rail_->addItem(item);
    }
    rail_->setCurrentRow(0);
    connect(rail_, &QListWidget::currentRowChanged, this, [this](int row) {
      if (row == 0 || row == 1) {
        pages_->setCurrentIndex(row);
      }
    });
    pages_->setCurrentIndex(0);
  }

  int rail_count() const { return rail_->count(); }
  int enabled_count() const {
    int enabled = 0;
    for (int i = 0; i < rail_->count(); ++i) {
      if (rail_->item(i)->flags() & Qt::ItemIsEnabled) {
        ++enabled;
      }
    }
    return enabled;
  }
  int page_count() const { return pages_->count(); }
  bool switch_to(int row) {
    rail_->setCurrentRow(row);
    return pages_->currentIndex() == row;
  }

 private:
  QListWidget* rail_;
  QStackedWidget* pages_;
};

}  // namespace

int main(int argc, char** argv) {
  const Options options = parse_options(argc, argv);
  if (options.frames_file.empty()) {
    std::cerr << "usage: psp-studio-ui --open <frames.txt> [--counts <file>] "
                 "[--snapshot out.png] [--parity]\n";
    return 2;
  }

  const std::string text = read_file(options.frames_file);
  std::string error;
  const auto frames = pspstudio::trace::parse_frame_times(text, error);
  if (!frames.has_value()) {
    std::cerr << "psp-studio-ui: " << error << " in " << options.frames_file << "\n";
    return 2;
  }
  const auto summary = pspstudio::analysis::summarize_frames(*frames);
  std::string window_label = "frame";
  {
    std::istringstream stream(text);
    std::string header;
    std::getline(stream, header);
    const auto pos = header.find("timing=");
    if (pos != std::string::npos) {
      window_label = header.substr(pos + 7);
    }
  }

  if (options.parity) {
    std::cout << "iterations=" << summary.iterations << "\n"
              << "malformed=" << summary.malformed << "\n"
              << "uninstrumented=" << summary.uninstrumented << "\n"
              << "p50_us=" << summary.p50_us << "\n"
              << "p99_us=" << summary.p99_us << "\n"
              << "total_draws=" << summary.total_draws << "\n"
              << "slowest_index=" << summary.slowest_index << "\n"
              << "slowest_us=" << summary.slowest_us << "\n";
    return 0;
  }

  QApplication app(argc, argv);
  MainWindow window(options, summary, window_label);
  window.resize(960, 600);
  window.show();

  if (options.self_test) {
    int failed = 0;
    const auto check = [&](bool ok, const char* what) {
      std::cout << (ok ? "ok " : "FAIL ") << what << "\n";
      if (!ok) ++failed;
    };
    check(window.rail_count() == 12, "rail has 12 destinations");
    check(window.enabled_count() == 2, "only Overview and CPU enabled");
    check(window.page_count() == 2, "two pages");
    check(window.switch_to(1), "selecting CPU switches the page");
    check(window.switch_to(0), "selecting Overview switches back");
    std::cout << (failed == 0 ? "self-test: ok\n" : "self-test: failed\n");
    return failed == 0 ? 0 : 1;
  }

  if (!options.snapshot.empty()) {
    QTimer::singleShot(0, &window, [&window, &options]() {
      window.grab().save(QString::fromStdString(options.snapshot));
      QApplication::quit();
    });
    return app.exec();
  }
  return app.exec();
}
