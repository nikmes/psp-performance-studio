#pragma once

#include <cstdint>
#include <vector>

namespace pspstudio::trace {

/// One iteration window as the timeline sees it.
struct TimelineWindow {
  std::uint32_t index = 0;
  std::uint32_t elapsed_us = 0;
  std::uint32_t build_us = 0;
  std::uint32_t wait_us = 0;
  std::uint32_t draws = 0xFFFFFFFFu;
  bool has_split = false;
};

enum class WindowClass {
  no_split,      /// recorded without build/wait (Sprint 9 format)
  uniform,       /// every window looks alike; no normal population to judge against
  unclassified,  /// too few windows share this work count
  stall,         /// build time far above its own work group, without wait
  ge_wait,       /// waiting dominates building
  cpu,           /// building dominates, within the group's normal range
};

const char* class_name(WindowClass value);

/// Classifies each window against its own work group.
///
/// The rule, fixed before any fixture was run: group by the `draws` counter;
/// within a group of at least 10 windows, `stall` if
/// `build_us > 5 × median build_us` and `wait_us < build_us`; `ge_wait` if
/// `wait_us > build_us`; otherwise `cpu`. If the whole trace's slowest window
/// is within 1.5× its median, there is no normal population and every window
/// is `uniform` — a uniformly stalled trace must not be reported as CPU-bound.
std::vector<WindowClass> classify(const std::vector<TimelineWindow>& windows);

}  // namespace pspstudio::trace
