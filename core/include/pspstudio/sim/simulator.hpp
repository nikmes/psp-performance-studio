#pragma once

#include <cstdint>
#include <vector>

#include "pspstudio/trace/trace.hpp"

namespace pspstudio::sim {

struct Options {
  std::uint64_t duration_us = 10'000'000;
  std::uint32_t rate_hz = 60;
  std::uint32_t seed = 1;
  /// Every N-th sample is dropped and replaced by a drop record. 0 disables.
  std::uint32_t drop_every = 0;
  std::uint16_t stream_id = 1;
};

/// Deterministic synthetic capture. The same options always produce the same
/// records, byte for byte, so replay can be compared exactly.
std::vector<trace::Record> generate(const Options& options);

}  // namespace pspstudio::sim
