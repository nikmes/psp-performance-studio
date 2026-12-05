#include <doctest/doctest.h>

#include <filesystem>
#include <string>

#include "pspstudio/transport/live_session.hpp"

using pspstudio::transport::LiveSession;

namespace {
namespace fs = std::filesystem;

struct TempDir {
  fs::path path;
  TempDir() {
    path = fs::temp_directory_path() / ("pspstudio-live-" + std::to_string(::getpid()));
    std::error_code ec;
    fs::remove_all(path, ec);
    fs::create_directories(path, ec);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};
}  // namespace

TEST_CASE("a session is live at start, stale without frames, stopped after stop") {
  TempDir dir;
  LiveSession session;
  std::string error;
  REQUIRE(session.start(dir.path.string(), (dir.path / "live.psptrace").string(), error));

  auto status = session.poll(1000);
  CHECK(status.state == LiveSession::State::live);
  CHECK(status.frames == 0);

  status = session.poll(1000 + 1001);
  CHECK(status.state == LiveSession::State::stale);
  CHECK(status.age_ms >= 1000);

  REQUIRE(session.stop(error));
  status = session.poll(5000);
  CHECK(status.state == LiveSession::State::stopped);
}

TEST_CASE("a missing watch directory is an error, not a live state") {
  LiveSession session;
  std::string error;
  CHECK_FALSE(session.start("/nonexistent/pspstudio/watch", "/tmp/x.psptrace", error));
  CHECK(error.find("does not exist") != std::string::npos);
}
