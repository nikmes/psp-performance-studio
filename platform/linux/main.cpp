/*
 * psp-studio-ui - the Phase 6 reference front end (Qt 6).
 *
 * A pure consumer: it reads files, asks the core for numbers, and displays them.
 * It never decodes a protocol frame, computes a statistic or assigns provenance.
 *
 *   psp-studio-ui --open <frames.txt> [--counts <counters.txt>]
 *                 [--timeline <trace.psptrace>] [--snapshot out.png] [--parity]
 *                 [--self-test]
 *
 * --parity prints displayed values in the CLI's key=value shape so a shell diff
 * can prove CLI/UI parity. --snapshot grabs the window; with
 * QT_QPA_PLATFORM=offscreen this works without a display server.
 */

#include <QAbstractItemView>
#include <QApplication>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QPainter>
#include <QPushButton>
#include <QSlider>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "pspstudio/analysis/frames.hpp"
#include "pspstudio/analysis/timeline_join.hpp"
#include "pspstudio/counters/counters.hpp"
#include "pspstudio/trace/frame_times.hpp"
#include "pspstudio/trace/timeline.hpp"
#include "pspstudio/ui/presentation.hpp"

namespace {

struct Options {
  std::string frames_file;
  std::string counts_file;
  std::string timeline_file;
  std::string snapshot;
  int page = 0;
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
    } else if (arg == "--timeline" && i + 1 < argc) {
      options.timeline_file = argv[++i];
    } else if (arg == "--snapshot" && i + 1 < argc) {
      options.snapshot = argv[++i];
    } else if (arg == "--page" && i + 1 < argc) {
      options.page = std::atoi(argv[++i]);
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
  add_row("Link", "offline (file)",
          provenance_label(Provenance::unavailable) + " no live transport");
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

QWidget* make_cpu(const std::string& counts_file) {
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
    layout->addWidget(new QLabel(QString::fromStdString(
        "no counts file: pass --counts <file>. " + provenance_label(Provenance::unavailable))));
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
    rows->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(provenance_label(Provenance::measured))));
  }
  rows->resizeColumnsToContents();
  layout->addWidget(rows, 1);
  return page;
}

/// Timeline strip: one x-scale, build and wait spans per window, list markers.
class TimelineStrip : public QWidget {
 public:
  explicit TimelineStrip(QWidget* parent = nullptr) : QWidget(parent) { setMinimumHeight(90); }

  void set_windows(const std::vector<pspstudio::analysis::JoinedWindow>* windows) {
    windows_ = windows;
    update();
  }
  void set_cursor(int index) {
    cursor_ = index;
    update();
  }

 protected:
  void paintEvent(QPaintEvent*) override {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(20, 20, 24));
    if (windows_ == nullptr || windows_->empty()) {
      painter.setPen(QColor(238, 238, 238));
      painter.drawText(rect(), Qt::AlignCenter, "no timeline data");
      return;
    }
    const int n = static_cast<int>(windows_->size());
    std::uint32_t max_elapsed = 1;
    for (const auto& window : *windows_) {
      max_elapsed = std::max(max_elapsed, window.elapsed_us);
    }
    const int lane_height = height() / 3;
    for (int i = 0; i < n; ++i) {
      const auto& window = (*windows_)[static_cast<std::size_t>(i)];
      const int x = i * width() / n;
      const int w = std::max(1, width() / n);
      const double built = static_cast<double>(window.build_us) / max_elapsed * (lane_height - 4);
      const double waited = static_cast<double>(window.wait_us) / max_elapsed * (lane_height - 4);
      QColor colour(0, 221, 255);
      if (window.cls == pspstudio::trace::WindowClass::stall) colour = QColor(255, 73, 73);
      else if (window.cls == pspstudio::trace::WindowClass::uniform) colour = QColor(255, 176, 0);
      painter.fillRect(x, 2, w, static_cast<int>(built), colour);
      painter.fillRect(x, lane_height + 2, w, static_cast<int>(waited), QColor(57, 255, 101));
      if (window.has_list) {
        painter.fillRect(x, 2 * lane_height + 2, w, 6, QColor(207, 98, 255));
      }
    }
    if (cursor_ >= 0 && cursor_ < n) {
      const int x = cursor_ * width() / n;
      painter.setPen(QColor(238, 238, 238));
      painter.drawLine(x, 0, x, height());
    }
  }

 private:
  const std::vector<pspstudio::analysis::JoinedWindow>* windows_ = nullptr;
  int cursor_ = -1;
};

