#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <string_view>

namespace pspstudio::mem {

/// One device report of `key=value` lines. Both `memmap` and `allocprobe` write
/// this shape, ending in `done=1`; a missing marker means the write was torn.
struct Report {
  std::map<std::string, std::string> values;
  std::size_t malformed = 0;
  std::size_t duplicates = 0;
};

Report parse_report(std::string_view text);

/// Looks up a key; returns nullptr when absent.
const std::string* find(const Report& report, std::string_view key);

/// Unsigned value of a key, or `fallback` when absent or not a number.
unsigned long long number_or(const Report& report, std::string_view key,
                             unsigned long long fallback);

bool is_done(const Report& report);

}  // namespace pspstudio::mem
