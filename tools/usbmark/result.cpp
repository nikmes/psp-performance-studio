#include "result.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>

#include "options.hpp"

namespace pspstudio::usbmark {
namespace {

std::string trim(std::string_view text) {
  std::size_t begin = 0;
  std::size_t end = text.size();
  while (begin < end && (text[begin] == ' ' || text[begin] == '\r' || text[begin] == '\n')) {
    ++begin;
  }
  while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\r' || text[end - 1] == '\n')) {
    --end;
  }
  return std::string(text.substr(begin, end - begin));
}

long long to_ll(const std::string& value) { return std::atoll(value.c_str()); }
double to_double(const std::string& value) { return std::atof(value.c_str()); }

std::string json_escape(std::string_view text) {
  std::string out;
  out.reserve(text.size() + 8);
  for (const char ch : text) {
    switch (ch) {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        if (static_cast<unsigned char>(ch) < 0x20) {
          char buffer[8];
          std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned char>(ch));
          out += buffer;
        } else {
          out += ch;
        }
    }
  }
  return out;
}

std::string number(double value, int decimals) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
  return buffer;
}

}  // namespace

bool parse_result(std::string_view text, RunResult& out, std::string& error) {
  std::map<std::string, std::string> fields;
  std::size_t pos = 0;
  while (pos < text.size()) {
    std::size_t end = text.find('\n', pos);
    if (end == std::string_view::npos) {
      end = text.size();
    }
    const std::string line = trim(text.substr(pos, end - pos));
    const std::size_t eq = line.find('=');
    if (eq != std::string::npos) {
      fields[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    pos = end + 1;
  }

  if (fields.find("result") == fields.end()) {
    error = "no result line in the probe output";
    return false;
  }

  out.ok = fields["result"] == "ok";
  out.fail_reason = fields.count("reason") != 0 ? fields["reason"] : "";
  out.bytes_moved = to_ll(fields["bytes_moved"]);
  out.blocks = static_cast<int>(to_ll(fields["blocks"]));
  out.samples = static_cast<int>(to_ll(fields["samples"]));
  out.elapsed_us = to_ll(fields["elapsed_us"]);
  out.mib_per_s = to_double(fields["mib_per_s"]);
  out.min_us = static_cast<unsigned>(to_ll(fields["min_us"]));
  out.p50_us = static_cast<unsigned>(to_ll(fields["p50_us"]));
  out.p95_us = static_cast<unsigned>(to_ll(fields["p95_us"]));
  out.p99_us = static_cast<unsigned>(to_ll(fields["p99_us"]));
  out.max_us = static_cast<unsigned>(to_ll(fields["max_us"]));
  out.errors = static_cast<int>(to_ll(fields["errors"]));
  out.sequence_gaps = static_cast<int>(to_ll(fields["sequence_gaps"]));
  out.short_ios = static_cast<int>(to_ll(fields["short_ios"]));
  out.warmup_applied = fields.count("warmup_applied") == 0 || fields["warmup_applied"] != "0";

  if (out.ok && (out.elapsed_us <= 0 || out.bytes_moved <= 0)) {
    error = "probe reported ok without bytes or elapsed time";
    return false;
  }
  return true;
}

Summary summarize(const std::vector<RunResult>& runs) {
  Summary summary;
  std::vector<double> values;
  for (const auto& run : runs) {
    if (run.ok && run.mib_per_s > 0.0) {
      values.push_back(run.mib_per_s);
    }
  }
  summary.usable_runs = static_cast<int>(values.size());
  if (values.empty()) {
    return summary;
  }
  std::sort(values.begin(), values.end());
  const std::size_t count = values.size();
  summary.median_mib_s =
      count % 2 == 1 ? values[count / 2] : (values[count / 2 - 1] + values[count / 2]) / 2.0;
  summary.worst_mib_s = values.front();
  summary.best_mib_s = values.back();
  summary.spread_pct =
      summary.median_mib_s > 0.0
          ? (summary.best_mib_s - summary.worst_mib_s) / summary.median_mib_s * 100.0
          : 0.0;
  summary.publishable = count >= 3 && summary.spread_pct <= 5.0;
  return summary;
}

std::string pattern_bytes(std::size_t size) {
  std::string out(size, '\0');
  for (std::size_t i = 0; i < size; ++i) {
    out[i] = static_cast<char>((i * 31u + 7u) & 0xFFu);
  }
  return out;
}

std::string to_json(const Options& options, const std::vector<RunResult>& runs,
                    const Summary& summary, const Environment& environment) {
  std::ostringstream out;
  out << "{\n";
  out << "  \"schema_version\": 1,\n";
  out << "  \"tool\": \"usbmark " << "0.1.0" << "\",\n";
  out << "  \"started_utc\": \"" << json_escape(environment.started_utc) << "\",\n";
  out << "  \"device\": { \"label\": \"" << json_escape(options.device) << "\", \"port\": "
      << options.port << " },\n";
  out << "  \"environment\": { \"host_os\": \"" << json_escape(environment.host_os)
      << "\", \"bridge_root\": \"" << json_escape(environment.bridge_root)
      << "\", \"probe_sha256\": \"" << json_escape(environment.probe_sha256) << "\" },\n";
  out << "  \"params\": { \"direction\": \"" << to_string(options.direction)
      << "\", \"block_bytes\": " << options.block_bytes << ", \"duration_ms\": "
      << options.duration.count() << ", \"warmup_ms\": " << options.warmup.count()
      << ", \"total_bytes\": " << options.total_bytes << ", \"repeats\": " << options.repeats
      << ", \"verify\": " << (options.verify ? "true" : "false") << " },\n";
  out << "  \"runs\": [\n";
  for (std::size_t i = 0; i < runs.size(); ++i) {
    const auto& run = runs[i];
    out << "    { \"index\": " << run.index << ", \"ok\": " << (run.ok ? "true" : "false");
    if (!run.ok) {
      out << ", \"reason\": \"" << json_escape(run.fail_reason) << "\"";
    } else {
      out << ", \"bytes_moved\": " << run.bytes_moved << ", \"blocks\": " << run.blocks
          << ", \"samples\": " << run.samples << ", \"elapsed_us\": " << run.elapsed_us
          << ", \"mib_per_s\": " << number(run.mib_per_s, 3) << ", \"min_us\": " << run.min_us
          << ", \"p50_us\": " << run.p50_us << ", \"p95_us\": " << run.p95_us
          << ", \"p99_us\": " << run.p99_us << ", \"max_us\": " << run.max_us
          << ", \"errors\": " << run.errors << ", \"sequence_gaps\": " << run.sequence_gaps
          << ", \"short_ios\": " << run.short_ios
          << ", \"warmup_applied\": " << (run.warmup_applied ? "true" : "false");
    }
    out << " }" << (i + 1 == runs.size() ? "" : ",") << "\n";
  }
  out << "  ],\n";
  out << "  \"summary\": { \"mib_per_s_median\": " << number(summary.median_mib_s, 3)
      << ", \"mib_per_s_min\": " << number(summary.worst_mib_s, 3)
      << ", \"mib_per_s_max\": " << number(summary.best_mib_s, 3)
      << ", \"spread_pct\": " << number(summary.spread_pct, 1)
      << ", \"usable_runs\": " << summary.usable_runs
      << ", \"publishable\": " << (summary.publishable ? "true" : "false") << " }\n";
  out << "}\n";
  return out.str();
}

}  // namespace pspstudio::usbmark
