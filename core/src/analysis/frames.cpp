#include "pspstudio/analysis/frames.hpp"

#include <algorithm>
#include <vector>

namespace pspstudio::analysis {

FramesSummary summarize_frames(const trace::FrameTimes& file) {
  FramesSummary summary;
  summary.iterations = static_cast<std::uint32_t>(file.frames.size());
  summary.malformed = static_cast<std::uint32_t>(file.malformed);

  std::vector<std::uint32_t> elapsed;
  elapsed.reserve(file.frames.size());
  for (const auto& frame : file.frames) {
    elapsed.push_back(frame.elapsed_us);
    if (frame.elapsed_us > summary.slowest_us) {
      summary.slowest_us = frame.elapsed_us;
      summary.slowest_index = frame.index;
    }
    if (trace::is_uninstrumented(frame.draws)) {
      ++summary.uninstrumented;
    } else {
      summary.total_draws += frame.draws;
    }
  }

  std::sort(elapsed.begin(), elapsed.end());
  summary.p50_us = trace::percentile(elapsed, 50);
  summary.p99_us = trace::percentile(elapsed, 99);
  return summary;
}

}  // namespace pspstudio::analysis
