#include <iostream>
#include <string>
#include <algorithm>
#include <map>
#include <vector>

#include "pspstudio/trace/retention.hpp"
#include "pspstudio/trace/trace.hpp"

namespace {

constexpr int kExitFailure = 1;

void print_help() {
  std::cout << R"(trace-analyzer — inspect a PSPTRACE recording

Usage:
  trace-analyzer verify <file>    Rebuild the index by scanning and compare it
                                  with the stored index.
  trace-analyzer summary <file>   Print the replay summary.
  trace-analyzer streams <file>   Per stream: sample count and the value range
                                  of 4-byte payloads, so a "measured" claim can
                                  be checked against the numbers.
  trace-analyzer prune <dir> [--size 100M] [--age 1h]
                                  Apply rolling retention to a directory of
                                  traces. Pinned traces and *.partial are kept.

verify exists to prove the index is reproducible: the footer index and a full
chunk scan must agree, or the file is not trustworthy.
)";
}

int verify(const std::string& path) {
  std::vector<pspstudio::trace::ChunkInfo> rebuilt;
  std::string error;
  if (!pspstudio::trace::Reader::rebuild_index(path, rebuilt, error)) {
    std::cerr << "verify: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "verify: ok, " << rebuilt.size() << " chunks agree with the stored index\n";
  return 0;
}

int streams(const std::string& path) {
  std::string error;
  auto reader = pspstudio::trace::Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "streams: " << error << "\n";
    return kExitFailure;
  }
  struct Stats {
    std::size_t samples = 0;
    std::uint32_t min = 0xFFFFFFFFu;
    std::uint32_t max = 0;
    std::string name;
    int provenance = -1;
  };
  std::map<std::uint16_t, Stats> stats;

  for (std::size_t i = 0; i < reader->chunks().size(); ++i) {
    std::vector<pspstudio::trace::Record> records;
    if (!reader->read_chunk(i, records, error)) {
      continue;
    }
    for (const auto& record : records) {
      if (record.type == pspstudio::trace::RecordType::stream_info &&
          record.payload.size() > 21) {
        stats[record.stream_id].name.assign(
            reinterpret_cast<const char*>(record.payload.data() + 21), record.payload.size() - 21);
        stats[record.stream_id].provenance = static_cast<int>(record.payload[14]);
      }
      if (record.type != pspstudio::trace::RecordType::sample || record.payload.size() != 4) {
        continue;
      }
      const std::uint32_t value = static_cast<std::uint32_t>(record.payload[0]) |
                                  (static_cast<std::uint32_t>(record.payload[1]) << 8) |
                                  (static_cast<std::uint32_t>(record.payload[2]) << 16) |
                                  (static_cast<std::uint32_t>(record.payload[3]) << 24);
      auto& entry = stats[record.stream_id];
      ++entry.samples;
      entry.min = std::min(entry.min, value);
      entry.max = std::max(entry.max, value);
    }
  }

  for (const auto& [id, entry] : stats) {
    std::cout << "stream " << id << " (" << (entry.name.empty() ? "unnamed" : entry.name)
              << "): samples=" << entry.samples;
    if (entry.provenance >= 0) {
      std::cout << " provenance="
                << (entry.provenance == 1 ? "measured"
                                          : entry.provenance == 2 ? "synthetic" : "other");
    }
    if (entry.samples > 0) {
      std::cout << " min=" << entry.min << " max=" << entry.max
                << " span=" << (entry.max - entry.min);
    }
    std::cout << "\n";
  }
  return 0;
}

int prune(const std::string& directory, int argc, char** argv) {
  pspstudio::trace::RetentionPolicy policy;
  for (int i = 3; i < argc; ++i) {  // argv[2] is the directory
    const std::string arg = argv[i];
    if (arg == "--size" && i + 1 < argc) {
      const auto bytes = pspstudio::trace::parse_size(argv[++i]);
      if (!bytes) {
        std::cerr << "prune: bad --size\n";
        return 2;
      }
      policy.max_bytes = *bytes;
    } else if (arg == "--age" && i + 1 < argc) {
      const auto age = pspstudio::trace::parse_duration(argv[++i]);
      if (!age) {
        std::cerr << "prune: bad --age\n";
        return 2;
      }
      policy.max_age = *age;
    } else {
      std::cerr << "prune: unknown option " << arg << "\n";
      return 2;
    }
  }
  const auto outcome = pspstudio::trace::apply_retention(directory, policy);
  if (!outcome.ok) {
    std::cerr << "prune: " << outcome.error << "\n";
    return kExitFailure;
  }
  std::cout << "prune: deleted " << outcome.deleted << ", freed " << outcome.freed_bytes
            << " bytes, kept " << outcome.kept << "\n";
  return 0;
}

int summary(const std::string& path) {
  std::string error;
  auto reader = pspstudio::trace::Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "summary: " << error << "\n";
    return kExitFailure;
  }
  pspstudio::trace::Summary result;
  if (!pspstudio::trace::summarize(*reader, result, error)) {
    std::cerr << "summary: " << error << "\n";
    return kExitFailure;
  }
  std::cout << pspstudio::trace::format_summary(path, result);
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string> args(argv + 1, argv + argc);
  if (args.empty() || args[0] == "--help" || args[0] == "-h") {
    print_help();
    return args.empty() ? 2 : 0;
  }
  if (args[0] == "--version") {
    std::cout << "trace-analyzer 0.1.0 (host)\n";
    return 0;
  }
  if (args.size() < 2) {
    std::cerr << "trace-analyzer: " << args[0] << " needs a file\n";
    return 2;
  }
  if (args[0] == "verify") {
    return verify(args[1]);
  }
  if (args[0] == "summary") {
    return summary(args[1]);
  }
  if (args[0] == "streams") {
    return streams(args[1]);
  }
  if (args[0] == "prune") {
    return prune(args[1], argc, argv);
  }
  std::cerr << "unknown command: " << args[0] << "\n";
  print_help();
  return 2;
}
