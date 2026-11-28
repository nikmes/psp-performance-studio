#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace pspstudio::trace {

/// Rolling retention for finalized traces in one directory.
///
/// Only `*.psptrace` files are candidates. A `*.psptrace.partial` is never
/// deleted, and a trace with a `<trace>.pin` sidecar is never deleted: a crash
/// or a deliberate pin outranks the window.
struct RetentionPolicy {
  /// 0 disables the size limit.
  std::uint64_t max_bytes = 0;
  /// 0 disables the age limit.
  std::chrono::seconds max_age{0};
};

struct RetentionOutcome {
  bool ok = true;
  std::size_t deleted = 0;
  std::uint64_t freed_bytes = 0;
  std::size_t kept = 0;
  std::string error;
};

/// Deletes the oldest unpinned traces until the directory fits the policy.
/// Pinned traces count toward the window but are never deleted, so a pin can
/// leave the directory above its limit; that is deliberate and visible.
RetentionOutcome apply_retention(const std::string& directory, const RetentionPolicy& policy);

/// Writes or removes the `<trace>.pin` sidecar.
bool set_pinned(const std::string& trace_path, bool pinned, std::string& error);

/// Parses `4096`, `64K`, `1M`, `2G` (binary suffixes). Returns nullopt on junk.
std::optional<std::uint64_t> parse_size(std::string_view text);

/// Parses `30s`, `10m`, `2h`, `500ms`. Returns nullopt on junk.
std::optional<std::chrono::seconds> parse_duration(std::string_view text);

}  // namespace pspstudio::trace
