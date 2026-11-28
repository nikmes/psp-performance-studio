#pragma once

#include <string>

#include "options.hpp"
#include "result.hpp"

namespace pspstudio::usbmark {

/// Creates `<host_root>/usbmark`, copies the probe there, and writes the
/// pattern file for a read run. Returns false with `error` set on failure.
bool prepare_host_dir(const Options& options, std::string& error);

/// True when the console answers a trivial command. PSPLink can swallow a
/// command while its shell is settling, and a swallowed launch looks exactly
/// like a hang.
bool wait_ready(const Options& options, int tries);

/// Executes one point through pspsh and reads the probe's result.
RunResult run_once(const Options& options, const std::string& host_dir, int index);

/// SHA-256 of the probe file, or an empty string if it cannot be read.
std::string probe_hash(const std::string& probe_path);

}  // namespace pspstudio::usbmark
