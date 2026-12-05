#include "pspstudio/transport/live_session.hpp"

#include <filesystem>
#include <vector>

namespace pspstudio::transport {

const char* to_string(LiveSession::State state) {
  switch (state) {
    case LiveSession::State::stopped:
      return "stopped";
    case LiveSession::State::live:
      return "live";
    case LiveSession::State::stale:
      return "stale";
  }
  return "unknown";
}

bool LiveSession::start(const std::string& watch_dir, const std::string& trace_path,
                        std::string& error) {
  std::error_code ec;
  if (!std::filesystem::is_directory(watch_dir, ec)) {
    error = "watch directory does not exist: " + watch_dir;
    return false;
  }
  const std::string metadata = "source=live\nwatch_dir=" + watch_dir + "\n";
  std::vector<std::byte> meta_bytes;
  for (const char ch : metadata) {
    meta_bytes.push_back(static_cast<std::byte>(ch));
  }
  auto importer =
      std::make_unique<trace::LiveImporter>(watch_dir, trace_path, meta_bytes, true);
  if (!importer->open(error)) {
    return false;
  }
  importer_ = std::move(importer);
  last_records_ = 0;
  last_progress_ms_ = 0;
  have_progress_ = false;
  return true;
}

LiveSession::Status LiveSession::poll(std::uint64_t now_ms) {
  Status status;
  if (importer_ == nullptr) {
    return status;
  }
  if (!have_progress_) {
    last_progress_ms_ = now_ms;
    have_progress_ = true;
  }
  const auto poll = importer_->poll();
  if (!poll.ok) {
    status.error = poll.error;
    return status;
  }
  if (importer_->total_records() > last_records_) {
    last_records_ = importer_->total_records();
    last_progress_ms_ = now_ms;
  }
  status.state = state(now_ms);
  status.frames = importer_->total_frames();
  status.records = importer_->total_records();
  status.quarantined = importer_->total_quarantined();
  status.age_ms = now_ms > last_progress_ms_ ? now_ms - last_progress_ms_ : 0;
  return status;
}

LiveSession::State LiveSession::state(std::uint64_t now_ms) const {
  if (importer_ == nullptr) {
    return State::stopped;
  }
  const std::uint64_t progress = have_progress_ ? last_progress_ms_ : now_ms;
  return now_ms > progress && now_ms - progress > stale_after_ms_ ? State::stale : State::live;
}

bool LiveSession::stop(std::string& error) {
  if (importer_ == nullptr) {
    return true;
  }
  const bool marked =
      importer_->add_marker(trace::MarkerKind::capture_stop, 0, error);
  const bool finished = importer_->finish(error);
  importer_.reset();
  return marked && finished;
}

}  // namespace pspstudio::transport
