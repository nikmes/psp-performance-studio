#include <charconv>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include <fstream>
#include <iterator>

#include "pspstudio/protocol/frame.hpp"
#include "pspstudio/protocol/payload.hpp"
#include "pspstudio/sim/simulator.hpp"
#include "pspstudio/trace/trace.hpp"
#include "pspstudio/version.hpp"

namespace {

using pspstudio::sim::Options;
using pspstudio::trace::Reader;
using pspstudio::trace::Record;
using pspstudio::trace::Writer;

constexpr int kExitUsage = 2;
constexpr int kExitFailure = 1;

void print_help() {
  std::cout << R"(psp-studio-cli — headless capture and replay

Usage:
  psp-studio-cli --version
  psp-studio-cli capture --simulator --output <file> [--duration 10s]
                         [--seed 1] [--rate 60] [--drop-every <n>]
  psp-studio-cli replay <file> --summary

capture writes a PSPTRACE from a deterministic synthetic source. Its records
are labelled synthetic; nothing captured here came from hardware.
replay reopens a trace and prints a summary that is stable for a given file.

Hardware capture is not implemented yet; it needs the target agent.
)";
}

bool parse_duration(const std::string& text, std::uint64_t& out_us) {
  if (text.size() < 2) {
    return false;
  }
  std::size_t digits = text.size();
  std::uint64_t scale = 0;
  if (text.size() >= 2 && text.compare(text.size() - 2, 2, "ms") == 0) {
    scale = 1000;
    digits -= 2;
  } else if (text.back() == 's') {
    scale = 1000000;
    digits -= 1;
  } else {
    return false;
  }
  std::uint64_t value = 0;
  const auto result = std::from_chars(text.data(), text.data() + digits, value);
  if (result.ec != std::errc() || value == 0) {
    return false;
  }
  out_us = value * scale;
  return true;
}

bool take_value(const std::vector<std::string>& args, std::size_t index, std::string& out) {
  if (index + 1 >= args.size()) {
    return false;
  }
  out = args[index + 1];
  return true;
}

int import_frames(const std::string& frames_path, const std::string& output);

int run_capture(const std::vector<std::string>& args) {
  Options options;
  std::string output;
  std::string frames;
  bool simulator = false;

  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string& arg = args[i];
    std::string value;
    if (arg == "--simulator") {
      simulator = true;
    } else if (arg == "--output" && take_value(args, i, value)) {
      output = value;
      ++i;
    } else if (arg == "--frames" && take_value(args, i, value)) {
      frames = value;
      ++i;
    } else if (arg == "--duration" && take_value(args, i, value)) {
      if (!parse_duration(value, options.duration_us)) {
        std::cerr << "capture: bad duration " << value << "\n";
        return kExitUsage;
      }
      ++i;
    } else if (arg == "--seed" && take_value(args, i, value)) {
      options.seed = static_cast<std::uint32_t>(std::strtoul(value.c_str(), nullptr, 10));
      ++i;
    } else if (arg == "--rate" && take_value(args, i, value)) {
      options.rate_hz = static_cast<std::uint32_t>(std::strtoul(value.c_str(), nullptr, 10));
      ++i;
    } else if (arg == "--drop-every" && take_value(args, i, value)) {
      options.drop_every = static_cast<std::uint32_t>(std::strtoul(value.c_str(), nullptr, 10));
      ++i;
    } else {
      std::cerr << "capture: unknown or incomplete option " << arg << "\n";
      return kExitUsage;
    }
  }

  if (output.empty()) {
    std::cerr << "capture: --output is required\n";
    return kExitUsage;
  }
  if (!frames.empty()) {
    return import_frames(frames, output);
  }
  if (!simulator) {
    std::cerr << "capture: pass --simulator or --frames <file>\n";
    return kExitUsage;
  }

  const std::string metadata = "source=simulator\nseed=" + std::to_string(options.seed) +
                               "\nrate_hz=" + std::to_string(options.rate_hz) + "\n";
  std::vector<std::byte> meta_bytes;
  meta_bytes.reserve(metadata.size());
  for (const char ch : metadata) {
    meta_bytes.push_back(static_cast<std::byte>(ch));
  }
  const auto created = static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(
          std::chrono::system_clock::now().time_since_epoch())
          .count());

  Writer writer(output, meta_bytes, created, 0);
  std::string error;
  if (!writer.open(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }

  const auto records = pspstudio::sim::generate(options);
  for (const Record& record : records) {
    if (!writer.add(record, error)) {
      std::cerr << "capture: " << error << "\n";
      return kExitFailure;
    }
  }
  if (!writer.finish(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }

  std::cout << "captured " << records.size() << " records to " << output << "\n";
  return 0;
}

std::vector<std::byte> read_file_bytes(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return {};
  }
  std::vector<char> raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::vector<std::byte> out;
  out.reserve(raw.size());
  for (const char ch : raw) {
    out.push_back(static_cast<std::byte>(ch));
  }
  return out;
}

