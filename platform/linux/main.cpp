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
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "pspstudio/analysis/frames.hpp"
#include "pspstudio/analysis/recording.hpp"
#include "pspstudio/analysis/timeline_join.hpp"
#include "pspstudio/analysis/usb.hpp"
#include "pspstudio/mem/report.hpp"
#include "pspstudio/counters/counters.hpp"
#include "pspstudio/trace/frame_times.hpp"
#include "pspstudio/trace/timeline.hpp"
#include "pspstudio/ui/presentation.hpp"

namespace {

struct Options {
  std::string frames_file;
  std::string counts_file;
  std::string timeline_file;
  std::string memory_file;
  std::string allocations_file;
  std::string usb_file;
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
    } else if (arg == "--memory" && i + 1 < argc) {
      options.memory_file = argv[++i];
    } else if (arg == "--allocations" && i + 1 < argc) {
      options.allocations_file = argv[++i];
    } else if (arg == "--usb" && i + 1 < argc) {
      options.usb_file = argv[++i];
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


QWidget* make_unavailable(const std::string& title_text, const std::string& reason) {
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel(QString::fromStdString(title_text));
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);
  layout->addWidget(new QLabel(QString::fromStdString(
      reason + " " + pspstudio::ui::provenance_label(pspstudio::ui::Provenance::unavailable))));
  return page;
}

/// Ladder strip: one block per allocation step, green for ok, red for fail.
class LadderStrip : public QWidget {
 public:
  explicit LadderStrip(QWidget* parent = nullptr) : QWidget(parent) { setMinimumHeight(28); }
  void set_steps(std::vector<bool> steps) {
    steps_ = std::move(steps);
    update();
  }

 protected:
  void paintEvent(QPaintEvent*) override {
    QPainter painter(this);
    if (steps_.empty()) {
      painter.drawText(rect(), Qt::AlignCenter, "no ladder");
      return;
    }
    const int width = std::max(1, this->width() / static_cast<int>(steps_.size()));
    for (std::size_t i = 0; i < steps_.size(); ++i) {
      painter.fillRect(static_cast<int>(i) * width, 0, width - 2, height(),
                       steps_[i] ? QColor(57, 255, 101) : QColor(255, 73, 73));
    }
  }

 private:
  std::vector<bool> steps_;
};

QWidget* make_memory(const pspstudio::mem::Report* report, const pspstudio::mem::Report* allocations) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel("MEMORY");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);
  if (report == nullptr) {
    layout->addWidget(new QLabel(QString::fromStdString(
        "no memory report: pass --memory <memory.txt>. " +
        provenance_label(Provenance::unavailable))));
    return page;
  }
  const auto number = [&](const char* key) { return pspstudio::mem::number_or(*report, key, 0); };
  const auto* context = pspstudio::mem::find(*report, "context");
  const auto* me = pspstudio::mem::find(*report, "edram_me");
  const auto* ge_size = pspstudio::mem::find(*report, "edram_ge_size");
  const auto* ge_base = pspstudio::mem::find(*report, "edram_ge_base");
  const auto* ladder = pspstudio::mem::find(*report, "ladder");

  const std::uint64_t free_before = number("free_before");
  const std::uint64_t max_before = number("max_block_before");
  const std::uint64_t largest = number("largest_ok");

  const auto add_row = [&](const std::string& label, const std::string& value,
                           Provenance provenance) {
    layout->addWidget(new QLabel(QString::fromStdString(
        label + ": " + value + " " + provenance_label(provenance))));
  };
  add_row("Context", context != nullptr ? *context : "?", Provenance::measured);
  add_row("Free", format_bytes(free_before) + " → " + format_bytes(number("free_after")),
          Provenance::measured);
  add_row("Largest block", format_bytes(max_before) + " → " +
                               format_bytes(number("max_block_after")),
          Provenance::measured);
  add_row("Largest allocation", format_bytes(largest), Provenance::measured);
  add_row("Fragmentation",
          "largest(" + format_bytes(largest) + ")/max(" + format_bytes(max_before) +
              ")=" + (max_before == 0 ? std::string("n/a")
                                      : format_ratio(static_cast<double>(largest) /
                                                     static_cast<double>(max_before))),
          Provenance::derived);
  add_row("GE eDRAM", std::string(ge_size != nullptr ? *ge_size : "?") + " B at " +
                          (ge_base != nullptr ? *ge_base : "?"),
          Provenance::measured);
  add_row("Media Engine memory", me != nullptr ? *me : "not exposed",
          Provenance::unavailable);

  auto* strip = new LadderStrip;
  std::vector<bool> steps;
  if (ladder != nullptr) {
    std::stringstream stream(*ladder);
    std::string token;
    while (std::getline(stream, token, ',')) {
      steps.push_back(token.find(":ok") != std::string::npos);
    }
  }
  strip->set_steps(steps);
  layout->addWidget(strip);

  if (allocations != nullptr) {
    add_row("Allocation scope", pspstudio::mem::find(*allocations, "scope") != nullptr
                                    ? *pspstudio::mem::find(*allocations, "scope")
                                    : "?",
            Provenance::measured);
    add_row("Calls",
            "malloc=" + format_number(pspstudio::mem::number_or(*allocations, "malloc_calls", 0)) +
                " free=" + format_number(pspstudio::mem::number_or(*allocations, "free_calls", 0)),
            Provenance::measured);
    add_row("Bytes",
            "requested=" + format_bytes(pspstudio::mem::number_or(*allocations, "requested_bytes", 0)) +
                " live=" + format_bytes(pspstudio::mem::number_or(*allocations, "live_bytes", 0)) +
                " peak=" + format_bytes(pspstudio::mem::number_or(*allocations, "peak_live_bytes", 0)),
            Provenance::measured);
  } else {
    add_row("Allocations", "not provided", Provenance::unavailable);
  }
  layout->addStretch(1);
  return page;
}

