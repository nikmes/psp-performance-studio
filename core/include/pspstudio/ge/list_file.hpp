#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace pspstudio::ge {

/// One captured display list from `gu-scene`'s `lists.bin`.
struct CaptureList {
  std::uint32_t index = 0;
  std::uint32_t elapsed_us = 0;
  std::vector<std::uint32_t> words;
};

struct ListFile {
  std::vector<CaptureList> lists;
  std::size_t malformed = 0;
};

/// Reads the `PSPGE1` container: 8-byte magic, `u32 count`, then per list
/// `u32 index`, `u32 elapsed_us`, `u32 bytes`, `bytes / 4` words. A list whose
/// size is not a multiple of four, or that overruns the file, is counted in
/// `malformed` and skipped rather than guessed at.
bool parse_lists(std::span<const std::byte> bytes, ListFile& out, std::string& error);

struct Histogram {
  /// Command count by opcode (the top byte of each word).
  std::map<std::uint8_t, std::uint32_t> counts;
  std::uint32_t commands = 0;
};

/// Every word in a GE list is one command; the low 24 bits are that command's
/// data, not a count of following words. Measured, not assumed: a scene with
/// ten draw calls per list contains 40 more words than the same scene with no
/// draws, and opcode 0x04 appears exactly ten times more.
///
/// Does not name opcodes beyond what an experiment established; callers pass
/// the draw opcode explicitly.
Histogram walk(const std::vector<std::uint32_t>& words);

}  // namespace pspstudio::ge
