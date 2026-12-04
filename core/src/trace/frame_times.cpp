#include "pspstudio/trace/frame_times.hpp"

#include <algorithm>
#include <vector>

namespace pspstudio::trace {
namespace {

bool parse_u32(std::string_view text, std::uint32_t& out) {
  if (text.empty() || text.size() > 10) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') {
      return false;
    }
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
    if (value > 0xFFFFFFFFull) {
      return false;
    }
  }
  out = static_cast<std::uint32_t>(value);
  return true;
}

std::vector<std::string_view> fields(std::string_view line) {
  std::vector<std::string_view> out;
  std::size_t pos = 0;
  while (pos < line.size()) {
    while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t' || line[pos] == '\r')) {
      ++pos;
    }
    const std::size_t start = pos;
    while (pos < line.size() && line[pos] != ' ' && line[pos] != '\t' && line[pos] != '\r') {
      ++pos;
    }
    if (pos > start) {
      out.push_back(line.substr(start, pos - start));
    }
  }
  return out;
}

}  // namespace

std::optional<FrameTimes> parse_frame_times(std::string_view text, std::string& error) {
  FrameTimes table;
  std::size_t at = 0;
  while (at < text.size()) {
    const std::size_t eol = text.find('\n', at);
    const std::string_view line =
        text.substr(at, eol == std::string_view::npos ? std::string_view::npos : eol - at);
    at = eol == std::string_view::npos ? text.size() : eol + 1;

    std::size_t first = 0;
    while (first < line.size() && line[first] == ' ') {
      ++first;
    }
    if (first == line.size() || line[first] == '#') {
      continue;
    }

    const auto parts = fields(line);
    FrameTime record;
    bool ok = false;
    if (parts.size() == 5) {
      ok = parse_u32(parts[0], record.index) && parse_u32(parts[1], record.elapsed_us) &&
           parse_u32(parts[2], record.draws) && parse_u32(parts[3], record.vertices) &&
           parse_u32(parts[4], record.teximages);
    } else if (parts.size() == 7) {
      ok = parse_u32(parts[0], record.index) && parse_u32(parts[1], record.elapsed_us) &&
           parse_u32(parts[2], record.build_us) && parse_u32(parts[3], record.wait_us) &&
           parse_u32(parts[4], record.draws) && parse_u32(parts[5], record.vertices) &&
           parse_u32(parts[6], record.teximages);
      record.has_split = ok;
    }
    if (!ok) {
      ++table.malformed;
      continue;
    }
    table.frames.push_back(record);
  }

  if (table.frames.empty()) {
    error = "no frame records";
    return std::nullopt;
  }
  return table;
}

std::uint32_t percentile(const std::vector<std::uint32_t>& ascending, int p) {
  if (ascending.empty()) {
    return 0;
  }
  if (p <= 0) {
    return ascending.front();
  }
  if (p >= 100) {
    return ascending.back();
  }
  const std::size_t n = ascending.size();
  const std::size_t rank =
      (static_cast<std::size_t>(p) * n + 99) / 100;  // ceil(p/100 * n)
  const std::size_t index = rank == 0 ? 0 : std::min(rank - 1, n - 1);
  return ascending[index];
}

}  // namespace pspstudio::trace
