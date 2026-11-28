#pragma once

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pspstudio::usbmark {

enum class Direction { read, write, duplex };

struct Options {
  std::string device;
  unsigned port = 0;
  Direction direction = Direction::read;
  std::size_t block_bytes = 64 * 1024;
  std::chrono::milliseconds duration{30000};
  std::chrono::milliseconds warmup{1000};
  std::size_t total_bytes = 0;
  unsigned repeats = 3;
  std::string host_root;
  std::string output;
  std::string probe;
  std::string pspsh = "pspsh";
  int run_timeout_s = 30;
  bool verify = false;
  bool allow_reset = false;
};

enum class ParseStatus { ok, help, error };

struct ParseResult {
  ParseStatus status = ParseStatus::ok;
  Options options{};
  std::string error;
};

/// Parses a byte count with an optional binary suffix: `4096`, `4K`, `4KiB`, `1M`, `1MiB`.
std::optional<std::size_t> parse_size(std::string_view text);

/// Parses a duration with an explicit unit: `30s`, `500ms`.
std::optional<std::chrono::milliseconds> parse_duration(std::string_view text);

/// The default PSPLink base port for a known device label.
std::optional<unsigned> default_port(std::string_view device);

ParseResult parse(const std::vector<std::string_view>& args);

std::string_view to_string(Direction direction);

}  // namespace pspstudio::usbmark
