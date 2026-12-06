/*
 * psp-studio-ui - the Phase 6 reference front end (Qt 6).
 *
 * A pure consumer: it reads files, asks the core for numbers, and displays them.
 * It never decodes a protocol frame, computes a statistic or assigns provenance.
 *
 *   psp-studio-ui --open <frames.txt> [--counts <counters.txt>]
 *                 [--timeline <trace.psptrace>] [--screen <frame-dir>]
 *                 [--snapshot out.png] [--parity] [--self-test]
 *
 * --parity prints displayed values in the CLI's key=value shape so a shell diff
 * can prove CLI/UI parity. --snapshot grabs the window; with
 * QT_QPA_PLATFORM=offscreen this works without a display server.
 */

#include <QAbstractItemView>
#include <QApplication>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <span>
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "pspstudio/analysis/frames.hpp"
#include "pspstudio/analysis/bench_results.hpp"
#include "pspstudio/analysis/recording.hpp"
#include "pspstudio/analysis/timeline_join.hpp"
#include "pspstudio/analysis/usb.hpp"
#include "pspstudio/mem/report.hpp"
#include "pspstudio/counters/counters.hpp"
#include "pspstudio/trace/frame_times.hpp"
#include "pspstudio/trace/samples.hpp"
#include "pspstudio/transport/live_session.hpp"
#include "pspstudio/trace/timeline.hpp"
#include "pspstudio/ui/presentation.hpp"
#include "pspstudio/ui/screen_source.hpp"

namespace {

struct Options {
  std::string frames_file;
  std::string counts_file;
  std::string timeline_file;
  std::string memory_file;
  std::string allocations_file;
  std::string usb_file;
  std::string benchmarks_dir;
  std::string baseline_dir;
  std::string modules_file;
  std::string system_file;
  std::string log_file;
  std::string connect_dir;
  std::string trace_out;
  std::string screen_dir;
  int seconds = 5;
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
    } else if (arg == "--benchmarks" && i + 1 < argc) {
      options.benchmarks_dir = argv[++i];
    } else if (arg == "--baseline" && i + 1 < argc) {
      options.baseline_dir = argv[++i];
    } else if (arg == "--modules" && i + 1 < argc) {
      options.modules_file = argv[++i];
    } else if (arg == "--system" && i + 1 < argc) {
      options.system_file = argv[++i];
    } else if (arg == "--log" && i + 1 < argc) {
      options.log_file = argv[++i];
    } else if (arg == "--connect" && i + 1 < argc) {
      options.connect_dir = argv[++i];
    } else if (arg == "--trace" && i + 1 < argc) {
      options.trace_out = argv[++i];
    } else if (arg == "--screen" && i + 1 < argc) {
      options.screen_dir = argv[++i];
    } else if (arg == "--seconds" && i + 1 < argc) {
      options.seconds = std::atoi(argv[++i]);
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
                       const std::string& window_label,
                       QLabel** link_out = nullptr) {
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
  auto* link = new QLabel(QString::fromStdString(
      "Link: offline (file) " + provenance_label(Provenance::unavailable)));
  layout->addWidget(link);
  if (link_out != nullptr) {
    *link_out = link;
  }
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


QWidget* make_benchmarks(const std::string& results_dir, const std::string& baseline_dir) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel("BENCHMARKS");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);

  pspstudio::analysis::BenchComparison comparison;
  std::string error;
  const bool with_baseline = !baseline_dir.empty();
  if (results_dir.empty()) {
    layout->addWidget(new QLabel(QString::fromStdString(
        "no results: pass --benchmarks <dir>. " + provenance_label(Provenance::unavailable))));
    return page;
  }
  if (with_baseline) {
    if (!pspstudio::analysis::compare_benchmarks(results_dir, baseline_dir, comparison, error)) {
      layout->addWidget(new QLabel(QString::fromStdString(error)));
      return page;
    }
  } else {
    std::vector<pspstudio::analysis::BenchRow> rows;
    if (!pspstudio::analysis::load_results(results_dir, rows, error)) {
      layout->addWidget(new QLabel(QString::fromStdString(error)));
      return page;
    }
    for (const auto& row : rows) {
      pspstudio::analysis::BenchVerdict verdict;
      verdict.row = row;
      comparison.rows.push_back(verdict);
    }
  }

