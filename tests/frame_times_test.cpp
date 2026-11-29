#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "pspstudio/trace/frame_times.hpp"

using pspstudio::trace::FrameTimes;
using pspstudio::trace::percentile;

TEST_CASE("frame times parse one iteration per line") {
  std::string error;
  const auto table = pspstudio::trace::parse_frame_times(
      "# gu-scene iterations=2 instrumented=1\n"
      "0 31 10 30 1\n"
      "\n"
      "1 29 10 30 1\n",
      error);

  REQUIRE(table.has_value());
  CHECK(table->malformed == 0);
  REQUIRE(table->frames.size() == 2);
  CHECK(table->frames[0].index == 0);
  CHECK(table->frames[0].elapsed_us == 31);
  CHECK(table->frames[0].draws == 10);
  CHECK(table->frames[0].vertices == 30);
  CHECK(table->frames[0].teximages == 1);
  CHECK(table->frames[1].elapsed_us == 29);
}

TEST_CASE("frame times keep uninstrumented counters explicit") {
  std::string error;
  const auto table = pspstudio::trace::parse_frame_times(
      "0 30 4294967295 4294967295 4294967295\n", error);

  REQUIRE(table.has_value());
  REQUIRE(table->frames.size() == 1);
  CHECK(pspstudio::trace::is_uninstrumented(table->frames[0].draws));
  CHECK_FALSE(pspstudio::trace::is_uninstrumented(table->frames[0].elapsed_us));
}

TEST_CASE("frame times count malformed lines and fail only without records") {
  std::string error;
  const auto table = pspstudio::trace::parse_frame_times(
      "0 31 10 30 1\n"
      "1 29 10 30\n"
      "2 -5 10 30 1\n"
      "three 30 10 30 1\n",
      error);
  REQUIRE(table.has_value());
  CHECK(table->frames.size() == 1);
  CHECK(table->malformed == 3);

  const auto empty = pspstudio::trace::parse_frame_times("# only comments\n\n", error);
  CHECK_FALSE(empty.has_value());
  CHECK(error.find("no frame records") != std::string::npos);
}

TEST_CASE("percentile uses nearest rank") {
  const std::vector<std::uint32_t> values = {10, 20, 30, 40};
  CHECK(percentile(values, 50) == 20);
  CHECK(percentile(values, 99) == 40);
  CHECK(percentile(values, 1) == 10);
  CHECK(percentile({}, 50) == 0);
  CHECK(percentile({7}, 99) == 7);
}
