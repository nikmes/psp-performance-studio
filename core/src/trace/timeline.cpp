#include "pspstudio/trace/timeline.hpp"

#include <algorithm>
#include <map>
#include <vector>

namespace pspstudio::trace {
namespace {

std::uint32_t median_of(std::vector<std::uint32_t> values) {
  if (values.empty()) {
    return 0;
  }
  std::sort(values.begin(), values.end());
  const std::size_t mid = values.size() / 2;
  if (values.size() % 2 == 1) {
    return values[mid];
  }
  return values[mid - 1] + (values[mid] - values[mid - 1]) / 2;
}

}  // namespace

const char* class_name(WindowClass value) {
  switch (value) {
    case WindowClass::no_split:
      return "no split";
    case WindowClass::uniform:
      return "uniform";
    case WindowClass::unclassified:
      return "unclassified";
    case WindowClass::stall:
      return "stall";
    case WindowClass::ge_wait:
      return "ge-wait";
    case WindowClass::cpu:
      return "cpu";
  }
  return "unknown";
}

std::vector<WindowClass> classify(const std::vector<TimelineWindow>& windows) {
  std::vector<WindowClass> classes(windows.size(), WindowClass::no_split);

  std::map<std::uint32_t, std::vector<std::uint32_t>> by_work;
  std::vector<std::uint32_t> all_build;
  bool any_split = false;
  for (const auto& window : windows) {
    if (!window.has_split) {
      continue;
    }
    any_split = true;
    by_work[window.draws].push_back(window.build_us);
    all_build.push_back(window.build_us);
  }
  if (!any_split) {
    return classes;
  }

  const std::uint32_t global_median = median_of(all_build);
  const std::uint32_t global_max = *std::max_element(all_build.begin(), all_build.end());
  /* 1.5× with integers, avoiding floating point: max*2 <= median*3. */
  const bool uniform = static_cast<std::uint64_t>(global_max) * 2 <=
                       static_cast<std::uint64_t>(global_median) * 3;

  std::map<std::uint32_t, std::uint32_t> group_median;
  for (const auto& [work, values] : by_work) {
    group_median[work] = median_of(values);
  }

  for (std::size_t i = 0; i < windows.size(); ++i) {
    const auto& window = windows[i];
    if (!window.has_split) {
      continue;
    }
    if (uniform) {
      classes[i] = WindowClass::uniform;
      continue;
    }
    const auto group = by_work.find(window.draws);
    if (group == by_work.end() || group->second.size() < 10) {
      classes[i] = WindowClass::unclassified;
      continue;
    }
    const std::uint64_t threshold = static_cast<std::uint64_t>(group_median[window.draws]) * 5;
    if (static_cast<std::uint64_t>(window.build_us) > threshold &&
        window.wait_us < window.build_us) {
      classes[i] = WindowClass::stall;
    } else if (window.wait_us > window.build_us) {
      classes[i] = WindowClass::ge_wait;
    } else {
      classes[i] = WindowClass::cpu;
    }
  }
  return classes;
}

}  // namespace pspstudio::trace