  if (comparison.mixed_benchmarks != 0) {
    layout->addWidget(new QLabel(QString::fromStdString(
        std::to_string(comparison.mixed_benchmarks) +
        " benchmark(s) mix windows and print not comparable " +
        provenance_label(Provenance::unavailable))));
  }

  auto* table = new QTableWidget(static_cast<int>(comparison.rows.size()), 7);
  table->setHorizontalHeaderLabels(
      {"bench", "adapter", "window", "preswap_us", "frame_us", "verdict", "delta"});
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setAccessibleName("benchmark table");
  for (int i = 0; i < static_cast<int>(comparison.rows.size()); ++i) {
    const auto& verdict = comparison.rows[static_cast<std::size_t>(i)];
    table->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(verdict.row.bench)));
    table->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(verdict.row.adapter)));
    table->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(verdict.row.window)));
    table->setItem(i, 3, new QTableWidgetItem(QString::number(verdict.row.preswap_us)));
    table->setItem(i, 4, new QTableWidgetItem(QString::number(verdict.row.frame_us)));
    table->setItem(i, 5, new QTableWidgetItem(
                              QString::fromUtf8(pspstudio::analysis::to_string(verdict.kind))));
    table->setItem(i, 6, new QTableWidgetItem(
                              verdict.kind == pspstudio::analysis::BenchVerdict::Kind::incomparable ||
                                      verdict.kind == pspstudio::analysis::BenchVerdict::Kind::missing
                                  ? "-"
                                  : QString::number(verdict.delta_percent) + "%"));
  }
  table->resizeColumnsToContents();
  layout->addWidget(table, 1);
  layout->addWidget(new QLabel(
      QString::fromStdString("no winner is declared; rows show numbers, windows and deltas " +
                             provenance_label(Provenance::documented))));
  return page;
}

QWidget* make_modules(const std::string& samples_file) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel("MODULES");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);
  if (samples_file.empty()) {
    layout->addWidget(new QLabel(QString::fromStdString(
        "no module table: pass --modules <samples.bin>. " +
        provenance_label(Provenance::unavailable))));
    return page;
  }
  const std::string bytes = read_file(samples_file);
  if (bytes.empty()) {
    layout->addWidget(new QLabel(QString::fromStdString(
        "cannot read " + samples_file + " " + provenance_label(Provenance::unavailable))));
    return page;
  }
  const auto span = std::span<const std::byte>(
      reinterpret_cast<const std::byte*>(bytes.data()), bytes.size());
  std::string error;
  const auto file = pspstudio::trace::SamplesFile::parse(span, error);
  if (!file.has_value()) {
    layout->addWidget(new QLabel(QString::fromStdString(error)));
    return page;
  }
  auto* table = new QTableWidget(static_cast<int>(file->modules.size()), 3);
  table->setHorizontalHeaderLabels({"name", "base", "size"});
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setAccessibleName("module table");
  for (int i = 0; i < static_cast<int>(file->modules.size()); ++i) {
    const auto& module = file->modules[static_cast<std::size_t>(i)];
    table->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(module.name)));
    table->setItem(i, 1, new QTableWidgetItem(QString::number(module.base, 16)));
    table->setItem(i, 2, new QTableWidgetItem(QString::number(module.size)));
  }
  table->resizeColumnsToContents();
  layout->addWidget(table, 1);
  layout->addWidget(new QLabel(QString::fromStdString(
      std::to_string(file->modules.size()) + " modules " + provenance_label(Provenance::measured))));
  return page;
}