class GraphicsPage : public QWidget {
 public:
  GraphicsPage(const std::string& source, const pspstudio::analysis::JoinedTimeline& joined)
      : joined_(joined) {
    using namespace pspstudio::ui;
    auto* layout = new QVBoxLayout(this);
    auto* title = new QLabel("GRAPHICS ENGINE — TIMELINE");
    QFont title_font = title->font();
    title_font.setBold(true);
    title->setFont(title_font);
    layout->addWidget(title);

    std::size_t lists = 0;
    std::size_t stalls = 0;
    for (const auto& window : joined_.windows) {
      if (window.has_list) ++lists;
      if (window.cls == pspstudio::trace::WindowClass::stall) ++stalls;
    }
    auto* banner = new QLabel(QString::fromStdString(
        "source: " + source + " · window: frame · lists: " + std::to_string(lists) +
        " · stalls: " + std::to_string(stalls) + " · orphans: " +
        std::to_string(joined_.orphans) + " " + provenance_label(Provenance::measured)));
    layout->addWidget(banner);

    strip_ = new TimelineStrip;
    strip_->set_windows(&joined_.windows);
    layout->addWidget(strip_, 1);

    table_ = new QTableWidget(static_cast<int>(joined_.windows.size()), 8);
    table_->setHorizontalHeaderLabels(
        {"index", "elapsed", "build", "wait", "class", "list words", "commands", "draws"});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    for (int i = 0; i < static_cast<int>(joined_.windows.size()); ++i) {
      const auto& window = joined_.windows[static_cast<std::size_t>(i)];
      table_->setItem(i, 0, new QTableWidgetItem(QString::number(window.index)));
      table_->setItem(i, 1, new QTableWidgetItem(QString::number(window.elapsed_us)));
      table_->setItem(i, 2,
                      new QTableWidgetItem(window.has_split ? QString::number(window.build_us) : "-"));
      table_->setItem(i, 3,
                      new QTableWidgetItem(window.has_split ? QString::number(window.wait_us) : "-"));
      table_->setItem(i, 4,
                      new QTableWidgetItem(
                          QString::fromUtf8(pspstudio::trace::class_name(window.cls))));
      table_->setItem(i, 5,
                      new QTableWidgetItem(window.has_list ? QString::number(window.list_words) : "no list"));
      table_->setItem(i, 6,
                      new QTableWidgetItem(window.has_list ? QString::number(window.list_commands) : "-"));
      table_->setItem(i, 7,
                      new QTableWidgetItem(window.has_list ? QString::number(window.list_draws) : "-"));
    }
    table_->resizeColumnsToContents();
    layout->addWidget(table_, 2);

    auto* controls = new QHBoxLayout;
    auto* play = new QPushButton("Play");
    auto* step = new QPushButton("Step");
    auto* slowest = new QPushButton("Jump to slowest");
    cursor_ = new QSlider(Qt::Horizontal);
    cursor_->setRange(0, std::max(0, static_cast<int>(joined_.windows.size()) - 1));
    cursor_->setObjectName("timelineCursor");
    controls->addWidget(play);
    controls->addWidget(step);
    controls->addWidget(slowest);
    controls->addWidget(cursor_, 1);
    layout->addLayout(controls);

    connect(cursor_, &QSlider::valueChanged, this, [this](int value) {
      strip_->set_cursor(value);
      table_->selectRow(value);
    });
    connect(step, &QPushButton::clicked, this, [this]() {
      cursor_->setValue(std::min(cursor_->value() + 1, cursor_->maximum()));
    });
    connect(slowest, &QPushButton::clicked, this, [this]() {
      int best = 0;
      for (int i = 0; i < static_cast<int>(joined_.windows.size()); ++i) {
        if (joined_.windows[static_cast<std::size_t>(i)].elapsed_us >
            joined_.windows[static_cast<std::size_t>(best)].elapsed_us) {
          best = i;
        }
      }
      cursor_->setValue(best);
    });
    connect(play, &QPushButton::clicked, this, [this, play]() {
      playing_ = !playing_;
      play->setText(playing_ ? "Pause" : "Play");
      if (playing_) {
        timer_.start(100);
      } else {
        timer_.stop();
      }
    });
    connect(&timer_, &QTimer::timeout, this, [this]() {
      cursor_->setValue(std::min(cursor_->value() + 10, cursor_->maximum()));
    });
  }

  void select_index(int index) { cursor_->setValue(index); }
  int current_index() const { return cursor_->value(); }
  int slowest_index() const {
    int best = 0;
    for (int i = 0; i < static_cast<int>(joined_.windows.size()); ++i) {
      if (joined_.windows[static_cast<std::size_t>(i)].elapsed_us >
          joined_.windows[static_cast<std::size_t>(best)].elapsed_us) {
        best = i;
      }
    }
    return best;
  }

 private:
  pspstudio::analysis::JoinedTimeline joined_;
  TimelineStrip* strip_ = nullptr;
  QTableWidget* table_ = nullptr;
  QSlider* cursor_ = nullptr;
  QTimer timer_;
  bool playing_ = false;
};

