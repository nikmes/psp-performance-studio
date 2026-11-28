#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "pspstudio/version.hpp"
#include "options.hpp"

namespace {

constexpr int kExitUsage = 2;

void print_help() {
  std::cout << R"(usbmark — measure the PSPLink/USBHostFS link

Usage:
  usbmark --device <label> [--port <n>] [--direction read|write|duplex]
          [--block 1K|4K|16K|64K|1M] [--duration 30s] [--warmup 1s]
          [--total 4M] [--repeats 3] [--host-root <dir>]
          [--output <path.json>] [--allow-reset]

Flags:
  --device       Label recorded in the result; psp-street or psp-1000.
                 The label selects the default PSPLink base port.
  --port         PSPLink base port; 10000 for psp-street, 11000 for psp-1000.
  --direction    read (device to host), write (host to device) or duplex.
  --block        Transfer block size, a power of two from 1K to 1M. Default 64K.
  --duration     Measurement window, at least 1000ms. Default 30s.
  --warmup       Leading time excluded from statistics. Default 1s.
  --total        Stop after this many bytes, or at --duration, whichever is
                 first. Without it the run is duration-bound.
  --repeats      Independent runs, at least 3. Default 3.
  --host-root    Absolute path of this console's host0: directory, i.e. the
                 bridge's working directory. Artifacts go in <host-root>/usbmark/.
                 Required for a real run; optional for a plan echo.
  --output       JSON result path. Without it the summary goes to stdout.
  --allow-reset  Permit the harness to reset the console between runs.
                 Off by default: the harness attaches to a running probe.
  -h, --help     This text.

The link is measured through PSPLink/USBHostFS, not raw USB, because that is
the transport the product uses. Control-plane responsiveness is measured
separately and labelled as such.
)";
}

std::string format_bytes(std::size_t bytes) {
  if (bytes >= 1024 * 1024 && bytes % (1024 * 1024) == 0) {
    return std::to_string(bytes / (1024 * 1024)) + " MiB";
  }
  if (bytes >= 1024 && bytes % 1024 == 0) {
    return std::to_string(bytes / 1024) + " KiB";
  }
  return std::to_string(bytes) + " bytes";
}

std::string format_duration(std::chrono::milliseconds duration) {
  if (duration.count() % 1000 == 0) {
    return std::to_string(duration.count() / 1000) + " s";
  }
  return std::to_string(duration.count()) + " ms";
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string_view> args;
  args.reserve(static_cast<std::size_t>(argc > 0 ? argc - 1 : 0));
  for (int i = 1; i < argc; ++i) {
    args.emplace_back(argv[i]);
  }

  const auto result = pspstudio::usbmark::parse(args);
  switch (result.status) {
    case pspstudio::usbmark::ParseStatus::help:
      print_help();
      return 0;
    case pspstudio::usbmark::ParseStatus::error:
      std::cerr << "usbmark: " << result.error << "\n\n";
      print_help();
      return kExitUsage;
    case pspstudio::usbmark::ParseStatus::ok:
      break;
  }

  const auto& options = result.options;
  std::cout << "usbmark " << pspstudio::kVersion << " (" << pspstudio::kTarget << ")\n\n";
  std::cout << "  device     " << options.device << '\n';
  std::cout << "  port       " << options.port << '\n';
  std::cout << "  direction  " << pspstudio::usbmark::to_string(options.direction) << '\n';
  std::cout << "  block      " << format_bytes(options.block_bytes) << " ("
            << options.block_bytes << " bytes)\n";
  std::cout << "  duration   " << format_duration(options.duration) << '\n';
  std::cout << "  warmup     " << format_duration(options.warmup) << '\n';
  std::cout << "  total      "
            << (options.total_bytes == 0 ? "<duration-bound>"
                                         : format_bytes(options.total_bytes))
            << '\n';
  std::cout << "  repeats    " << options.repeats << '\n';
  std::cout << "  host root  "
            << (options.host_root.empty() ? "<unset>" : options.host_root + "/usbmark")
            << '\n';
  std::cout << "  reset      " << (options.allow_reset ? "allowed" : "attach only") << '\n';
  std::cout << "  output     " << (options.output.empty() ? "<stdout>" : options.output)
            << '\n';
  std::cout << "\nSkeleton build: the plan above is validated, no transfer is issued.\n";
  return 0;
}
