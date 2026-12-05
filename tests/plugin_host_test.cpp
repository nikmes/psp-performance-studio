#include <doctest/doctest.h>

#include <filesystem>
#include <string>

#include "pspstudio/plugin/host.hpp"

namespace {

namespace fs = std::filesystem;

fs::path make_scratch(const std::string& name) {
  const fs::path dir = fs::temp_directory_path() / ("pspstudio-plugin-" + name);
  fs::remove_all(dir);
  fs::create_directories(dir);
  return dir;
}

}  // namespace

TEST_CASE("plugin host loads and runs a matching plugin") {
  pspstudio::plugin::Plugin plugin;
  const auto report = plugin.open(TEST_PLUGIN_OK);
  REQUIRE(report.status == pspstudio::plugin::LoadStatus::ok);
  CHECK(report.error.empty());
  CHECK(plugin.is_open());

  pspstudio::plugin::Plugin::RunOutcome outcome;
  CHECK(plugin.run("in.txt", "/tmp", outcome));
  CHECK(outcome.status == PSP_PLUGIN_OK);
  CHECK(outcome.message == "ok");
}

TEST_CASE("plugin host refuses a different ABI without running it") {
  const fs::path dir = make_scratch("wrong-abi");

  pspstudio::plugin::Plugin plugin;
  const auto report = plugin.open(TEST_PLUGIN_WRONG_ABI);
  CHECK(report.status == pspstudio::plugin::LoadStatus::abi_mismatch);
  CHECK(report.error.find("ABI") != std::string::npos);
  CHECK_FALSE(plugin.is_open());

  pspstudio::plugin::Plugin::RunOutcome outcome;
  CHECK_FALSE(plugin.run("in.txt", dir.string(), outcome));
  CHECK_FALSE(fs::exists(dir / "wrong-abi-ran.txt"));

  fs::remove_all(dir);
}

TEST_CASE("plugin host names a missing psp_plugin_run symbol") {
  pspstudio::plugin::Plugin plugin;
  const auto report = plugin.open(TEST_PLUGIN_MISSING_RUN);
  CHECK(report.status == pspstudio::plugin::LoadStatus::missing_run_symbol);
  CHECK(report.error.find("psp_plugin_run") != std::string::npos);
  CHECK_FALSE(plugin.is_open());
}

TEST_CASE("plugin host reports a library that cannot be opened") {
  pspstudio::plugin::Plugin plugin;
  const auto report = plugin.open("/nonexistent/pspstudio-no-such-plugin.so");
  CHECK(report.status == pspstudio::plugin::LoadStatus::open_failed);
  CHECK_FALSE(report.error.empty());
}