QWidget* make_system(const std::string& result_file) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel("SYSTEM INFORMATION");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);
  if (result_file.empty()) {
    layout->addWidget(new QLabel(QString::fromStdString(
        "no system block: pass --system <result.txt>. " +
        provenance_label(Provenance::unavailable))));
    return page;
  }
  const auto values = pspstudio::mem::parse_report(read_file(result_file));
  const char* keys[] = {"model", "cfw", "toolchain", "library", "git_commit", "date"};
  for (const char* key : keys) {
    const auto* value = pspstudio::mem::find(values, key);
    layout->addWidget(new QLabel(QString::fromStdString(
        std::string(key) + ": " + (value != nullptr ? *value : "unknown") + " " +
        provenance_label(value != nullptr ? Provenance::measured : Provenance::unavailable))));
  }
  layout->addStretch(1);
  return page;
}

QWidget* make_console(const std::string& log_file) {
  using namespace pspstudio::ui;
  auto* page = new QWidget;
  auto* layout = new QVBoxLayout(page);
  auto* title = new QLabel("PSPLINK CONSOLE (READ ONLY)");
  QFont title_font = title->font();
  title_font.setBold(true);
  title->setFont(title_font);
  layout->addWidget(title);
  if (log_file.empty()) {
    layout->addWidget(new QLabel(QString::fromStdString(
        "no log loaded: pass --log <file>. " + provenance_label(Provenance::unavailable))));
    return page;
  }
  auto* search = new QLineEdit;
  search->setPlaceholderText("search");
  search->setAccessibleName("log search");
  auto* reload = new QPushButton("Reload");
  reload->setAccessibleName("reload log");
  auto* row = new QHBoxLayout;
  row->addWidget(search, 1);
  row->addWidget(reload);
  layout->addLayout(row);
  auto* view = new QPlainTextEdit;
  view->setReadOnly(true);
  view->setAccessibleName("console output");
  layout->addWidget(view, 1);

  const auto load = [view, log_file](const QString& filter) {
    std::ifstream in(log_file);
    std::stringstream stream;
    std::string line;
    const std::string needle = filter.toStdString();
    while (std::getline(in, line)) {
      if (!needle.empty() && line.find(needle) == std::string::npos) continue;
      stream << line << '\n';
    }
    view->setPlainText(QString::fromStdString(stream.str()));
  };
  load("");
  QObject::connect(search, &QLineEdit::textChanged, view, [load](const QString& text) {
    load(text);
  });
  QObject::connect(reload, &QPushButton::clicked, view, [load]() { load(""); });
  return page;
}

/// Recorded screen sequence, 480x272 RGB565 little-endian frames. The pane
/// never claims to be live: the source label always reads `source=recorded`.
class ScreenPage : public QWidget {
 public:
  explicit ScreenPage(const std::string& directory) {
    auto* layout = new QVBoxLayout(this);
    auto* title = new QLabel("REMOTE SCREEN");
    QFont title_font = title->font();
    title_font.setBold(true);
    title->setFont(title_font);
    layout->addWidget(title);

    source_label_ = new QLabel("source=recorded");
    source_label_->setObjectName("screenSource");
    layout->addWidget(source_label_);

    status_label_ = new QLabel;
    status_label_->setObjectName("screenStatus");
    layout->addWidget(status_label_);

    image_label_ = new QLabel;
    image_label_->setAlignment(Qt::AlignCenter);
    image_label_->setAccessibleName("recorded screen frame");
    layout->addWidget(image_label_, 1);

    std::string error;
    if (!source_.open(directory, error)) {
      status_label_->setText(QString::fromStdString("unavailable: " + error));
      return;
    }
    show_frame();
  }

  bool valid() const { return source_.is_open(); }
  std::size_t current_index() const { return index_; }
  QString source_text() const { return source_label_->text(); }
  bool has_frame() const { return have_frame_; }