QWidget* make_usb(const pspstudio::mem::Report* usb, const std::string& trace_path) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel("USBHostFS");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);
  if (usb == nullptr) {
    layout->addWidget(new QLabel(QString::fromStdString(
        "no USB measurement: pass --usb <file>. " + provenance_label(Provenance::unavailable))));
    return page;
  }
  const auto* rate = pspstudio::mem::find(*usb, "rate_read_mib");
  const auto* date = pspstudio::mem::find(*usb, "measured_on");
  layout->addWidget(new QLabel(QString::fromStdString(
      "read: " + std::string(rate != nullptr ? *rate : "?") + " MiB/s, measured " +
      (date != nullptr ? *date : "?") + " " + provenance_label(Provenance::measured))));
  if (!trace_path.empty()) {
    std::error_code ec;
    const auto bytes = std::filesystem::file_size(trace_path, ec);
    const double mib = rate != nullptr ? std::atof(rate->c_str()) : 0.0;
    if (!ec && mib > 0.0) {
      const auto budget = pspstudio::analysis::transfer_budget(bytes, mib);
      layout->addWidget(new QLabel(QString::fromStdString(
          "capture budget: " + format_number(bytes) + " B → " +
          format_ratio(budget.transfer_ms) + " ms = " +
          format_ratio(budget.percent_of_frame) + " % of a 16.7 ms frame (" +
          (budget.percent_of_frame <= 5.0 ? "within" : "over") + " the 5 % target) " +
          provenance_label(Provenance::derived))));
    }
  } else {
    layout->addWidget(new QLabel(QString::fromStdString(
        "capture budget: no capture loaded " + provenance_label(Provenance::unavailable))));
  }
  layout->addStretch(1);
  return page;
}

