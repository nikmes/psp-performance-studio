#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace pspstudio::ui {

/// How certain a displayed value is. Every value carries one; a value without
/// data carries `unavailable` and a reason, never a zero.
enum class Provenance { measured, derived, documented, synthetic, unavailable, stale };

const char* to_string(Provenance value);

/// One displayed value: a number when there is one, always a text form and a
/// provenance. Formatting lives here so two front ends cannot disagree.
struct Metric {
  std::optional<double> number;
  std::string text;
  std::string unit;
  Provenance provenance = Provenance::unavailable;
  std::string reason;
};

/// A table row with one metric per column.
struct Row {
  std::vector<Metric> cells;
};

struct Table {
  std::vector<std::string> columns;
  std::vector<Row> rows;
  std::string source;
};

/// Staleness is computed, never baked into a formatted string.
struct Freshness {
  std::uint64_t captured_ms = 0;
  std::uint64_t stale_after_ms = 0;

  bool is_stale(std::uint64_t now_ms) const {
    return stale_after_ms != 0 && now_ms > captured_ms &&
           now_ms - captured_ms > stale_after_ms;
  }
  std::uint64_t age_ms(std::uint64_t now_ms) const {
    return now_ms > captured_ms ? now_ms - captured_ms : 0;
  }
};

// Formatting helpers, shared by CLI-facing tools and any front end.
std::string format_number(std::uint64_t value);
std::string format_us(std::uint64_t value);
std::string format_bytes(std::uint64_t value);
std::string format_ratio(double value);
std::string provenance_label(Provenance value);

// One view per data source. Each holds formatted numbers plus provenance; none
// of them computes a statistic.
struct FramesView {
  Table table;
  Freshness freshness;
  Provenance provenance = Provenance::measured;
};

struct CountsView {
  Table table;
  Freshness freshness;
  Provenance provenance = Provenance::measured;
};

struct MemoryView {
  Table table;
  Freshness freshness;
  Provenance provenance = Provenance::measured;
};

struct TimelineView {
  Table table;
  Freshness freshness;
  Provenance provenance = Provenance::measured;
};

struct BenchView {
  Table table;
  Freshness freshness;
  Provenance provenance = Provenance::measured;
};

}  // namespace pspstudio::ui
