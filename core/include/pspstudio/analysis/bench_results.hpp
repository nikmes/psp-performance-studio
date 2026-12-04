#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace pspstudio::analysis {

/// One benchmark result after medianming its runs.
struct BenchRow {
  std::string bench;
  std::string adapter;
  std::string window;
  std::string model;
  std::string cfw;
  std::string mode;
  std::uint64_t preswap_us = 0;
  std::uint64_t frame_us = 0;
  std::size_t runs = 0;
};

struct BenchVerdict {
  BenchRow row;
  std::uint64_t baseline_preswap_us = 0;
  long long delta_percent = 0;
  enum class Kind { pass, warn, fail, missing, incomparable } kind = Kind::missing;
};

struct BenchComparison {
  std::vector<BenchVerdict> rows;
  std::size_t mixed_benchmarks = 0;  // benchmarks whose adapters disagree on window=
};

const char* to_string(BenchVerdict::Kind kind);

/// Reads `<bench>-<adapter>/run-*/result.txt` under `results_dir` and medians
/// the per-run p50 values.
bool load_results(const std::string& results_dir, std::vector<BenchRow>& rows, std::string& error);

/// Compares loaded results with baseline files named `*<bench>-<adapter>*.txt`.
bool compare_benchmarks(const std::string& results_dir, const std::string& baseline_dir,
                        BenchComparison& out, std::string& error);

}  // namespace pspstudio::analysis