  bool advance() {
    if (!valid() || index_ + 1 >= source_.frame_count()) {
      return false;
    }
    ++index_;
    return show_frame();
  }

  bool select_frame(std::size_t index) {
    if (!valid() || index >= source_.frame_count()) {
      return false;
    }
    index_ = index;
    return show_frame();
  }

 private:
  QString status_text() const {
    const auto& meta = source_.meta();
    return QString("%1x%2 @ %3 fps · frame %4/%5")
        .arg(meta.width)
        .arg(meta.height)
        .arg(QString::number(meta.fps, 'g', 4))
        .arg(current_index() + 1)
        .arg(meta.frames);
  }

  bool show_frame() {
    pspstudio::ui::ScreenFrame frame;
    std::string error;
    if (!source_.read_frame(index_, frame, error)) {
      status_label_->setText(QString::fromStdString("unavailable: " + error));
      image_label_->clear();
      have_frame_ = false;
      return false;
    }
    QImage image(reinterpret_cast<const uchar*>(frame.rgb565.data()), frame.width,
                 frame.height, frame.width * 2, QImage::Format_RGB16);
    image_label_->setPixmap(QPixmap::fromImage(image.copy()));
    status_label_->setText(status_text());
    have_frame_ = true;
    return true;
  }

  pspstudio::ui::RecordedScreenSource source_;
  QLabel* source_label_ = nullptr;
  QLabel* status_label_ = nullptr;
  QLabel* image_label_ = nullptr;
  std::size_t index_ = 0;
  bool have_frame_ = false;
};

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
      : rail_(new QListWidget), pages_(new QStackedWidget), graphics_(nullptr), screen_(nullptr) {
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

    pages_->addWidget(make_overview(summary, options.frames_file, window_label,
                                    &overview_link_));
    pages_->addWidget(make_cpu(options.counts_file));
    graphics_ = joined != nullptr ? new GraphicsPage(options.timeline_file, *joined) : nullptr;
    pages_->addWidget(graphics_ != nullptr
                          ? static_cast<QWidget*>(graphics_)
                          : make_unavailable("GRAPHICS ENGINE", "pass --timeline <trace>"));
    pages_->addWidget(make_memory(memory, allocations));
    pages_->addWidget(make_usb(usb, options.timeline_file));
    pages_->addWidget(
        make_recorder(recording, joined != nullptr ? &joined->windows : nullptr));
    pages_->addWidget(make_benchmarks(options.benchmarks_dir, options.baseline_dir));
    pages_->addWidget(make_modules(options.modules_file));
    pages_->addWidget(make_system(options.system_file));
    pages_->addWidget(make_console(options.log_file));
    screen_ = options.screen_dir.empty() ? nullptr : new ScreenPage(options.screen_dir);
    pages_->addWidget(screen_ != nullptr
                          ? static_cast<QWidget*>(screen_)
                          : make_unavailable("REMOTE SCREEN", "pass --screen <dir>"));
    body->addWidget(pages_, 1);
    outer->addLayout(body, 1);

    auto* live_bar = new QHBoxLayout;
    dir_edit_ = new QLineEdit;
    dir_edit_->setPlaceholderText("watch directory (host0: frames)");
    dir_edit_->setAccessibleName("watch directory");
    out_edit_ = new QLineEdit;
    out_edit_->setPlaceholderText("trace output path");
    out_edit_->setAccessibleName("trace output");
    connect_ = new QPushButton("Connect");
    connect_->setAccessibleName("connect to live channel");
    disconnect_ = new QPushButton("Disconnect");
    disconnect_->setAccessibleName("disconnect from live channel");
    disconnect_->setEnabled(false);
    state_label_ = new QLabel(QString::fromStdString(
        "transport: stopped " + pspstudio::ui::provenance_label(
                                   pspstudio::ui::Provenance::unavailable)));
    state_label_->setAccessibleName("transport state");
    live_bar->addWidget(new QLabel("live"));
    live_bar->addWidget(dir_edit_, 2);
    live_bar->addWidget(out_edit_, 2);
    live_bar->addWidget(connect_);
    live_bar->addWidget(disconnect_);
    live_bar->addWidget(state_label_, 1);
    outer->addLayout(live_bar);

    QObject::connect(connect_, &QPushButton::clicked, this, [this]() {
      std::string error;
      if (!start_session(dir_edit_->text().toStdString(), out_edit_->text().toStdString(),
                         error)) {
        state_label_->setText(QString::fromStdString("transport: error: " + error));
        return;
      }
      connect_->setEnabled(false);
      disconnect_->setEnabled(true);
      transport_timer_.start(250);
      update_transport(now_ms());
    });
    QObject::connect(disconnect_, &QPushButton::clicked, this, [this]() {
      transport_timer_.stop();
      std::string error;
      stop_session(error);
      connect_->setEnabled(true);
      disconnect_->setEnabled(false);
      state_label_->setText(QString::fromStdString(
          "transport: stopped " + pspstudio::ui::provenance_label(
                                      pspstudio::ui::Provenance::unavailable)));
      if (overview_link_ != nullptr) {
        overview_link_->setText(QString::fromStdString(
            "Link: offline (file) " + pspstudio::ui::provenance_label(
                                          pspstudio::ui::Provenance::unavailable)));
      }
    });
    QObject::connect(&transport_timer_, &QTimer::timeout, this,
                     [this]() { update_transport(now_ms()); });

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
        {"Remote Screen", screen_ != nullptr ? 10 : -1,
         screen_ != nullptr ? "" : "unavailable: pass --screen <dir>"},
        {"VFPU", -1, "unavailable: not implemented in this sprint"},
        {"Media Engine", -1, "unavailable: no API exposes it"},
        {"Memory", memory != nullptr ? 3 : -1,
         memory != nullptr ? "" : "unavailable: pass --memory <memory.txt>"},
        {"Cache", -1, "unavailable: no validated counter"},
        {"USBHostFS", usb != nullptr ? 4 : -1,
         usb != nullptr ? "" : "unavailable: pass --usb <file>"},
        {"Recorder", recording != nullptr ? 5 : -1,
         recording != nullptr ? "" : "unavailable: pass --timeline <trace>"},
        {"Benchmarks", options.benchmarks_dir.empty() ? -1 : 6,
         options.benchmarks_dir.empty() ? "unavailable: pass --benchmarks <dir>" : ""},
        {"Console", options.log_file.empty() ? -1 : 9,
         options.log_file.empty() ? "unavailable: pass --log <file>" : ""},
        {"Modules & Threads", options.modules_file.empty() ? -1 : 7,
         options.modules_file.empty() ? "unavailable: pass --modules <samples.bin>" : ""},
        {"System Information", options.system_file.empty() ? -1 : 8,
         options.system_file.empty() ? "unavailable: pass --system <result.txt>" : ""}};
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
    rail_->setAccessibleName("navigation rail");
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
  ScreenPage* screen() const { return screen_; }

  bool start_session(const std::string& watch_dir, const std::string& trace_path,
                     std::string& error) {
    return session_.start(watch_dir, trace_path, error);
  }
  bool stop_session(std::string& error) { return session_.stop(error); }
  pspstudio::transport::LiveSession::Status poll_session(std::uint64_t now_ms_value) {
    return session_.poll(now_ms_value);
  }

  void update_transport(std::uint64_t now) {
    const auto status = session_.poll(now);
    QString text = "transport: ";
    if (!status.error.empty()) {
      text += "error: " + QString::fromStdString(status.error);
    } else {
      text += QString::fromUtf8(pspstudio::transport::to_string(status.state)) +
              QString(" · frames %1 · records %2").arg(static_cast<qulonglong>(status.frames))
                  .arg(static_cast<qulonglong>(status.records));
      if (status.state == pspstudio::transport::LiveSession::State::stale) {
        text += QString(" · age %1 ms").arg(static_cast<qulonglong>(status.age_ms));
      }
      if (status.quarantined != 0) {
        text += QString(" · quarantined %1").arg(static_cast<qulonglong>(status.quarantined));
      }
    }
    state_label_->setText(text);
    if (overview_link_ != nullptr) {
      overview_link_->setText(QString::fromStdString(
          "Link: " + std::string(pspstudio::transport::to_string(status.state)) + " " +
          pspstudio::ui::provenance_label(
              status.state == pspstudio::transport::LiveSession::State::live
                  ? pspstudio::ui::Provenance::measured
                  : status.state == pspstudio::transport::LiveSession::State::stale
                        ? pspstudio::ui::Provenance::stale
                        : pspstudio::ui::Provenance::unavailable)));
    }
  }

  static std::uint64_t now_ms() {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch())
            .count());
  }
  bool keyboard_down_moves_rail() {
    rail_->setFocus();
    const int before = rail_->currentRow();
    QKeyEvent event(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
    QApplication::sendEvent(rail_, &event);
    return rail_->currentRow() != before;
  }

 private:
  QListWidget* rail_;
  QStackedWidget* pages_;
  GraphicsPage* graphics_;
  ScreenPage* screen_;
  QLineEdit* dir_edit_ = nullptr;
  QLineEdit* out_edit_ = nullptr;
  QPushButton* connect_ = nullptr;
  QPushButton* disconnect_ = nullptr;
  QLabel* state_label_ = nullptr;
  QLabel* overview_link_ = nullptr;
  QTimer transport_timer_;
  pspstudio::transport::LiveSession session_;
};

}  // namespace

