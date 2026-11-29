#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace pspstudio::counters {

struct Entry {
  std::string name;
  std::uint64_t calls = 0;
  std::uint64_t ticks_us = 0;
};

struct Table {
  std::vector<Entry> entries;
  std::size_t malformed = 0;
};

/// Parses one `name calls ticks_us` line per function. Blank lines and lines
/// starting with `#` are ignored; any other shape increments `malformed`
/// instead of being dropped, so a broken run cannot look like a clean one.
Table parse(std::string_view text);

/// Cost order: ticks descending, ties by name so two runs agree. Counts are
/// reported, not used for ordering — the cheaper function may be called more.
std::vector<Entry> rank(const Table& table);

std::string format(const Table& table, const std::vector<Entry>& ranked);

}  // namespace pspstudio::counters
