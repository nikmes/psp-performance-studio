#include <doctest/doctest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "pspstudio/ui/screen_source.hpp"

namespace {

namespace fs = std::filesystem;

fs::path make_scratch(const std::string& name) {
  const fs::path dir = fs::temp_directory_path() / ("pspstudio-screen-" + name);
  fs::remove_all(dir);
  fs::create_directories(dir);
  return dir;
}

void write_text(const fs::path& path, const std::string& text) {
  std::ofstream out(path, std::ios::binary);
  out.write(text.data(), static_cast<std::streamsize>(text.size()));
}

}  // namespace

TEST_CASE("recorded screen source parses meta and reads frames") {
  const fs::path dir = make_scratch("ok");
  write_text(dir / "meta.txt", "width=2\nheight=1\nfps=30\nframes=2\n");
  write_text(dir / "frame-0000.raw", std::string("\x00\xF8\x1F\x00", 4));
  write_text(dir / "frame-0001.raw", std::string("\x00\x00\x00\x00", 4));

  pspstudio::ui::RecordedScreenSource source;
  std::string error;
  REQUIRE(source.open(dir.string(), error));
  CHECK(error.empty());
  CHECK(source.meta().width == 2);
  CHECK(source.meta().height == 1);
  CHECK(source.meta().fps == doctest::Approx(30.0));
  CHECK(source.frame_count() == 2);

  pspstudio::ui::ScreenFrame frame;
  REQUIRE(source.read_frame(0, frame, error));
  CHECK(frame.width == 2);
  CHECK(frame.height == 1);
  REQUIRE(frame.rgb565.size() == 4);
  CHECK(frame.rgb565[1] == 0xF8);

  CHECK_FALSE(source.read_frame(2, frame, error));
  CHECK(error.find("beyond") != std::string::npos);

  fs::remove_all(dir);
}

TEST_CASE("recorded screen source rejects a short frame") {
  const fs::path dir = make_scratch("short");
  write_text(dir / "meta.txt", "width=2\nheight=1\nfps=30\nframes=1\n");
  write_text(dir / "frame-0000.raw", std::string("\x00\x00", 2));

  pspstudio::ui::RecordedScreenSource source;
  std::string error;
  REQUIRE(source.open(dir.string(), error));
  pspstudio::ui::ScreenFrame frame;
  CHECK_FALSE(source.read_frame(0, frame, error));
  CHECK(error.find("expected 4 bytes") != std::string::npos);

  fs::remove_all(dir);
}

TEST_CASE("recorded screen source reports a missing meta file") {
  const fs::path dir = make_scratch("no-meta");
  pspstudio::ui::RecordedScreenSource source;
  std::string error;
  CHECK_FALSE(source.open(dir.string(), error));
  CHECK(error.find("meta.txt") != std::string::npos);

  fs::remove_all(dir);
}

TEST_CASE("recorded screen source rejects incomplete meta") {
  const fs::path dir = make_scratch("bad-meta");
  write_text(dir / "meta.txt", "width=2\n");

  pspstudio::ui::RecordedScreenSource source;
  std::string error;
  CHECK_FALSE(source.open(dir.string(), error));
  CHECK(error.find("height") != std::string::npos);

  fs::remove_all(dir);
}
