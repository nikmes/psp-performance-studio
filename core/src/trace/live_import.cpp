#include "pspstudio/trace/live_import.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <span>
#include <fstream>
#include <iterator>
#include <thread>

namespace pspstudio::trace {
namespace {

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return {};
  }
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

bool is_frame_name(const std::string& name) {
  return name.size() > 6 && name.rfind("f-", 0) == 0 &&
         name.compare(name.size() - 4, 4, ".bin") == 0;
}

}  // namespace

LiveImporter::LiveImporter(std::string directory, std::string trace_path,
                           std::vector<std::byte> metadata, bool delete_consumed,
                           std::chrono::milliseconds quarantine_after)
    : directory_(std::move(directory)),
      writer_(std::move(trace_path), std::move(metadata), 0, 0, 64 * 1024),
      delete_consumed_(delete_consumed),
      quarantine_after_(quarantine_after) {}

bool LiveImporter::open(std::string& error) { return writer_.open(error); }

LiveImporter::Poll LiveImporter::poll() {
  Poll result;
  std::error_code ec;
  if (!std::filesystem::is_directory(directory_, ec)) {
    result.ok = false;
    result.error = "watched directory does not exist: " + directory_;
    return result;
  }

  /* Sessions write into their own subdirectory, so the names cannot collide
   * across a restart; the key is the path relative to the watched root. */
  std::vector<std::pair<std::string, std::filesystem::path>> files;
  for (const auto& entry : std::filesystem::recursive_directory_iterator(directory_, ec)) {
    if (ec) {
      break;
    }
    if (!entry.is_regular_file(ec)) {
      continue;
    }
    if (is_frame_name(entry.path().filename().string())) {
      files.emplace_back(std::filesystem::relative(entry.path(), directory_, ec).string(),
                         entry.path());
    }
  }
  std::sort(files.begin(), files.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });

  std::vector<Record> records;
  for (const auto& [name, path] : files) {
    if (consumed_.count(name) != 0) {
      continue;
    }
    std::uintmax_t size = std::filesystem::file_size(path, ec);
    if (ec) {
      continue;
    }
    /* A file still being written changes size; wait for the next poll rather
     * than reading a half frame. */
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    const std::uintmax_t size_again = std::filesystem::file_size(path, ec);
    if (ec || size_again != size || size == 0) {
      continue;
    }

    const std::string bytes = read_file(path);
    if (bytes.empty()) {
      continue;
    }
    const auto data = std::span<const std::byte>(reinterpret_cast<const std::byte*>(bytes.data()),
                                                bytes.size());
    records.clear();
    std::string error;
    if (!records_from_frames(data, records, error, &state_)) {
      /* A torn file is not ready yet — until it stops changing. Anything else
       * is a bad file, and one bad file must not end a long capture. */
      const bool truncated = error.rfind("truncated", 0) == 0;
      if (truncated) {
        const auto now = std::chrono::steady_clock::now();
        const auto it = pending_since_.find(name);
        if (it == pending_since_.end()) {
          pending_since_[name] = now;
          continue;
        }
        if (now - it->second < quarantine_after_) {
          continue;
        }
      }

      /* Quarantine: rename, mark, keep going. */
      const std::string bad_path = path.string() + ".bad";
      std::error_code rename_ec;
      std::filesystem::rename(path, bad_path, rename_ec);
      consumed_.insert(name);
      pending_since_.erase(name);
      ++quarantined_;
      auto marker = make_marker(MarkerKind::quarantined_file, state_.nonce,
                                static_cast<std::uint32_t>(size));
      if (!writer_.add(marker, error)) {
        result.ok = false;
        result.error = error;
        return result;
      }
      result.records += 1;
      records_ += 1;
      continue;
    }
    pending_since_.erase(name);
    for (const auto& record : records) {
      if (!writer_.add(record, error)) {
        result.ok = false;
        result.error = error;
        return result;
      }
    }
    consumed_.insert(name);
    ++result.frames;
    result.records += records.size();
    frames_ += 1;
    records_ += records.size();
    if (delete_consumed_) {
      std::filesystem::remove(path, ec);
    }
  }
  return result;
}

bool LiveImporter::flush(std::string& error) { return writer_.flush(error); }

bool LiveImporter::add_marker(MarkerKind kind, std::uint32_t detail, std::string& error) {
  return writer_.add(make_marker(kind, state_.nonce, detail), error);
}

bool LiveImporter::finish(std::string& error) { return writer_.finish(error); }

}  // namespace pspstudio::trace