class MainWindow : public QMainWindow {
 public:
  MainWindow(const Options& options, const pspstudio::analysis::FramesSummary& summary,
             const std::string& window_label, const pspstudio::analysis::JoinedTimeline* joined)
      : rail_(new QListWidget), pages_(new QStackedWidget), graphics_(nullptr) {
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

    pages_->addWidget(make_overview(summary, options.frames_file, window_label));
    pages_->addWidget(make_cpu(options.counts_file));
    if (joined != nullptr) {
      graphics_ = new GraphicsPage(options.timeline_file, *joined);
      pages_->addWidget(graphics_);
    }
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

    struct Destination {
      QString name;
      int page;  // -1 = disabled
      QString reason;
    };
    const std::vector<Destination> destinations = {
        {"Overview", 0, ""},
        {"CPU", 1, ""},
        {"Graphics Engine", joined != nullptr ? 2 : -1,
         joined != nullptr ? "" : "unavailable: pass --timeline <trace>"},
        {"VFPU", -1, "unavailable: not implemented in this sprint"},
        {"Media Engine", -1, "unavailable: no API exposes it"},
        {"Memory", -1, "unavailable: not implemented in this sprint"},
        {"Cache", -1, "unavailable: no validated counter"},
        {"USBHostFS", -1, "unavailable: not implemented in this sprint"},
        {"Recorder", -1, "unavailable: not implemented in this sprint"},
        {"Benchmarks", -1, "unavailable: not implemented in this sprint"},
        {"Modules & Threads", -1, "unavailable: not implemented in this sprint"},
        {"System Information", -1, "unavailable: not implemented in this sprint"}};
    for (const auto& destination : destinations) {
      auto* item = new QListWidgetItem(destination.name);
      if (destination.page < 0) {
        item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
        item->setText(destination.name + " — unavailable");
        item->setToolTip(destination.reason);
      } else {
        item->setData(Qt::UserRole, destination.page);
        item->setToolTip("available");
      }
      rail_->addItem(item);
    }
    rail_->setCurrentRow(0);
    connect(rail_, &QListWidget::currentRowChanged, this, [this](int row) {
      if (row < 0) return;
      auto* item = rail_->item(row);
      if (!(item->flags() & Qt::ItemIsEnabled)) return;
      pages_->setCurrentIndex(item->data(Qt::UserRole).toInt());
    });
    pages_->setCurrentIndex(0);
  }

  int rail_count() const { return rail_->count(); }
  int enabled_count() const {
    int enabled = 0;
    for (int i = 0; i < rail_->count(); ++i) {
      if (rail_->item(i)->flags() & Qt::ItemIsEnabled) ++enabled;
    }
    return enabled;
  }
  int page_count() const { return pages_->count(); }
  bool switch_to(int row) {
    rail_->setCurrentRow(row);
    return pages_->currentIndex() == rail_->item(row)->data(Qt::UserRole).toInt();
  }
  GraphicsPage* graphics() const { return graphics_; }

 private:
  QListWidget* rail_;
  QStackedWidget* pages_;
  GraphicsPage* graphics_;
};

}  // namespace

int main(int argc, char** argv) {
  const Options options = parse_options(argc, argv);
  if (options.frames_file.empty()) {
    std::cerr << "usage: psp-studio-ui --open <frames.txt> [--counts <file>] "
                 "[--timeline <trace>] [--snapshot out.png] [--parity] [--self-test]\n";
    return 2;
  }

  std::string error;
  const auto frames = pspstudio::trace::parse_frame_times(read_file(options.frames_file), error);
  if (!frames.has_value()) {
    std::cerr << "psp-studio-ui: " << error << "\n";
    return 2;
  }
  const auto summary = pspstudio::analysis::summarize_frames(*frames);

  std::string window_label = "frame";
  pspstudio::analysis::JoinedTimeline joined;
  bool has_timeline = false;
  if (!options.timeline_file.empty()) {
    if (!pspstudio::analysis::join_timeline(options.timeline_file, joined, error)) {
      std::cerr << "psp-studio-ui: " << error << "\n";
      return 2;
    }
    has_timeline = true;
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
    if (has_timeline) {
      std::size_t lists = 0;
      std::size_t stalls = 0;
      for (const auto& window : joined.windows) {
        if (window.has_list) ++lists;
        if (window.cls == pspstudio::trace::WindowClass::stall) ++stalls;
      }
      std::cout << "windows=" << joined.windows.size() << "\n"
                << "lists=" << lists << "\n"
                << "stalls=" << stalls << "\n"
                << "orphans=" << joined.orphans << "\n"
                << "malformed_events=" << joined.malformed << "\n";
    }
    return 0;
  }

  QApplication app(argc, argv);
  MainWindow window(options, summary, window_label, has_timeline ? &joined : nullptr);
  window.resize(960, 600);
  window.show();
  if (options.page > 0) {
    window.switch_to(options.page);
  }

  if (options.self_test) {
    int failed = 0;
    const auto check = [&](bool ok, const char* what) {
      std::cout << (ok ? "ok " : "FAIL ") << what << "\n";
      if (!ok) ++failed;
    };
    check(window.rail_count() == 12, "rail has 12 destinations");
    check(window.enabled_count() == (has_timeline ? 3 : 2), "enabled destinations match sources");
    check(window.page_count() == (has_timeline ? 3 : 2), "page count matches sources");
    check(window.switch_to(1), "selecting CPU switches the page");
    check(window.switch_to(0), "selecting Overview switches back");
    if (window.graphics() != nullptr) {
      window.graphics()->select_index(window.graphics()->slowest_index());
      check(window.graphics()->current_index() == window.graphics()->slowest_index(),
            "jump to slowest selects the slowest index");
    }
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
