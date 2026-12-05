#include "pspstudio/plugin/host.hpp"

#include <cstring>
#include <string>
#include <utility>

#if !defined(_WIN32)
#include <dlfcn.h>
#endif

namespace pspstudio::plugin {

const char* to_string(LoadStatus status) {
  switch (status) {
    case LoadStatus::ok:
      return "ok";
    case LoadStatus::open_failed:
      return "open_failed";
    case LoadStatus::missing_abi_symbol:
      return "missing_abi_symbol";
    case LoadStatus::missing_run_symbol:
      return "missing_run_symbol";
    case LoadStatus::abi_mismatch:
      return "abi_mismatch";
  }
  return "unknown";
}

Plugin::~Plugin() { close(); }

Plugin::Plugin(Plugin&& other) noexcept
    : handle_(std::exchange(other.handle_, nullptr)),
      abi_version_(std::exchange(other.abi_version_, nullptr)),
      run_(std::exchange(other.run_, nullptr)) {}

Plugin& Plugin::operator=(Plugin&& other) noexcept {
  if (this != &other) {
    close();
    handle_ = std::exchange(other.handle_, nullptr);
    abi_version_ = std::exchange(other.abi_version_, nullptr);
    run_ = std::exchange(other.run_, nullptr);
  }
  return *this;
}

void Plugin::close() {
#if !defined(_WIN32)
  if (handle_ != nullptr) {
    ::dlclose(handle_);
  }
#endif
  handle_ = nullptr;
  abi_version_ = nullptr;
  run_ = nullptr;
}

LoadReport Plugin::open(const std::string& path) {
  close();
  LoadReport report;

#if defined(_WIN32)
  report.status = LoadStatus::open_failed;
  report.error = "plugin loading is not implemented on Windows yet";
  return report;
#else
  ::dlerror();
  void* handle = ::dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (handle == nullptr) {
    const char* why = ::dlerror();
    report.status = LoadStatus::open_failed;
    report.error = "cannot open plugin '" + path + "': " + (why == nullptr ? "unknown error" : why);
    return report;
  }

  auto* abi = reinterpret_cast<std::uint32_t (*)()>(::dlsym(handle, "psp_plugin_abi_version"));
  if (abi == nullptr) {
    ::dlclose(handle);
    report.status = LoadStatus::missing_abi_symbol;
    report.error = "plugin '" + path + "' does not export psp_plugin_abi_version";
    return report;
  }

  const std::uint32_t version = abi();
  if (version != PSP_PLUGIN_ABI_VERSION) {
    ::dlclose(handle);
    report.status = LoadStatus::abi_mismatch;
    report.error = "plugin '" + path + "' reports ABI " + std::to_string(version) +
                   ", host requires " + std::to_string(PSP_PLUGIN_ABI_VERSION);
    return report;
  }

  auto* run = reinterpret_cast<std::int32_t (*)(const psp_plugin_context*, psp_plugin_result*)>(
      ::dlsym(handle, "psp_plugin_run"));
  if (run == nullptr) {
    ::dlclose(handle);
    report.status = LoadStatus::missing_run_symbol;
    report.error = "plugin '" + path + "' does not export psp_plugin_run";
    return report;
  }

  handle_ = handle;
  abi_version_ = abi;
  run_ = run;
  return report;
#endif
}

bool Plugin::run(const std::string& input_path, const std::string& output_dir,
                 RunOutcome& outcome) {
  outcome = RunOutcome{};
  if (run_ == nullptr) {
    outcome.message = "no plugin loaded";
    return false;
  }

  psp_plugin_context context{};
  context.size = sizeof(context);
  context.version = PSP_PLUGIN_ABI_VERSION;
  context.input_path = input_path.c_str();
  context.output_dir = output_dir.c_str();

  psp_plugin_result result{};
  result.size = sizeof(result);
  result.version = PSP_PLUGIN_ABI_VERSION;

  run_(&context, &result);

  outcome.status = result.status;
  outcome.message.assign(result.message,
                        ::strnlen(result.message, sizeof(result.message)));
  return result.status == PSP_PLUGIN_OK;
}

}  // namespace pspstudio::plugin
