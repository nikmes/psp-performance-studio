#include "pspstudio/ge/list_file.hpp"

#include <cstring>

namespace pspstudio::ge {
namespace {

std::uint32_t read_u32(std::span<const std::byte> bytes, std::size_t at) {
  std::uint32_t value = 0;
  for (int i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(bytes[at + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

}  // namespace

bool parse_lists(std::span<const std::byte> bytes, ListFile& out, std::string& error) {
  constexpr char kMagic[8] = {'P', 'S', 'P', 'G', 'E', '1', '\0', '\0'};
  if (bytes.size() < 12 || std::memcmp(bytes.data(), kMagic, 8) != 0) {
    error = "not a PSPGE1 list file";
    return false;
  }
  const std::uint32_t count = read_u32(bytes, 8);
  std::size_t at = 12;
  for (std::uint32_t i = 0; i < count; ++i) {
    if (at + 12 > bytes.size()) {
      ++out.malformed;
      break;
    }
    CaptureList list;
    list.index = read_u32(bytes, at);
    list.elapsed_us = read_u32(bytes, at + 4);
    const std::uint32_t size = read_u32(bytes, at + 8);
    at += 12;
    if (size == 0 || size % 4 != 0 || at + size > bytes.size()) {
      ++out.malformed;
      break;
    }
    const std::size_t words = size / 4;
    list.words.resize(words);
    for (std::size_t w = 0; w < words; ++w) {
      list.words[w] = read_u32(bytes, at + w * 4);
    }
    at += size;
    out.lists.push_back(std::move(list));
  }
  if (out.lists.empty() && out.malformed == 0) {
    error = "no lists in file";
    return false;
  }
  return true;
}

Histogram walk(const std::vector<std::uint32_t>& words) {
  Histogram histogram;
  for (const auto word : words) {
    ++histogram.counts[static_cast<std::uint8_t>(word >> 24)];
    ++histogram.commands;
  }
  return histogram;
}

}  // namespace pspstudio::ge
