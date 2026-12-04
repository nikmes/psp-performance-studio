#pragma once

#include <cstdint>

namespace pspstudio::analysis {

/// USB transfer budget for a file of `bytes` at a measured rate. The frame
/// budget is the documented 60 Hz period; the result is arithmetic, not a
/// measurement.
struct TransferBudget {
  double transfer_ms = 0.0;
  double percent_of_frame = 0.0;
  static constexpr double kFrameMs = 16.7;
};

TransferBudget transfer_budget(std::uint64_t bytes, double mib_per_second);

}  // namespace pspstudio::analysis
