#include "pspstudio/analysis/bench_results.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

namespace pspstudio::analysis {
namespace {

namespace fs = std::filesystem;

std::map<std::string, std::string> parse_key_values(const std::string& path) {
  std::map<std::string, std::string> values;
  std::ifstream in(path);
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#') continue;
    const auto eq = line.find('=');
    if (eq == std::string::npos || eq == 0) continue;
    values[line.substr(0, eq)] = line.substr(eq + 1);
  }
  return values;
}

std::uint64_t number(const std::map<std::string, std::string>& values, const std::string& key) {
  const auto it = values.find(key);
  if (it == values.end()) return 0;
  return std::strtoull(it->second.c_str(), nullptr, 10);
}

std::string text(const std::map<std::string, std::string>& values, const std::string& key) {
  const auto it = values.find(key);
  return it == values.end() ? std::string() : it->second;
}

std::uint64_t median(std::vector<std::uint64_t> values) {
  if (values.empty()) return 0;
  std::sort(values.begin(), values.end());
  if (values.size() % 2) return values[values.size() / 2];
  return (values[values.size() / 2 - 1] + values[values.size() / 2]) / 2;
}

}  // namespace

const char* to_string(BenchVerdict::Kind kind) {
  switch (kind) {
    case BenchVerdict::Kind::pass: return "pass";
    case BenchVerdict::Kind::warn: return "warn";
    case BenchVerdict::Kind::fail: return "fail";
    case BenchVerdict::Kind::missing: return "missing";
    case BenchVerdict::Kind::incomparable: return "incomparable";
  }
  return "unknown";
}

bool load_results(const std::string& results_dir, std::vector<BenchRow>& rows, std::string& error) {
  std::error_code ec;
  if (!fs::is_directory(results_dir, ec)) {
    error = "not a results directory: " + results_dir;
    return false;
  }

  struct Accum {
    BenchRow row;
    std::vector<std::uint64_t> preswap;
    std::vector<std::uint64_t> frame;
  };
  std::map<std::string, Accum> accumulated;

  for (const auto& entry : fs::directory_iterator(results_dir, ec)) {
    if (!entry.is_directory()) continue;
    const std::string group = entry.path().filename().string();
    const auto dash = group.rfind('-');
    if (dash == std::string::npos) continue;
    for (const auto& run : fs::directory_iterator(entry.path(), ec)) {
      if (!run.is_directory()) continue;
      const fs::path result = run.path() / "result.txt";
      if (!fs::is_regular_file(result, ec)) continue;
      const auto values = parse_key_values(result.string());
      const std::string bench = text(values, "bench");
      const std::string adapter = text(values, "adapter");
      if (bench.empty() || adapter.empty()) continue;
      auto& accum = accumulated[bench + "|" + adapter];
      accum.row.bench = bench;
      accum.row.adapter = adapter;
      accum.row.window = text(values, "window");
      accum.row.model = text(values, "model");
      accum.row.cfw = text(values, "cfw");
      accum.row.mode = text(values, "mode");
      const auto preswap = number(values, "p50_preswap_us");
      const auto frame = number(values, "p50_frame_us");
      if (preswap != 0) accum.preswap.push_back(preswap);
      if (frame != 0) accum.frame.push_back(frame);
    }
  }

  rows.clear();
  for (auto& [key, accum] : accumulated) {
    static_cast<void>(key);
    accum.row.preswap_us = median(accum.preswap);
    accum.row.frame_us = median(accum.frame);
    accum.row.runs = accum.preswap.size();
    rows.push_back(accum.row);
  }
  std::sort(rows.begin(), rows.end(), [](const BenchRow& a, const BenchRow& b) {
    if (a.bench != b.bench) return a.bench < b.bench;
    return a.adapter < b.adapter;
  });
  return true;
}

bool compare_benchmarks(const std::string& results_dir, const std::string& baseline_dir,
                        BenchComparison& out, std::string& error) {
  std::vector<BenchRow> rows;
  if (!load_results(results_dir, rows, error)) {
    return false;
  }

  std::error_code ec;
  if (!fs::is_directory(baseline_dir, ec)) {
    error = "not a baseline directory: " + baseline_dir;
    return false;
  }

  out.rows.clear();
  out.mixed_benchmarks = 0;

  /* Mixed windows within a benchmark: adapters that disagree cannot be compared
   * with one another, though each still has its own baseline. */
  std::map<std::string, std::string> window_by_bench;
  for (const auto& row : rows) {
    const auto it = window_by_bench.find(row.bench);
    if (it == window_by_bench.end()) {
      window_by_bench[row.bench] = row.window;
    } else if (it->second != row.window) {
      ++out.mixed_benchmarks;
    }
  }

  for (const auto& entry : fs::directory_iterator(baseline_dir, ec)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".txt") continue;
    const auto values = parse_key_values(entry.path().string());
    BenchRow baseline;
    baseline.bench = text(values, "bench");
    baseline.adapter = text(values, "adapter");
    baseline.window = text(values, "window");
    baseline.model = text(values, "model");
    baseline.cfw = text(values, "cfw");
    baseline.mode = text(values, "mode");
    const auto baseline_preswap = number(values, "p50_preswap_us");
    if (baseline.bench.empty() || baseline.adapter.empty() || baseline_preswap == 0) continue;

    BenchVerdict verdict;
    verdict.row = baseline;
    verdict.baseline_preswap_us = baseline_preswap;

    const auto it = std::find_if(rows.begin(), rows.end(), [&](const BenchRow& row) {
      return row.bench == baseline.bench && row.adapter == baseline.adapter;
    });
    if (it == rows.end()) {
      verdict.kind = BenchVerdict::Kind::missing;
      out.rows.push_back(verdict);
      continue;
    }
    verdict.row = *it;
    if (it->window != baseline.window || it->model != baseline.model || it->cfw != baseline.cfw) {
      verdict.kind = BenchVerdict::Kind::incomparable;
      out.rows.push_back(verdict);
      continue;
    }
    const long long delta = (static_cast<long long>(it->preswap_us) -
                             static_cast<long long>(baseline_preswap)) *
                            100 / static_cast<long long>(baseline_preswap);
    verdict.delta_percent = delta;
    if (delta > 10) {
      verdict.kind = BenchVerdict::Kind::fail;
    } else if (delta > 5) {
      verdict.kind = BenchVerdict::Kind::warn;
    } else {
      verdict.kind = BenchVerdict::Kind::pass;
    }
    out.rows.push_back(verdict);
  }
  std::sort(out.rows.begin(), out.rows.end(), [](const BenchVerdict& a, const BenchVerdict& b) {
    if (a.row.bench != b.row.bench) return a.row.bench < b.row.bench;
    return a.row.adapter < b.row.adapter;
  });
  return true;
}

}  // namespace pspstudio::analysis
