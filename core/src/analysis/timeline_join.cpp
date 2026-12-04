#include "pspstudio/analysis/timeline_join.hpp"

#include <map>

#include "pspstudio/trace/trace.hpp"

namespace pspstudio::analysis {
namespace {

std::uint32_t read_u32(const std::vector<std::byte>& payload, std::size_t at) {
  std::uint32_t value = 0;
  for (int i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(payload[at + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

}  // namespace

bool join_timeline(const std::string& path, JoinedTimeline& out, std::string& error) {
  auto reader = trace::Reader::open(path, error);
  if (reader == nullptr) {
    return false;
  }

  std::map<std::uint32_t, JoinedWindow> windows;
  struct ListFacts {
    std::uint32_t words = 0;
    std::uint32_t commands = 0;
    std::uint32_t draws = 0;
  };
  std::map<std::uint32_t, ListFacts> lists;

  for (std::size_t i = 0; i < reader->chunks().size(); ++i) {
    std::vector<trace::Record> records;
    if (!reader->read_chunk(i, records, error)) {
      continue;
    }
    for (const auto& record : records) {
      if (record.type != trace::RecordType::event || record.payload.size() < 1) {
        continue;
      }
      const auto kind = static_cast<std::uint8_t>(record.payload[0]);
      if (kind == 3 && record.payload.size() == 21) {
        auto& window = windows[read_u32(record.payload, 1)];
        window.index = read_u32(record.payload, 1);
        window.elapsed_us = read_u32(record.payload, 5);
        window.draws = read_u32(record.payload, 9);
      } else if (kind == 5 && record.payload.size() == 13) {
        auto& window = windows[read_u32(record.payload, 1)];
        window.index = read_u32(record.payload, 1);
        window.build_us = read_u32(record.payload, 5);
        window.wait_us = read_u32(record.payload, 9);
        window.has_split = true;
      } else if (kind == 4 && record.payload.size() == 17) {
        ListFacts facts;
        facts.words = read_u32(record.payload, 5);
        facts.commands = read_u32(record.payload, 9);
        facts.draws = read_u32(record.payload, 13);
        lists[read_u32(record.payload, 1)] = facts;
      } else if (kind == 3 || kind == 5 || kind == 4) {
        ++out.malformed;
      }
    }
  }

  std::vector<trace::TimelineWindow> for_classification;
  for (const auto& [index, window] : windows) {
    static_cast<void>(index);
    trace::TimelineWindow entry;
    entry.index = window.index;
    entry.elapsed_us = window.elapsed_us;
    entry.build_us = window.build_us;
    entry.wait_us = window.wait_us;
    entry.draws = window.draws;
    entry.has_split = window.has_split;
    for_classification.push_back(entry);
  }
  const auto classes = trace::classify(for_classification);

  out.windows.clear();
  out.windows.reserve(windows.size());
  std::size_t at = 0;
  for (const auto& [index, window] : windows) {
    static_cast<void>(index);
    JoinedWindow joined = window;
    joined.cls = classes[at++];
    const auto list = lists.find(joined.index);
    if (list != lists.end()) {
      joined.has_list = true;
      joined.list_words = list->second.words;
      joined.list_commands = list->second.commands;
      joined.list_draws = list->second.draws;
    }
    out.windows.push_back(joined);
  }
  for (const auto& [index, facts] : lists) {
    static_cast<void>(facts);
    if (windows.find(index) == windows.end()) {
      ++out.orphans;
    }
  }
  return true;
}

}  // namespace pspstudio::analysis
