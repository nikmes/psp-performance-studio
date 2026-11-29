#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "pspstudio/trace/trace.hpp"

namespace pspstudio::trace {

/// Watches a directory of `f-*.bin` frame files and appends them to a trace as
/// they appear, so a capture does not have to hold a whole session in memory.
///
/// A file that is still being written is left for the next poll: the size is
/// read twice and only a stable file is consumed. A file is deleted only after
/// its records are committed.
class LiveImporter {
 public:
  struct Poll {
    bool ok = true;
    std::size_t frames = 0;
    std::size_t records = 0;
    std::string error;
  };

  LiveImporter(std::string directory, std::string trace_path, std::vector<std::byte> metadata,
               bool delete_consumed = true,
               std::chrono::milliseconds quarantine_after = std::chrono::milliseconds(2000));

  bool open(std::string& error);
  Poll poll();
  bool flush(std::string& error);
  bool finish(std::string& error);
  /// Appends a marker record, e.g. capture stop, so the end of a recording is
  /// explicit rather than inferred from the last timestamp.
  bool add_marker(MarkerKind kind, std::uint32_t detail, std::string& error);

  std::size_t total_frames() const { return frames_; }
  std::size_t total_records() const { return records_; }
  /// Files renamed to `<name>.bad` because they never became valid frames.
  std::size_t total_quarantined() const { return quarantined_; }
  const std::string& partial_path() const { return writer_.partial_path(); }

 private:
  std::string directory_;
  Writer writer_;
  bool delete_consumed_;
  FrameConversionState state_;
  std::set<std::string> consumed_;
  std::map<std::string, std::chrono::steady_clock::time_point> pending_since_;
  std::chrono::milliseconds quarantine_after_;
  std::size_t frames_ = 0;
  std::size_t records_ = 0;
  std::size_t quarantined_ = 0;
};

}  // namespace pspstudio::trace
