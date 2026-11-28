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
                           std::vector<std::byte> metadata, bool delete_consumed)
    : directory_(std::move(directory)),
      writer_(std::move(trace_path), std::move(metadata), 0, 0, 64 * 1024),
      delete_consumed_(delete_consumed) {}

bool LiveImporter::open(std::string& error) { return writer_.open(error); }

LiveImporter::Poll LiveImporter::poll() {
  Poll result;
  std::error_code ec;
  if (!std::filesystem::is_directory(directory_, ec)) {
    result.ok = false;
    result.error = "watched directory does not exist: " + directory_;
    return result;
  }

  std::vector<std::string> names;
  for (const auto& entry : std::filesystem::directory_iterator(directory_, ec)) {
    if (ec) {
      break;
    }
    const std::string name = entry.path().filename().string();
    if (is_frame_name(name)) {
      names.push_back(name);
    }
  }
  std::sort(names.begin(), names.end());

  std::vector<Record> records;
  for (const auto& name : names) {
    if (consumed_.count(name) != 0) {
      continue;
    }
    const std::filesystem::path path = std::filesystem::path(directory_) / name;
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
    if (!records_from_frames(data, records, error)) {
      /* Truncation means the frame is not ready yet; anything else is real. */
      if (error.rfind("truncated", 0) == 0) {
        continue;
      }
      result.ok = false;
      result.error = name + ": " + error;
      return result;
    }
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

bool LiveImporter::finish(std::string& error) { return writer_.finish(error); }

}  // namespace pspstudio::trace
