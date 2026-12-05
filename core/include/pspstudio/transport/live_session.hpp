#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "pspstudio/trace/live_import.hpp"

namespace pspstudio::transport {

/// A live recording session over the file channel: watch a directory of
/// `f-*.bin` frames, append them to a trace, and report whether data is
/// arriving. It does not open USB or start the PSP-side agent.
class LiveSession {
 public:
  enum class State { stopped, live, stale };

  struct Status {
    State state = State::stopped;
    std::size_t frames = 0;
    std::size_t records = 0;
    std::size_t quarantined = 0;
    std::uint64_t age_ms = 0;  ///< since the last new record
    std::string error;
  };

  bool start(const std::string& watch_dir, const std::string& trace_path, std::string& error);
  Status poll(std::uint64_t now_ms);
  bool stop(std::string& error);

  void set_stale_after_ms(std::uint64_t ms) { stale_after_ms_ = ms; }
  State state(std::uint64_t now_ms) const;

 private:
  std::unique_ptr<trace::LiveImporter> importer_;
  std::uint64_t last_progress_ms_ = 0;
  bool have_progress_ = false;
  std::uint64_t stale_after_ms_ = 1000;
  std::size_t last_records_ = 0;
};

const char* to_string(LiveSession::State state);

}  // namespace pspstudio::transport
