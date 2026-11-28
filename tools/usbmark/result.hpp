#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace pspstudio::usbmark {

struct RunResult {
  int index = 0;
  bool ok = false;
  std::string fail_reason;
  long long bytes_moved = 0;
  int blocks = 0;
  int samples = 0;
  long long elapsed_us = 0;
  double mib_per_s = 0.0;
  unsigned min_us = 0;
  unsigned p50_us = 0;
  unsigned p95_us = 0;
  unsigned p99_us = 0;
  unsigned max_us = 0;
  int errors = 0;
  int sequence_gaps = 0;
  int short_ios = 0;
  bool warmup_applied = true;
};

struct Summary {
  double median_mib_s = 0.0;
  double worst_mib_s = 0.0;
  double best_mib_s = 0.0;
  double spread_pct = 0.0;
  bool publishable = false;
  int usable_runs = 0;
};

struct Environment {
  std::string host_os;
  std::string bridge_root;
  std::string probe_sha256;
  std::string started_utc;
};

/// Parses the probe's `key=value` result file. Returns false and sets `error`
/// when the text carries no recognisable result line.
bool parse_result(std::string_view text, RunResult& out, std::string& error);

/// Median of run medians, spread across them, and whether the spread is small
/// enough to publish. Failed runs are excluded and counted in `usable_runs`.
Summary summarize(const std::vector<RunResult>& runs);

/// Deterministic payload the probe verifies: byte at offset i is
/// `(i * 31 + 7) & 0xFF`.
std::string pattern_bytes(std::size_t size);

/// The JSON document described in the sprint contract.
std::string to_json(const struct Options& options, const std::vector<RunResult>& runs,
                    const Summary& summary, const Environment& environment);

}  // namespace pspstudio::usbmark
