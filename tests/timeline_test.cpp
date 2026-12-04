#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "pspstudio/trace/timeline.hpp"

using pspstudio::trace::classify;
using pspstudio::trace::class_name;
using pspstudio::trace::TimelineWindow;
using pspstudio::trace::WindowClass;

namespace {

TimelineWindow window(std::uint32_t index, std::uint32_t build, std::uint32_t wait,
                      std::uint32_t draws = 10) {
  TimelineWindow w;
  w.index = index;
  w.elapsed_us = build + wait;
  w.build_us = build;
  w.wait_us = wait;
  w.draws = draws;
  w.has_split = true;
  return w;
}

std::size_t count(const std::vector<WindowClass>& classes, WindowClass value) {
  std::size_t total = 0;
  for (const auto each : classes) {
    if (each == value) {
      ++total;
    }
  }
  return total;
}

}  // namespace

TEST_CASE("a busy trace with spread classifies as cpu and never stalls") {
  std::vector<TimelineWindow> windows;
  for (std::uint32_t i = 0; i < 180; ++i) {
    windows.push_back(window(i, 35, 5));
  }
  for (std::uint32_t i = 180; i < 200; ++i) {
    windows.push_back(window(i, 90, 6));
  }

  const auto classes = classify(windows);
  REQUIRE(classes.size() == 200);
  CHECK(count(classes, WindowClass::stall) == 0);
  CHECK(count(classes, WindowClass::cpu) == 200);
}

TEST_CASE("a mixed trace finds exactly the planted stalls") {
  std::vector<TimelineWindow> windows;
  for (std::uint32_t i = 0; i < 200; ++i) {
    const bool planted = i % 10 == 0;
    windows.push_back(window(i, planted ? 5000u : 35u, 5));
  }

  const auto classes = classify(windows);
  CHECK(count(classes, WindowClass::stall) == 20);
  CHECK(count(classes, WindowClass::cpu) + count(classes, WindowClass::ge_wait) == 180);
}

TEST_CASE("a uniformly slow trace is not called cpu-bound") {
  std::vector<TimelineWindow> windows;
  for (std::uint32_t i = 0; i < 200; ++i) {
    windows.push_back(window(i, 5000 + (i % 3), 4));
  }

  const auto classes = classify(windows);
  CHECK(count(classes, WindowClass::uniform) == 200);
  CHECK(count(classes, WindowClass::cpu) == 0);
}

TEST_CASE("a trace without a split says so instead of assuming zero work") {
  std::vector<TimelineWindow> windows(50);
  for (auto& w : windows) {
    w.has_split = false;
  }
  const auto classes = classify(windows);
  CHECK(count(classes, WindowClass::no_split) == 50);
}

TEST_CASE("fewer than ten windows in a group cannot be judged") {
  std::vector<TimelineWindow> windows;
  const std::uint32_t builds[5] = {30, 60, 90, 120, 200};
  for (std::uint32_t i = 0; i < 5; ++i) {
    windows.push_back(window(i, builds[i], 3));
  }
  const auto classes = classify(windows);
  CHECK(count(classes, WindowClass::unclassified) == 5);
}

TEST_CASE("waiting longer than building is a ge-wait, not a stall") {
  std::vector<TimelineWindow> windows;
  for (std::uint32_t i = 0; i < 20; ++i) {
    const std::uint32_t build = 30 + i * 5;  // 30..125, enough spread
    windows.push_back(window(i, build, build + 10));
  }
  const auto classes = classify(windows);
  CHECK(count(classes, WindowClass::ge_wait) == 20);
  CHECK(count(classes, WindowClass::stall) == 0);
}

TEST_CASE("class names are stable strings") {
  CHECK(std::string(class_name(WindowClass::stall)) == "stall");
  CHECK(std::string(class_name(WindowClass::ge_wait)) == "ge-wait");
  CHECK(std::string(class_name(WindowClass::no_split)) == "no split");
}
