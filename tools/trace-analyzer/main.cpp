#include <iostream>
#include <string>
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
  if (args[0] == "prune") {
    return prune(args[1], argc, argv);
  }
  std::cerr << "unknown command: " << args[0] << "\n";
  print_help();
  return 2;
}
