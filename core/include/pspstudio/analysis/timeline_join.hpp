#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "pspstudio/trace/timeline.hpp"

namespace pspstudio::analysis {

/// One window of a trace after joining kind-3 (window), kind-5 (split) and
/// kind-4 (captured list) events by index.
struct JoinedWindow {
  std::uint32_t index = 0;
  std::uint32_t elapsed_us = 0;
  std::uint32_t build_us = 0;
  std::uint32_t wait_us = 0;
  std::uint32_t draws = 0xFFFFFFFFu;
  bool has_split = false;
  bool has_list = false;
  std::uint32_t list_words = 0;
  std::uint32_t list_commands = 0;
  std::uint32_t list_draws = 0;
  trace::WindowClass cls = trace::WindowClass::no_split;
};

struct JoinedTimeline {
  std::vector<JoinedWindow> windows;
  std::size_t orphans = 0;
  std::size_t malformed = 0;
};

/// Reads a PSPTRACE and joins its event kinds by index. The classification is
/// core/trace/timeline's, not this function's.
bool join_timeline(const std::string& path, JoinedTimeline& out, std::string& error);

}  // namespace pspstudio::analysis
