#include "pspstudio/ui/presentation.hpp"

#include <cstdio>
#include <string>

namespace pspstudio::ui {

const char* to_string(Provenance value) {
  switch (value) {
    case Provenance::measured:
      return "measured";
    case Provenance::derived:
      return "derived";
    case Provenance::documented:
      return "documented";
    case Provenance::synthetic:
      return "synthetic";
    case Provenance::unavailable:
      return "unavailable";
    case Provenance::stale:
      return "stale";
  }
  return "unknown";
}

std::string format_number(std::uint64_t value) {
  return std::to_string(value);
}

std::string format_us(std::uint64_t value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%llu us", static_cast<unsigned long long>(value));
  return buffer;
}

std::string format_bytes(std::uint64_t value) {
  char buffer[32];
  if (value >= 1024u * 1024u) {
    std::snprintf(buffer, sizeof(buffer), "%.2f MiB",
                  static_cast<double>(value) / (1024.0 * 1024.0));
  } else if (value >= 1024u) {
    std::snprintf(buffer, sizeof(buffer), "%.1f KiB", static_cast<double>(value) / 1024.0);
  } else {
    std::snprintf(buffer, sizeof(buffer), "%llu B", static_cast<unsigned long long>(value));
  }
  return buffer;
}

std::string format_ratio(double value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%.3f", value);
  return buffer;
}

std::string provenance_label(Provenance value) {
  return std::string("[") + to_string(value) + "]";
}

}  // namespace pspstudio::ui
