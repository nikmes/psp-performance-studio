#include "pspstudio/trace/retention.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <vector>

namespace pspstudio::trace {
namespace {

namespace fs = std::filesystem;

bool ends_with(const std::string& text, const char* suffix) {
  const std::size_t len = std::char_traits<char>::length(suffix);
  return text.size() >= len && text.compare(text.size() - len, len, suffix) == 0;
}

std::string upper(std::string_view text) {
  std::string out(text);
  std::transform(out.begin(), out.end(), out.begin(),
                 [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
  return out;
}

std::optional<std::uint64_t> parse_number(std::string_view text) {
  if (text.empty()) {
    return std::nullopt;
  }
  std::uint64_t value = 0;
  for (const char ch : text) {
    if (ch < '0' || ch > '9') {
      return std::nullopt;
    }
    const auto digit = static_cast<std::uint64_t>(ch - '0');
    if (value > (UINT64_MAX - digit) / 10) {
      return std::nullopt;
    }
    value = value * 10 + digit;
  }
  return value;
}

}  // namespace

std::optional<std::uint64_t> parse_size(std::string_view text) {
  std::uint64_t scale = 1;
  if (text.size() >= 2 && upper(text.substr(text.size() - 2)) == "IB") {
    text.remove_suffix(2);
  }
  if (!text.empty()) {
    const char suffix = static_cast<char>(std::toupper(static_cast<unsigned char>(text.back())));
    switch (suffix) {
      case 'K':
        scale = 1024ull;
        text.remove_suffix(1);
        break;
      case 'M':
        scale = 1024ull * 1024ull;
        text.remove_suffix(1);
        break;
      case 'G':
        scale = 1024ull * 1024ull * 1024ull;
        text.remove_suffix(1);
        break;
      case 'B':
        text.remove_suffix(1);
        break;
      default:
        break;
    }
  }
  const auto base = parse_number(text);
  if (!base || *base > UINT64_MAX / scale) {
    return std::nullopt;
  }
  return *base * scale;
}

std::optional<std::chrono::seconds> parse_duration(std::string_view text) {
  if (text.size() < 2) {
    return std::nullopt;
  }
  std::uint64_t scale = 0;
  std::size_t digits = text.size();
  if (text.size() >= 2 && upper(text.substr(text.size() - 2)) == "MS") {
    return std::nullopt;  // sub-second would silently disable the policy
  }
  {
    const char unit = static_cast<char>(std::toupper(static_cast<unsigned char>(text.back())));
    switch (unit) {
      case 'S':
        scale = 1;
        break;
      case 'M':
        scale = 60;
        break;
      case 'H':
        scale = 3600;
        break;
      case 'D':
        scale = 86400;
        break;
      default:
        return std::nullopt;
    }
    digits -= 1;
  }
  const auto value = parse_number(text.substr(0, digits));
  if (!value) {
    return std::nullopt;
  }
  return std::chrono::seconds{static_cast<long long>(*value * scale)};
}

RetentionOutcome apply_retention(const std::string& directory, const RetentionPolicy& policy) {
  RetentionOutcome outcome;
  if (policy.max_bytes == 0 && policy.max_age.count() == 0) {
    return outcome;
  }

  std::error_code ec;
  if (!fs::is_directory(directory, ec)) {
    outcome.ok = false;
    outcome.error = "not a directory: " + directory;
    return outcome;
  }

  struct Candidate {
    fs::path path;
    std::uint64_t size = 0;
    fs::file_time_type mtime{};
  };
  std::vector<Candidate> candidates;
  std::uint64_t total = 0;

  for (const auto& entry : fs::directory_iterator(directory, ec)) {
    if (ec) {
      outcome.ok = false;
      outcome.error = "cannot list " + directory;
      return outcome;
    }
    if (!entry.is_regular_file(ec)) {
      continue;
    }
    const std::string name = entry.path().filename().string();
    if (!ends_with(name, ".psptrace")) {
      continue;  // `.psptrace.partial` and everything else are out of scope
    }
    Candidate candidate;
    candidate.path = entry.path();
    candidate.size = static_cast<std::uint64_t>(fs::file_size(entry.path(), ec));
    if (ec) {
      continue;
    }
    candidate.mtime = fs::last_write_time(entry.path(), ec);
    if (ec) {
      continue;
    }
    /* A pinned trace still occupies disk, so it counts toward the window even
     * though it can never be deleted. Excluding it would let a pin quietly raise
     * the limit. */
    total += candidate.size;
    if (fs::exists(fs::path(entry.path().string() + ".pin"), ec)) {
      continue;
    }
    candidates.push_back(candidate);
  }

  std::sort(candidates.begin(), candidates.end(),
            [](const Candidate& a, const Candidate& b) { return a.mtime < b.mtime; });

  const auto now = fs::file_time_type::clock::now();
  const auto max_age = std::chrono::duration_cast<fs::file_time_type::duration>(policy.max_age);

  for (const auto& candidate : candidates) {
    const bool too_big = policy.max_bytes != 0 && total > policy.max_bytes;
    const bool too_old = policy.max_age.count() != 0 && (now - candidate.mtime) > max_age;
    if (!too_big && !too_old) {
      break;  // oldest first: if this one stays, the rest stay too
    }
    std::error_code remove_ec;
    fs::remove(candidate.path, remove_ec);
    if (remove_ec) {
      outcome.ok = false;
      outcome.error = "cannot delete " + candidate.path.string();
      return outcome;
    }
    total -= candidate.size;
    ++outcome.deleted;
    outcome.freed_bytes += candidate.size;
  }

  for (const auto& entry : fs::directory_iterator(directory, ec)) {
    if (entry.is_regular_file(ec) && ends_with(entry.path().filename().string(), ".psptrace")) {
      ++outcome.kept;
    }
  }
  return outcome;
}

bool set_pinned(const std::string& trace_path, bool pinned, std::string& error) {
  const std::string sidecar = trace_path + ".pin";
  std::error_code ec;
  if (pinned) {
    std::ofstream out(sidecar, std::ios::binary | std::ios::trunc);
    if (!out) {
      error = "cannot write " + sidecar;
      return false;
    }
    out << "pinned\n";
    return true;
  }
  fs::remove(sidecar, ec);
  if (ec) {
    error = "cannot remove " + sidecar + ": " + ec.message();
    return false;
  }
  return true;
}

}  // namespace pspstudio::trace
