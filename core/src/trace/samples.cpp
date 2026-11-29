#include "pspstudio/trace/samples.hpp"

#include <cstring>

namespace pspstudio::trace {
namespace {

constexpr std::size_t kHeaderLen = 32;
constexpr std::size_t kModuleLen = 36;
constexpr std::size_t kSampleLen = 8;

std::uint32_t get_u32(std::span<const std::byte> data, std::size_t at) {
  std::uint32_t value = 0;
  for (int i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(data[at + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

}  // namespace

std::optional<SamplesFile> SamplesFile::parse(std::span<const std::byte> data,
                                              std::string &error) {
  if (data.size() < kHeaderLen) {
    error = "samples file too short";
    return std::nullopt;
  }
  if (std::memcmp(data.data(), "PSPSAMP1", 8) != 0) {
    error = "bad magic: not a samples file";
    return std::nullopt;
  }

  SamplesFile file;
  file.rate_hz = get_u32(data, 8);
  file.start_ts = get_u32(data, 12);
  const std::uint32_t module_count = get_u32(data, 16);
  file.sample_count = get_u32(data, 20);
  file.dropped = get_u32(data, 24);

  const std::uint64_t modules_end =
      kHeaderLen + static_cast<std::uint64_t>(module_count) * kModuleLen;
  if (modules_end > data.size()) {
    error = "module table out of bounds";
    return std::nullopt;
  }

  file.modules.reserve(module_count);
  for (std::uint32_t i = 0; i < module_count; ++i) {
    const std::size_t at = kHeaderLen + static_cast<std::size_t>(i) * kModuleLen;
    SamplerModule module;
    const char *name = reinterpret_cast<const char *>(data.data() + at);
    const std::size_t len = strnlen(name, 28);
    module.name.assign(name, len);
    module.base = get_u32(data, at + 28);
    module.size = get_u32(data, at + 32);
    file.modules.push_back(std::move(module));
  }

  const std::size_t available = (data.size() - static_cast<std::size_t>(modules_end)) / kSampleLen;
  if (file.sample_count != 0 && available < file.sample_count) {
    error = "fewer samples present than the header claims";
    return std::nullopt;
  }
  const std::size_t count = file.sample_count != 0 ? file.sample_count : available;
  file.samples.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    const std::size_t at = static_cast<std::size_t>(modules_end) + i * kSampleLen;
    PcSample sample;
    sample.epc = get_u32(data, at);
    sample.mode = static_cast<std::uint8_t>(data[at + 4]);
    file.samples.push_back(sample);
  }
  return file;
}

std::string module_for(const SamplesFile &file, std::uint32_t address) {
  for (const auto &module : file.modules) {
    if (address >= module.base && address < module.base + module.size) {
      return module.name;
    }
  }
  return {};
}

}  // namespace pspstudio::trace
