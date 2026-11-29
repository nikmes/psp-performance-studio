#include "pspstudio/counters/counters.hpp"

#include <algorithm>
#include <cstdio>
#include <sstream>

namespace pspstudio::counters {
namespace {

bool parse_u64(std::string_view text, std::uint64_t& out) {
  if (text.empty() || text.size() > 20) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') {
      return false;
    }
    const std::uint64_t digit = static_cast<std::uint64_t>(c - '0');
    if (value > (UINT64_MAX - digit) / 10) {
      return false;
    }
    value = value * 10 + digit;
  }
  out = value;
  return true;
}

}  // namespace

Table parse(std::string_view text) {
  Table table;
  std::size_t at = 0;
  while (at < text.size()) {
    const std::size_t eol = text.find('\n', at);
    const std::string_view line =
        text.substr(at, eol == std::string_view::npos ? std::string_view::npos : eol - at);
    at = eol == std::string_view::npos ? text.size() : eol + 1;

    std::size_t first = 0;
    while (first < line.size() && (line[first] == ' ' || line[first] == '\t' || line[first] == '\r')) {
      ++first;
    }
    if (first == line.size() || line[first] == '#') {
      continue;
    }

    std::vector<std::string_view> fields;
    std::size_t pos = first;
    while (pos < line.size()) {
      while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t' || line[pos] == '\r')) {
        ++pos;
      }
      const std::size_t start = pos;
      while (pos < line.size() && line[pos] != ' ' && line[pos] != '\t' && line[pos] != '\r') {
        ++pos;
      }
      if (pos > start) {
        fields.push_back(line.substr(start, pos - start));
      }
    }
    if (fields.size() != 3) {
      ++table.malformed;
      continue;
    }
    Entry entry;
    entry.name = std::string(fields[0]);
    if (!parse_u64(fields[1], entry.calls) || !parse_u64(fields[2], entry.ticks_us)) {
      ++table.malformed;
      continue;
    }
    table.entries.push_back(std::move(entry));
  }
  return table;
}

std::vector<Entry> rank(const Table& table) {
  std::vector<Entry> ranked = table.entries;
  std::sort(ranked.begin(), ranked.end(), [](const Entry& a, const Entry& b) {
    if (a.ticks_us != b.ticks_us) {
      return a.ticks_us > b.ticks_us;
    }
    return a.name < b.name;
  });
  return ranked;
}

std::string format(const Table& table, const std::vector<Entry>& ranked) {
  std::ostringstream out;
  out << "counts: " << table.entries.size() << " functions, " << table.malformed
      << " malformed lines\n";
  std::size_t rank_no = 1;
  for (const auto& entry : ranked) {
    out << rank_no++ << "  " << entry.name << "  calls=" << entry.calls
        << "  ticks_us=" << entry.ticks_us;
    if (entry.calls > 0) {
      const double per_call =
          static_cast<double>(entry.ticks_us) / static_cast<double>(entry.calls);
      char buffer[32];
      std::snprintf(buffer, sizeof(buffer), "%.2f", per_call);
      out << "  us_per_call=" << buffer;
    } else {
      out << "  us_per_call=n/a";
    }
    out << "\n";
  }
  return out.str();
}

}  // namespace pspstudio::counters