QWidget* make_recorder(const pspstudio::analysis::RecordingSummary* recording,
                       const std::vector<pspstudio::analysis::JoinedWindow>* windows) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel("RECORDER & REPLAY");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);
  if (recording == nullptr) {
    layout->addWidget(new QLabel(QString::fromStdString(
        "no recording loaded: pass --timeline <trace>. " +
        provenance_label(Provenance::unavailable))));
    layout->addWidget(new QLabel(QString::fromStdString(
        "live recording: " + provenance_label(Provenance::unavailable) +
        " no live transport in this phase")));
    return page;
  }
  const auto& summary = recording->trace;
  layout->addWidget(new QLabel(QString::fromStdString(
      "sessions: " + format_number(summary.sessions) + " · chunks: " +
      format_number(summary.chunks) + " · records: " + format_number(summary.records) +
      " · drops: " + format_number(summary.drops) + " · gaps: " + format_number(summary.gaps) +
      " " + provenance_label(Provenance::measured))));
  layout->addWidget(new QLabel(QString::fromStdString(
      "duration: " + format_ratio(static_cast<double>(summary.duration_us) / 1000000.0) +
      " s · file: " + format_bytes(recording->file_bytes) + " " +
      provenance_label(Provenance::measured))));
  layout->addWidget(new QLabel(QString::fromStdString(
      "live recording: " + provenance_label(Provenance::unavailable) +
      " no live transport in this phase")));

  if (windows != nullptr && !windows->empty()) {
    auto* slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, static_cast<int>(windows->size()) - 1);
    slider->setObjectName("recorderCursor");
    auto* label = new QLabel("0");
    auto* step = new QPushButton("Step");
    auto* row = new QHBoxLayout;
    row->addWidget(new QLabel("replay"));
    row->addWidget(slider, 1);
    row->addWidget(label);
    row->addWidget(step);
    layout->addLayout(row);
    QObject::connect(slider, &QSlider::valueChanged, label, [label](int value) {
      label->setText(QString::number(value));
    });
    QObject::connect(step, &QPushButton::clicked, slider, [slider]() {
      slider->setValue(std::min(slider->value() + 1, slider->maximum()));
    });
  }
  layout->addStretch(1);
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
             const std::string& window_label, const pspstudio::analysis::JoinedTimeline* joined,
             const pspstudio::mem::Report* memory, const pspstudio::mem::Report* allocations,
             const pspstudio::mem::Report* usb,
             const pspstudio::analysis::RecordingSummary* recording)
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
    graphics_ = joined != nullptr ? new GraphicsPage(options.timeline_file, *joined) : nullptr;
    pages_->addWidget(graphics_ != nullptr
                          ? static_cast<QWidget*>(graphics_)
                          : make_unavailable("GRAPHICS ENGINE", "pass --timeline <trace>"));
    pages_->addWidget(make_memory(memory, allocations));
    pages_->addWidget(make_usb(usb, options.timeline_file));
    pages_->addWidget(
        make_recorder(recording, joined != nullptr ? &joined->windows : nullptr));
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
        {"Memory", memory != nullptr ? 3 : -1,
         memory != nullptr ? "" : "unavailable: pass --memory <memory.txt>"},
        {"Cache", -1, "unavailable: no validated counter"},
        {"USBHostFS", usb != nullptr ? 4 : -1,
         usb != nullptr ? "" : "unavailable: pass --usb <file>"},
        {"Recorder", recording != nullptr ? 5 : -1,
         recording != nullptr ? "" : "unavailable: pass --timeline <trace>"},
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
  /// Selects the page with this index by finding the rail item that maps to it.
  bool switch_to(int page_index) {
    for (int row = 0; row < rail_->count(); ++row) {
      auto* item = rail_->item(row);
      if (!(item->flags() & Qt::ItemIsEnabled)) continue;
      if (item->data(Qt::UserRole).toInt() == page_index) {
        rail_->setCurrentRow(row);
        return pages_->currentIndex() == page_index;
      }
    }
    return false;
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

  pspstudio::mem::Report memory_report;
  pspstudio::mem::Report allocations_report;
  pspstudio::mem::Report usb_report;
  pspstudio::analysis::RecordingSummary recording;
  bool has_memory = false;
  bool has_allocations = false;
  bool has_usb = false;
  bool has_recording = false;
  if (!options.memory_file.empty()) {
    memory_report = pspstudio::mem::parse_report(read_file(options.memory_file));
    has_memory = !memory_report.values.empty();
  }
  if (!options.allocations_file.empty()) {
    allocations_report = pspstudio::mem::parse_report(read_file(options.allocations_file));
    has_allocations = !allocations_report.values.empty();
  }
  if (!options.usb_file.empty()) {
    usb_report = pspstudio::mem::parse_report(read_file(options.usb_file));
    has_usb = !usb_report.values.empty();
  }
  if (has_timeline) {
    has_recording = pspstudio::analysis::summarize_recording(options.timeline_file, recording, error);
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
    if (has_memory) {
      std::cout << "memory_free_before="
                << pspstudio::mem::number_or(memory_report, "free_before", 0) << "\n"
                << "memory_largest_ok="
                << pspstudio::mem::number_or(memory_report, "largest_ok", 0) << "\n"
                << "memory_ge_edram="
                << pspstudio::mem::number_or(memory_report, "edram_ge_size", 0) << "\n";
    }
    if (has_usb) {
      const auto* rate = pspstudio::mem::find(usb_report, "rate_read_mib");
      std::cout << "usb_rate_read_mib=" << (rate != nullptr ? *rate : "?") << "\n";
    }
    if (has_recording) {
      std::cout << "recorder_sessions=" << recording.trace.sessions << "\n"
                << "recorder_records=" << recording.trace.records << "\n"
                << "recorder_drops=" << recording.trace.drops << "\n";
    }
    return 0;
  }

  QApplication app(argc, argv);
  MainWindow window(options, summary, window_label, has_timeline ? &joined : nullptr,
                    has_memory ? &memory_report : nullptr,
                    has_allocations ? &allocations_report : nullptr,
                    has_usb ? &usb_report : nullptr, has_recording ? &recording : nullptr);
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
    const int expected_enabled = 2 + (has_timeline ? 2 : 0) + (has_memory ? 1 : 0) +
                                 (has_usb ? 1 : 0);
    check(window.enabled_count() == expected_enabled, "enabled destinations match sources");
    check(window.page_count() == 6, "six pages exist, unavailable ones explain themselves");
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
