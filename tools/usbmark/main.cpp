#include <sys/utsname.h>

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "options.hpp"
#include "pspstudio/version.hpp"
#include "result.hpp"
#include "runner.hpp"

namespace {

constexpr int kExitUsage = 2;
constexpr int kExitFailed = 1;

void print_help() {
  std::cout << R"(usbmark — measure the PSPLink/USBHostFS link

Usage:
  usbmark --device <label> [--port <n>] [--direction read|write|duplex]
          [--block 1K|4K|16K|64K|1M] [--duration 30s] [--warmup 1s]
          [--total 4M] [--repeats 3] [--host-root <dir>] [--probe <prx>]
          [--pspsh <path>] [--timeout 30] [--verify] [--output <path.json>]
          [--allow-reset]

Without --probe the plan is validated and echoed; with it the point runs.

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
  --probe        Path to the built usbmark.prx. Supplying it starts a run.
  --pspsh        pspsh executable to use. Default 'pspsh' from PATH.
  --timeout      Seconds to wait for the probe result. Default 30.
  --verify       Verify the payload per byte. Costs more than the transfer.
  --output       JSON result path. Without it the document goes to stdout.
  --allow-reset  Reset the console between repeats. Off by default.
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

std::string utc_now() {
  const std::time_t now = std::time(nullptr);
  std::tm utc{};
  gmtime_r(&now, &utc);
  char buffer[32];
  std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);
  return buffer;
}

std::string host_description() {
  struct utsname info {};
  if (uname(&info) != 0) {
    return "unknown";
  }
  return std::string(info.sysname) + " " + info.release;
}

void print_plan(const pspstudio::usbmark::Options& options) {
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
  std::cout << "\nPlan only: pass --probe <usbmark.prx> to issue the run.\n";
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string_view> args;
  args.reserve(static_cast<std::size_t>(argc > 0 ? argc - 1 : 0));
  for (int i = 1; i < argc; ++i) {
    args.emplace_back(argv[i]);
  }

  const auto parsed = pspstudio::usbmark::parse(args);
  switch (parsed.status) {
    case pspstudio::usbmark::ParseStatus::help:
      print_help();
      return 0;
    case pspstudio::usbmark::ParseStatus::error:
      std::cerr << "usbmark: " << parsed.error << "\n\n";
      print_help();
      return kExitUsage;
    case pspstudio::usbmark::ParseStatus::ok:
      break;
  }

  const auto& options = parsed.options;
  if (options.probe.empty()) {
    print_plan(options);
    return 0;
  }

  std::string error;
  if (!pspstudio::usbmark::prepare_host_dir(options, error)) {
    std::cerr << "usbmark: " << error << '\n';
    return kExitFailed;
  }

  std::vector<pspstudio::usbmark::RunResult> runs;
  runs.reserve(options.repeats);
  for (int index = 1; index <= static_cast<int>(options.repeats); ++index) {
    if (!pspstudio::usbmark::wait_ready(options, 20)) {
      std::cerr << "  console on port " << options.port << " is not answering\n";
      runs.push_back(pspstudio::usbmark::RunResult{});
      runs.back().index = index;
      runs.back().fail_reason = "console_not_ready";
      continue;
    }
    auto run = pspstudio::usbmark::run_once(options, options.host_root, index);
    if (!run.ok && run.fail_reason == "no_result") {
      /* A launch can be swallowed while the shell settles. One retry after the
       * console answers again separates that from a real failure. */
      pspstudio::usbmark::wait_ready(options, 20);
      run = pspstudio::usbmark::run_once(options, options.host_root, index);
    }
    runs.push_back(run);
    if (run.ok) {
      std::cerr << "  run " << index << "/" << options.repeats << ": "
                << run.mib_per_s << " MiB/s  p50 " << run.p50_us << " us\n";
    } else {
      std::cerr << "  run " << index << "/" << options.repeats << ": failed ("
                << run.fail_reason << ")\n";
    }
    if (options.allow_reset && index < static_cast<int>(options.repeats)) {
      const std::string command = options.pspsh + " -p " + std::to_string(options.port) +
                                  " -e reset >/dev/null 2>&1";
      if (std::system(command.c_str()) != 0) {
        std::cerr << "  warning: reset failed between runs\n";
      }
    }
  }

  pspstudio::usbmark::Environment environment;
  environment.host_os = host_description();
  environment.bridge_root = options.host_root;
  environment.probe_sha256 = pspstudio::usbmark::probe_hash(options.probe);
  environment.started_utc = utc_now();

  const auto summary = pspstudio::usbmark::summarize(runs);
  const std::string json =
      pspstudio::usbmark::to_json(options, runs, summary, environment);

  if (options.output.empty()) {
    std::cout << json;
  } else {
    std::ofstream out(options.output, std::ios::binary | std::ios::trunc);
    if (!out) {
      std::cerr << "usbmark: cannot write " << options.output << '\n';
      return kExitFailed;
    }
    out << json;
  }

  std::cerr << "  median " << summary.median_mib_s << " MiB/s, spread "
            << summary.spread_pct << "%, " << summary.usable_runs << "/" << runs.size()
            << " usable, " << (summary.publishable ? "publishable" : "not publishable")
            << '\n';

  return summary.usable_runs > 0 ? 0 : kExitFailed;
}
