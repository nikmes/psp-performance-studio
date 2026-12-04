#include "pspstudio/analysis/recording.hpp"

#include <filesystem>

namespace pspstudio::analysis {

bool summarize_recording(const std::string& path, RecordingSummary& out, std::string& error) {
  auto reader = trace::Reader::open(path, error);
  if (reader == nullptr) {
    return false;
  }
  if (!trace::summarize(*reader, out.trace, error)) {
    return false;
  }
  std::error_code ec;
  const auto size = std::filesystem::file_size(path, ec);
  out.file_bytes = ec ? 0 : static_cast<std::uint64_t>(size);
  return true;
}

}  // namespace pspstudio::analysis