int import_frames(const std::string& frames_path, const std::string& output) {
  const auto bytes = read_file_bytes(frames_path);
  if (bytes.empty()) {
    std::cerr << "capture: cannot read " << frames_path << "\n";
    return kExitFailure;
  }

  const std::string metadata = "source=frames\nframes_file=" + frames_path + "\n";
  std::vector<std::byte> meta_bytes;
  for (const char ch : metadata) {
    meta_bytes.push_back(static_cast<std::byte>(ch));
  }

  pspstudio::trace::Writer writer(output, meta_bytes, 0, 0);
  std::string error;
  if (!writer.open(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }

  std::size_t offset = 0;
  std::size_t frames = 0;
  std::size_t records = 0;
  while (offset < bytes.size()) {
    const auto remaining = std::span<const std::byte>(bytes).subspan(offset);
    const auto decoded = pspstudio::protocol::decode(remaining);
    if (decoded.status == pspstudio::protocol::DecodeStatus::need_more) {
      break;
    }
    if (decoded.status != pspstudio::protocol::DecodeStatus::ok &&
        decoded.status != pspstudio::protocol::DecodeStatus::skipped) {
      std::cerr << "capture: frame at offset " << offset << " is invalid (status "
                << static_cast<int>(decoded.status) << ")\n";
      return kExitFailure;
    }
    if (decoded.status == pspstudio::protocol::DecodeStatus::ok) {
      ++frames;
      const auto type = static_cast<std::uint8_t>(decoded.header.type);
      if (type == 0x0B) {
        pspstudio::trace::Record record;
        record.type = pspstudio::trace::RecordType::stream_info;
        record.stream_id = decoded.header.stream_id;
        record.device_ts_us = decoded.header.device_ts_us;
        record.payload.assign(decoded.payload.begin(), decoded.payload.end());
        if (!writer.add(record, error)) {
          std::cerr << "capture: " << error << "\n";
          return kExitFailure;
        }
        ++records;
      } else if (type == 0x10) {
        const auto batch = pspstudio::protocol::decode_telemetry(decoded.payload);
        if (!batch.has_value()) {
          std::cerr << "capture: telemetry payload at offset " << offset << " is invalid\n";
          return kExitFailure;
        }
        for (const auto& sample : batch->samples) {
          pspstudio::trace::Record record;
          record.type = pspstudio::trace::RecordType::sample;
          record.stream_id = decoded.header.stream_id;
          record.device_ts_us = sample.device_ts_us;
          record.host_ts_us = decoded.header.device_ts_us;
          record.seq = sample.seq;
          record.quality = sample.quality;
          record.provenance = sample.provenance;
          record.payload = sample.payload;
          if (!writer.add(record, error)) {
            std::cerr << "capture: " << error << "\n";
            return kExitFailure;
          }
          ++records;
        }
      } else if (type == 0x12) {
        const auto report = pspstudio::protocol::decode_drop_report(decoded.payload);
        if (!report.has_value()) {
          std::cerr << "capture: drop report at offset " << offset << " is invalid\n";
          return kExitFailure;
        }
        pspstudio::trace::Record record;
        record.type = pspstudio::trace::RecordType::drop;
        record.stream_id = report->stream_id;
        record.device_ts_us = decoded.header.device_ts_us;
        record.seq = report->first_missing_seq;
        record.payload.assign(decoded.payload.begin(), decoded.payload.end());
        if (!writer.add(record, error)) {
          std::cerr << "capture: " << error << "\n";
          return kExitFailure;
        }
        ++records;
      }
    }
    offset += decoded.consumed;
  }

  if (!writer.finish(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "imported " << frames << " frames into " << records << " records: " << output
            << "\n";
  return 0;
}

int run_replay(const std::vector<std::string>& args) {
  std::string path;
  bool summary = false;
  for (const auto& arg : args) {
    if (arg == "--summary") {
      summary = true;
    } else if (path.empty()) {
      path = arg;
    } else {
      std::cerr << "replay: unexpected argument " << arg << "\n";
      return kExitUsage;
    }
  }
  if (path.empty()) {
    std::cerr << "replay: a trace path is required\n";
    return kExitUsage;
  }

  std::string error;
  auto reader = Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "replay: " << error << "\n";
    return kExitFailure;
  }

  pspstudio::trace::Summary result;
  if (!pspstudio::trace::summarize(*reader, result, error)) {
    std::cerr << "replay: " << error << "\n";
    return kExitFailure;
  }
  static_cast<void>(summary);  // accepted for compatibility; replay always summarises
  std::cout << pspstudio::trace::format_summary(path, result);
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string> args;
  args.reserve(static_cast<std::size_t>(argc > 0 ? argc - 1 : 0));
  for (int i = 1; i < argc; ++i) {
    args.emplace_back(argv[i]);
  }

  if (args.empty()) {
    print_help();
    return 0;
  }
  if (args[0] == "--version") {
    std::cout << "psp-studio-cli " << pspstudio::version_string() << '\n';
    return 0;
  }
  if (args[0] == "--help" || args[0] == "-h") {
    print_help();
    return 0;
  }

  const std::vector<std::string> rest(args.begin() + 1, args.end());
  if (args[0] == "capture") {
    return run_capture(rest);
  }
  if (args[0] == "replay") {
    return run_replay(rest);
  }

  std::cerr << "unknown command: " << args[0] << "\n\n";
  print_help();
  return kExitUsage;
}
