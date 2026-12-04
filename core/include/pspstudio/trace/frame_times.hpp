#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pspstudio::trace {

/// One line of `gu-scene`'s `iterations.txt`.
///
/// `draws`, `vertices` and `teximages` are `kUninstrumented` when the scene was
/// built without counters — an explicit "not measured", never a zero.
struct FrameTime {
  std::uint32_t index = 0;
  std::uint32_t elapsed_us = 0;
  std::uint32_t build_us = 0;
  std::uint32_t wait_us = 0;
  std::uint32_t draws = 0;
  std::uint32_t vertices = 0;
  std::uint32_t teximages = 0;
  /// False for a 5-field line (the Sprint 9 format), where build and wait were
  /// not recorded and must not be read as zero microseconds of work.
  bool has_split = false;
};

struct FrameTimes {
  std::vector<FrameTime> frames;
  std::size_t malformed = 0;
};

inline constexpr std::uint32_t kUninstrumented = 0xFFFFFFFFu;

inline bool is_uninstrumented(std::uint32_t value) { return value == kUninstrumented; }

/// Parses `index elapsed_us draws vertices teximages` (5 fields) or
/// `index elapsed_us build_us wait_us draws vertices teximages` (7 fields) per
/// line. Blank lines and `#` comments are ignored; any other shape increments
/// `malformed` instead of being dropped. Fails only when no record survives.
std::optional<FrameTimes> parse_frame_times(std::string_view text, std::string& error);

/// Nearest-rank percentile over ascending values, `p` in 1..100. Returns 0 for
/// an empty input.
std::uint32_t percentile(const std::vector<std::uint32_t>& ascending, int p);

}  // namespace pspstudio::trace
