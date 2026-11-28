#include "options.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <limits>

namespace pspstudio::usbmark {
namespace {

constexpr std::size_t kMinBlock = 1024;
constexpr std::size_t kMaxBlock = 1024 * 1024;
constexpr auto kMinDuration = std::chrono::milliseconds{1000};
constexpr unsigned kMinRepeats = 3;

bool is_power_of_two(std::size_t value) { return value != 0 && (value & (value - 1)) == 0; }

std::optional<std::size_t> parse_unsigned(std::string_view text) {
  if (text.empty()) {
    return std::nullopt;
  }
  std::size_t value = 0;
  for (const char ch : text) {
    if (ch < '0' || ch > '9') {
      return std::nullopt;
    }
    const auto digit = static_cast<std::size_t>(ch - '0');
    if (value > (std::numeric_limits<std::size_t>::max() - digit) / 10) {
      return std::nullopt;
    }
    value = value * 10 + digit;
  }
  return value;
}

std::string upper(std::string_view text) {
  std::string out(text);
  std::transform(out.begin(), out.end(), out.begin(),
                 [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
  return out;
}

}  // namespace

std::optional<std::size_t> parse_size(std::string_view text) {
  std::size_t multiplier = 1;
  if (text.size() >= 2 && upper(text.substr(text.size() - 2)) == "IB") {
    text.remove_suffix(2);
  }
  if (!text.empty()) {
    const char suffix = static_cast<char>(std::toupper(static_cast<unsigned char>(text.back())));
    if (suffix == 'K') {
      multiplier = 1024;
      text.remove_suffix(1);
    } else if (suffix == 'M') {
      multiplier = 1024 * 1024;
      text.remove_suffix(1);
    } else if (suffix == 'B') {
      text.remove_suffix(1);
    }
  }
  const auto base = parse_unsigned(text);
  if (!base || *base > std::numeric_limits<std::size_t>::max() / multiplier) {
    return std::nullopt;
  }
  return *base * multiplier;
}

std::optional<std::chrono::milliseconds> parse_duration(std::string_view text) {
  if (text.size() < 2) {
    return std::nullopt;
  }
  const char unit = static_cast<char>(std::toupper(static_cast<unsigned char>(text.back())));
  std::chrono::milliseconds scale{0};
  std::size_t digits = text.size() - 1;
  if (unit == 'S') {
    const bool milliseconds =
        text.size() >= 2 &&
        std::toupper(static_cast<unsigned char>(text[text.size() - 2])) == 'M';
    if (milliseconds) {
      scale = std::chrono::milliseconds{1};
      digits -= 1;
    } else {
      scale = std::chrono::milliseconds{1000};
    }
  } else {
    return std::nullopt;
  }
  const auto value = parse_unsigned(text.substr(0, digits));
  if (!value) {
    return std::nullopt;
  }
  return std::chrono::milliseconds{static_cast<long long>(*value) * scale.count()};
}

std::optional<unsigned> default_port(std::string_view device) {
  if (device == "psp-street") {
    return 10000u;
  }
  if (device == "psp-1000") {
    return 11000u;
  }
  return std::nullopt;
}

std::string_view to_string(Direction direction) {
  switch (direction) {
    case Direction::read:
      return "read";
    case Direction::write:
      return "write";
    case Direction::duplex:
      return "duplex";
  }
  return "read";
}

ParseResult parse(const std::vector<std::string_view>& args) {
  ParseResult result;
  Options options;
  bool device_set = false;
  bool port_set = false;

  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string_view flag = args[i];
    if (flag == "--help" || flag == "-h") {
      result.status = ParseStatus::help;
      return result;
    }
    if (flag == "--allow-reset") {
      options.allow_reset = true;
      continue;
    }
    if (flag == "--verify") {
      options.verify = true;
      continue;
    }
    if (i + 1 >= args.size()) {
      result.status = ParseStatus::error;
      result.error = std::string(flag) + " needs a value";
      return result;
    }
    const std::string_view value = args[++i];

    if (flag == "--device") {
      if (value.empty()) {
        result.status = ParseStatus::error;
        result.error = "--device needs a non-empty label";
        return result;
      }
      options.device = std::string(value);
      device_set = true;
    } else if (flag == "--port") {
      const auto port = parse_unsigned(value);
      if (!port || *port == 0 || *port > 65535) {
        result.status = ParseStatus::error;
        result.error = "--port must be 1..65535, got " + std::string(value);
        return result;
      }
      options.port = static_cast<unsigned>(*port);
      port_set = true;
    } else if (flag == "--direction") {
      if (value == "read") {
        options.direction = Direction::read;
      } else if (value == "write") {
        options.direction = Direction::write;
      } else if (value == "duplex") {
        options.direction = Direction::duplex;
      } else {
        result.status = ParseStatus::error;
        result.error = "--direction must be read, write or duplex, got " + std::string(value);
        return result;
      }
    } else if (flag == "--block") {
      const auto block = parse_size(value);
      if (!block) {
        result.status = ParseStatus::error;
        result.error = "--block is not a byte count: " + std::string(value);
        return result;
      }
      if (*block < kMinBlock || *block > kMaxBlock || !is_power_of_two(*block)) {
        result.status = ParseStatus::error;
        result.error = "--block must be a power of two between 1K and 1M, got " +
                       std::string(value);
        return result;
      }
      options.block_bytes = *block;
    } else if (flag == "--duration") {
      const auto duration = parse_duration(value);
      if (!duration || *duration < kMinDuration) {
        result.status = ParseStatus::error;
        result.error = "--duration must be at least 1000ms, written like 30s or 500ms, got " +
                       std::string(value);
        return result;
      }
      options.duration = *duration;
    } else if (flag == "--warmup") {
      const auto warmup = parse_duration(value);
      if (!warmup) {
        result.status = ParseStatus::error;
        result.error = "--warmup is not a duration: " + std::string(value);
        return result;
      }
      options.warmup = *warmup;
    } else if (flag == "--total") {
      const auto total = parse_size(value);
      if (!total || *total == 0) {
        result.status = ParseStatus::error;
        result.error = "--total is not a byte count: " + std::string(value);
        return result;
      }
      options.total_bytes = *total;
    } else if (flag == "--repeats") {
      const auto repeats = parse_unsigned(value);
      if (!repeats || *repeats < kMinRepeats) {
        result.status = ParseStatus::error;
        result.error = "--repeats must be at least 3, got " + std::string(value);
        return result;
      }
      options.repeats = static_cast<unsigned>(*repeats);
    } else if (flag == "--host-root") {
      if (value.empty() || value.front() != '/') {
        result.status = ParseStatus::error;
        result.error = "--host-root must be an absolute path; got " + std::string(value);
        return result;
      }
      options.host_root = std::string(value);
    } else if (flag == "--probe") {
      if (value.empty()) {
        result.status = ParseStatus::error;
        result.error = "--probe needs a path to usbmark.prx";
        return result;
      }
      options.probe = std::string(value);
    } else if (flag == "--pspsh") {
      if (value.empty()) {
        result.status = ParseStatus::error;
        result.error = "--pspsh needs a path";
        return result;
      }
      options.pspsh = std::string(value);
    } else if (flag == "--timeout") {
      const auto seconds = parse_unsigned(value);
      if (!seconds || *seconds < 1 || *seconds > 600) {
        result.status = ParseStatus::error;
        result.error = "--timeout must be 1..600 seconds, got " + std::string(value);
        return result;
      }
      options.run_timeout_s = static_cast<int>(*seconds);
    } else if (flag == "--output") {
      if (value.empty()) {
        result.status = ParseStatus::error;
        result.error = "--output needs a path";
        return result;
      }
      options.output = std::string(value);
    } else {
      result.status = ParseStatus::error;
      result.error = "unknown option " + std::string(flag);
      return result;
    }
  }

  if (!device_set) {
    result.status = ParseStatus::error;
    result.error = "--device is required (psp-street or psp-1000)";
    return result;
  }
  if (options.warmup >= options.duration) {
    result.status = ParseStatus::error;
    result.error = "--warmup must be shorter than --duration";
    return result;
  }
  if (options.total_bytes != 0 && options.total_bytes < options.block_bytes) {
    result.status = ParseStatus::error;
    result.error = "--total must be at least one --block";
    return result;
  }
  if (!options.probe.empty() && options.host_root.empty()) {
    result.status = ParseStatus::error;
    result.error = "a run needs --host-root; without --probe the plan is only echoed";
    return result;
  }
  if (!port_set) {
    const auto port = default_port(options.device);
    if (!port) {
      result.status = ParseStatus::error;
      result.error = "unknown device label " + options.device +
                     "; pass --port explicitly for an unlisted device";
      return result;
    }
    options.port = *port;
  }
  result.options = std::move(options);
  return result;
}

}  // namespace pspstudio::usbmark
