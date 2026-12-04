#include "pspstudio/mem/report.hpp"

#include <cstdlib>

namespace pspstudio::mem {

Report parse_report(std::string_view text) {
  Report report;
  std::size_t at = 0;
  while (at < text.size()) {
    const std::size_t eol = text.find('\n', at);
    std::string_view line =
        text.substr(at, eol == std::string_view::npos ? std::string_view::npos : eol - at);
    at = eol == std::string_view::npos ? text.size() : eol + 1;

    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
      line.remove_suffix(1);
    }
    if (line.empty() || line.front() == '#') {
      continue;
    }
    const std::size_t eq = line.find('=');
    if (eq == std::string_view::npos || eq == 0) {
      ++report.malformed;
      continue;
    }
    std::string key(line.substr(0, eq));
    if (report.values.count(key) != 0) {
      ++report.duplicates;
    }
    report.values[key] = std::string(line.substr(eq + 1));
  }
  return report;
}

const std::string* find(const Report& report, std::string_view key) {
  const auto it = report.values.find(std::string(key));
  return it == report.values.end() ? nullptr : &it->second;
}

unsigned long long number_or(const Report& report, std::string_view key,
                             unsigned long long fallback) {
  const auto* value = find(report, key);
  if (value == nullptr || value->empty()) {
    return fallback;
  }
  char* end = nullptr;
  const unsigned long long parsed = std::strtoull(value->c_str(), &end, 10);
  if (end == nullptr || *end != '\0') {
    return fallback;
  }
  return parsed;
}

bool is_done(const Report& report) {
  const auto* value = find(report, "done");
  return value != nullptr && *value == "1";
}

}  // namespace pspstudio::mem