int main(int argc, char** argv) {
  const Options options = parse_options(argc, argv);
  if (options.frames_file.empty() && options.connect_dir.empty()) {
    std::cerr << "usage: psp-studio-ui --open <frames.txt> [--counts <file>] "
                 "[--timeline <trace>] [--screen <frame-dir>] [--snapshot out.png] "
                 "[--parity] [--self-test]\n";
    return 2;
  }

  if (!options.connect_dir.empty()) {
    /* Headless live capture: the same LiveSession the window uses, so CI and a
     * device run can exercise it without a display server. */
    if (options.trace_out.empty()) {
      std::cerr << "psp-studio-ui: --connect needs --trace <output>\n";
      return 2;
    }
    std::string error;
    pspstudio::transport::LiveSession session;
    if (!session.start(options.connect_dir, options.trace_out, error)) {
      std::cerr << "psp-studio-ui: " << error << "\n";
      return 2;
    }
    const auto begin = std::chrono::steady_clock::now();
    pspstudio::transport::LiveSession::Status status;
    while (std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() -
                                                            begin)
               .count() < options.seconds) {
      const auto now = static_cast<std::uint64_t>(
          std::chrono::duration_cast<std::chrono::milliseconds>(
              std::chrono::steady_clock::now().time_since_epoch())
              .count());
      status = session.poll(now);
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    session.stop(error);
    std::cout << "live_frames=" << status.frames << "\n"
              << "live_records=" << status.records << "\n"
              << "live_quarantined=" << status.quarantined << "\n";
    return 0;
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
    if (!options.benchmarks_dir.empty()) {
      pspstudio::analysis::BenchComparison comparison;
      std::string bench_error;
      const std::string baseline =
          options.baseline_dir.empty() ? options.benchmarks_dir : options.baseline_dir;
      if (pspstudio::analysis::compare_benchmarks(options.benchmarks_dir, baseline, comparison,
                                                  bench_error)) {
        std::size_t fails = 0;
        for (const auto& row : comparison.rows) {
          if (row.kind == pspstudio::analysis::BenchVerdict::Kind::fail) ++fails;
        }
        std::cout << "bench_rows=" << comparison.rows.size() << "\n"
                  << "bench_fail=" << fails << "\n"
                  << "bench_mixed=" << comparison.mixed_benchmarks << "\n";
      }
    }
    if (!options.modules_file.empty()) {
      const std::string bytes = read_file(options.modules_file);
      const auto span = std::span<const std::byte>(
          reinterpret_cast<const std::byte*>(bytes.data()), bytes.size());
      std::string module_error;
      const auto file = pspstudio::trace::SamplesFile::parse(span, module_error);
      if (file.has_value()) {
        std::cout << "modules=" << file->modules.size() << "\n";
      }
    }
    if (!options.system_file.empty()) {
      const auto values = pspstudio::mem::parse_report(read_file(options.system_file));
      const auto* model = pspstudio::mem::find(values, "model");
      std::cout << "system_model=" << (model != nullptr ? *model : "unknown") << "\n";
    }
    if (!options.log_file.empty()) {
      std::istringstream stream(read_file(options.log_file));
      std::string line;
      std::size_t lines = 0;
      while (std::getline(stream, line)) ++lines;
      std::cout << "log_lines=" << lines << "\n";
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
    const int expected_enabled =
        2 + (has_timeline ? 2 : 0) + (has_memory ? 1 : 0) + (has_usb ? 1 : 0) +
        (options.benchmarks_dir.empty() ? 0 : 1) + (options.modules_file.empty() ? 0 : 1) +
        (options.system_file.empty() ? 0 : 1) + (options.log_file.empty() ? 0 : 1) +
        (options.screen_dir.empty() ? 0 : 1);
    check(window.rail_count() == 14, "rail has 14 destinations");
    check(window.enabled_count() == expected_enabled, "enabled destinations match sources");
    check(window.page_count() == 11, "eleven pages exist, unavailable ones explain themselves");
    check(window.keyboard_down_moves_rail(), "a Down key event moves the rail selection");
    {
      QTemporaryDir temp;
      std::string session_error;
      const bool started = window.start_session(temp.path().toStdString(),
                                                (temp.path().toStdString() + "/live.psptrace"),
                                                session_error);
      check(started, "a live session starts on an existing directory");
      if (started) {
        const auto live = window.poll_session(1000);
        check(live.state == pspstudio::transport::LiveSession::State::live,
              "transport reports live at start");
        const auto stale = window.poll_session(3000);
        check(stale.state == pspstudio::transport::LiveSession::State::stale,
              "transport reports stale without frames");
        window.stop_session(session_error);
        check(window.poll_session(4000).state ==
                  pspstudio::transport::LiveSession::State::stopped,
              "transport reports stopped after stop");
      }
    }
    check(window.switch_to(1), "selecting CPU switches the page");
    check(window.switch_to(0), "selecting Overview switches back");
    {
      QTemporaryDir screen_dir;
      const std::string dir = screen_dir.path().toStdString();
      const auto write = [](const std::string& path, const std::string& bytes) {
        std::ofstream out(path, std::ios::binary);
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
      };
      write(dir + "/meta.txt", "width=2\nheight=1\nfps=30\nframes=2\n");
      write(dir + "/frame-0000.raw", std::string("\x00\xF8\x1F\x00", 4));
      write(dir + "/frame-0001.raw", std::string("\x00\x00\x00\x00", 4));

      ScreenPage page(dir);
      check(page.valid(), "a recorded screen sequence opens");
      check(page.current_index() == 0, "recorded source starts at frame 0");
      check(page.source_text() == "source=recorded", "screen pane names its source");
      check(page.advance(), "recorded source advances to the next frame");
      check(page.current_index() == 1, "recorded source is at frame 1");
      check(!page.advance(), "recorded source stops at the last frame");
    }
    if (window.screen() != nullptr) {
      check(window.switch_to(10), "selecting Remote Screen switches the page");
      check(window.switch_to(0), "selecting Overview switches back from the screen");
    }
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
