#pragma once

#include <cstdint>
#include <string>

#include "pspstudio/plugin/plugin.h"

namespace pspstudio::plugin {

enum class LoadStatus {
  ok,
  open_failed,
  missing_abi_symbol,
  missing_run_symbol,
  abi_mismatch,
};

struct LoadReport {
  LoadStatus status = LoadStatus::ok;
  std::string error;

  explicit operator bool() const { return status == LoadStatus::ok; }
};

/// A loaded plugin. Destruction unloads the shared library.
class Plugin {
 public:
  Plugin() = default;
  ~Plugin();

  Plugin(const Plugin&) = delete;
  Plugin& operator=(const Plugin&) = delete;
  Plugin(Plugin&& other) noexcept;
  Plugin& operator=(Plugin&& other) noexcept;

  /// Opens the shared library and checks the ABI before accepting it. A
  /// plugin with a mismatching ABI or a missing `psp_plugin_run` is closed
  /// again and never executed.
  LoadReport open(const std::string& path);

  bool is_open() const { return handle_ != nullptr; }

  struct RunOutcome {
    std::int32_t status = PSP_PLUGIN_ERR_CONTEXT;
    std::string message;
  };

  /// Calls the plugin with a context carrying `input_path` and
  /// `output_dir`. Returns false when no plugin is loaded or the plugin
  /// reports a negative status.
  bool run(const std::string& input_path, const std::string& output_dir, RunOutcome& outcome);

  void close();

 private:
  void* handle_ = nullptr;
  std::uint32_t (*abi_version_)() = nullptr;
  std::int32_t (*run_)(const psp_plugin_context*, psp_plugin_result*) = nullptr;
};

const char* to_string(LoadStatus status);

}  // namespace pspstudio::plugin
