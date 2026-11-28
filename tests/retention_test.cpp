#include <doctest/doctest.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

#include "pspstudio/trace/retention.hpp"

namespace {

namespace fs = std::filesystem;
using pspstudio::trace::RetentionPolicy;

fs::path fresh_dir(const std::string& name) {
  const auto dir = fs::temp_directory_path() / ("pspstudio-retain-" + name);
  std::error_code ec;
  fs::remove_all(dir, ec);
  fs::create_directories(dir, ec);
  return dir;
}

void make_trace(const fs::path& dir, const std::string& name, std::size_t bytes,
                std::chrono::seconds age = std::chrono::seconds{0}) {
  const auto path = dir / name;
  {
    std::ofstream out(path, std::ios::binary);
    out << std::string(bytes, 'x');
  }
  if (age.count() > 0) {
    fs::last_write_time(path, fs::file_time_type::clock::now() - age);
  }
}

}  // namespace

TEST_CASE("retention deletes the oldest traces until the size fits") {
  const auto dir = fresh_dir("size");
  make_trace(dir, "old.psptrace", 1000, std::chrono::seconds{300});
  make_trace(dir, "middle.psptrace", 1000, std::chrono::seconds{200});
  make_trace(dir, "new.psptrace", 1000, std::chrono::seconds{100});

  RetentionPolicy policy;
  policy.max_bytes = 2500;
  const auto outcome = pspstudio::trace::apply_retention(dir.string(), policy);
  REQUIRE(outcome.ok);
  CHECK(outcome.deleted == 1);
  CHECK(outcome.freed_bytes == 1000);
  CHECK_FALSE(fs::exists(dir / "old.psptrace"));
  CHECK(fs::exists(dir / "middle.psptrace"));
  CHECK(fs::exists(dir / "new.psptrace"));
}

TEST_CASE("a pinned trace outlives the window and the next oldest goes instead") {
  const auto dir = fresh_dir("pin");
  make_trace(dir, "old.psptrace", 1000, std::chrono::seconds{300});
  make_trace(dir, "middle.psptrace", 1000, std::chrono::seconds{200});
  make_trace(dir, "new.psptrace", 1000, std::chrono::seconds{100});

  std::string error;
  REQUIRE(pspstudio::trace::set_pinned((dir / "old.psptrace").string(), true, error));

  RetentionPolicy policy;
  policy.max_bytes = 2500;
  const auto outcome = pspstudio::trace::apply_retention(dir.string(), policy);
  REQUIRE(outcome.ok);
  CHECK(fs::exists(dir / "old.psptrace"));
  CHECK_FALSE(fs::exists(dir / "middle.psptrace"));

  REQUIRE(pspstudio::trace::set_pinned((dir / "old.psptrace").string(), false, error));
  CHECK_FALSE(fs::exists(dir / "old.psptrace.pin"));
}

TEST_CASE("an age policy deletes only what is older than the window") {
  const auto dir = fresh_dir("age");
  make_trace(dir, "old.psptrace", 100, std::chrono::seconds{7200});
  make_trace(dir, "new.psptrace", 100, std::chrono::seconds{60});

  RetentionPolicy policy;
  policy.max_age = std::chrono::seconds{3600};
  const auto outcome = pspstudio::trace::apply_retention(dir.string(), policy);
  REQUIRE(outcome.ok);
  CHECK(outcome.deleted == 1);
  CHECK_FALSE(fs::exists(dir / "old.psptrace"));
  CHECK(fs::exists(dir / "new.psptrace"));
}

TEST_CASE("partials are never deleted, however old or large") {
  const auto dir = fresh_dir("partial");
  make_trace(dir, "live.psptrace.partial", 5000, std::chrono::seconds{86400});

  RetentionPolicy policy;
  policy.max_bytes = 1;
  policy.max_age = std::chrono::seconds{1};
  const auto outcome = pspstudio::trace::apply_retention(dir.string(), policy);
  REQUIRE(outcome.ok);
  CHECK(outcome.deleted == 0);
  CHECK(fs::exists(dir / "live.psptrace.partial"));
}

TEST_CASE("a policy with no limits deletes nothing") {
  const auto dir = fresh_dir("unlimited");
  make_trace(dir, "a.psptrace", 1000, std::chrono::seconds{86400});
  const auto outcome = pspstudio::trace::apply_retention(dir.string(), RetentionPolicy{});
  REQUIRE(outcome.ok);
  CHECK(outcome.deleted == 0);
  CHECK(fs::exists(dir / "a.psptrace"));
}

TEST_CASE("size and duration parsing reject what it cannot honour") {
  using pspstudio::trace::parse_duration;
  using pspstudio::trace::parse_size;
  CHECK(parse_size("4096") == 4096u);
  CHECK(parse_size("64K") == 65536u);
  CHECK(parse_size("1M") == 1048576u);
  CHECK(parse_size("2G") == 2147483648u);
  CHECK_FALSE(parse_size("K"));
  CHECK_FALSE(parse_size("12Q"));

  CHECK(parse_duration("30s")->count() == 30);
  CHECK(parse_duration("10m")->count() == 600);
  CHECK(parse_duration("2h")->count() == 7200);
  CHECK_FALSE(parse_duration("500ms"));  // would silently disable the policy
  CHECK_FALSE(parse_duration("30"));
}
