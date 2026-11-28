#include <iostream>
#include <string>
#include <vector>

#include "pspstudio/trace/trace.hpp"

namespace {

constexpr int kExitFailure = 1;

void print_help() {
  std::cout << R"(trace-analyzer — inspect a PSPTRACE recording

Usage:
  trace-analyzer verify <file>    Rebuild the index by scanning and compare it
                                  with the stored index.
  trace-analyzer summary <file>   Print the replay summary.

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
  std::cerr << "unknown command: " << args[0] << "\n";
  print_help();
  return 2;
}
