#pragma once

#include <cstdint>
#include <string>

#include "pspstudio/trace/trace.hpp"

namespace pspstudio::analysis {

/// A recording as the recorder view shows it: the trace summary plus the file
/// size it occupies.
struct RecordingSummary {
  trace::Summary trace;
  std::uint64_t file_bytes = 0;
};

bool summarize_recording(const std::string& path, RecordingSummary& out, std::string& error);

}  // namespace pspstudio::analysis
