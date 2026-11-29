#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace pspstudio::trace {

/// One PC sample from the kernel sampler.
struct PcSample {
  std::uint32_t epc = 0;
  std::uint8_t mode = 0;  ///< 1 user, 2 kernel.
};

struct SamplerModule {
  std::string name;
  std::uint32_t base = 0;
  std::uint32_t size = 0;
};

/// `host0:/sampler/samples.bin` as written by target/psp/sampler.
struct SamplesFile {
  std::uint32_t rate_hz = 0;
  std::uint32_t start_ts = 0;
  std::uint32_t sample_count = 0;
  std::uint32_t dropped = 0;
  std::vector<SamplerModule> modules;
  std::vector<PcSample> samples;

  static std::optional<SamplesFile> parse(std::span<const std::byte> data, std::string &error);
};

/// Resolves a sample address to a module name. Empty when nothing contains it —
/// an explicit miss, not a guess.
std::string module_for(const SamplesFile &file, std::uint32_t address);

}  // namespace pspstudio::trace
