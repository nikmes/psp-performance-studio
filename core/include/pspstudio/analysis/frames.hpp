#pragma once

#include <cstdint>

#include "pspstudio/trace/frame_times.hpp"

namespace pspstudio::analysis {

/// What a frames view shows. Computed here, once, so the CLI and any front end
/// consume the same numbers instead of each sorting the array their own way.
struct FramesSummary {
  std::uint32_t iterations = 0;
  std::uint32_t malformed = 0;
  std::uint32_t uninstrumented = 0;
  std::uint32_t p50_us = 0;
  std::uint32_t p99_us = 0;
  std::uint64_t total_draws = 0;
  std::uint32_t slowest_index = 0;
  std::uint32_t slowest_us = 0;
};

FramesSummary summarize_frames(const trace::FrameTimes& file);

}  // namespace pspstudio::analysis
