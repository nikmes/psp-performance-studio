#include "pspstudio/symbols/elf.hpp"

#include <algorithm>
#include <cstring>

namespace pspstudio::symbols {
namespace {

constexpr std::uint8_t kElfClass32 = 1;
constexpr std::uint8_t kLittleEndian = 1;
constexpr std::uint16_t kTypeSymtab = 2;
constexpr std::uint32_t kTypeProgbits = 1;
constexpr std::uint32_t kFlagExec = 0x4;
constexpr std::uint32_t kTypeLoad = 1;
constexpr std::uint32_t kPhdrExec = 0x1;
constexpr std::uint8_t kTypeFunc = 2;
constexpr std::uint8_t kTypeObject = 1;

std::uint16_t read_u16(std::span<const std::byte> data, std::size_t at) {
  return static_cast<std::uint16_t>(static_cast<std::uint16_t>(data[at]) |
                                    (static_cast<std::uint16_t>(data[at + 1]) << 8));
}

std::uint32_t read_u32(std::span<const std::byte> data, std::size_t at) {
  std::uint32_t value = 0;
  for (int i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(data[at + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

bool in_bounds(std::span<const std::byte> data, std::uint64_t offset, std::uint64_t size) {
  return offset <= data.size() && size <= data.size() - offset;
}

}  // namespace

std::optional<ElfSymbols> ElfSymbols::parse(std::span<const std::byte> data, std::string& error) {
  if (data.size() < 52) {
    error = "not an ELF file: too short";
    return std::nullopt;
  }
  if (!(data[0] == std::byte{0x7F} && data[1] == std::byte{'E'} && data[2] == std::byte{'L'} &&
        data[3] == std::byte{'F'})) {
    error = "not an ELF file: bad magic";
    return std::nullopt;
  }
  if (static_cast<std::uint8_t>(data[4]) != kElfClass32) {
    error = "only ELF32 is supported";
    return std::nullopt;
  }
  if (static_cast<std::uint8_t>(data[5]) != kLittleEndian) {
    error = "only little-endian ELF is supported";
    return std::nullopt;
  }

  const std::uint32_t shoff = read_u32(data, 0x20);
  const std::uint16_t shentsize = read_u16(data, 0x2E);
  const std::uint16_t shnum = read_u16(data, 0x30);
  if (shentsize < 40 || !in_bounds(data, shoff, static_cast<std::uint64_t>(shentsize) * shnum)) {
    error = "section headers out of bounds";
    return std::nullopt;
  }

  const std::uint32_t phoff = read_u32(data, 0x1C);
  const std::uint16_t phentsize = read_u16(data, 0x2A);
  const std::uint16_t phnum = read_u16(data, 0x2C);
  ElfSymbols table;
  if (phentsize >= 32 && in_bounds(data, phoff, static_cast<std::uint64_t>(phentsize) * phnum)) {
    for (std::uint16_t i = 0; i < phnum; ++i) {
      const std::size_t header = phoff + static_cast<std::size_t>(i) * phentsize;
      if (read_u32(data, header) != kTypeLoad) {
        continue;
      }
      if ((read_u32(data, header + 24) & kPhdrExec) == 0) {
        continue;
      }
      table.text_segment_size_ = read_u32(data, header + 16);
      break;
    }
  }

  for (std::uint16_t i = 0; i < shnum; ++i) {
    const std::size_t header = shoff + static_cast<std::size_t>(i) * shentsize;
    if (read_u32(data, header + 4) == kTypeProgbits && (read_u32(data, header + 8) & kFlagExec) != 0 &&
        table.text_size_ == 0) {
      table.text_size_ = read_u32(data, header + 20);
    }
    if (read_u32(data, header + 4) != kTypeSymtab) {
      continue;
    }
    const std::uint32_t offset = read_u32(data, header + 16);
    const std::uint32_t size = read_u32(data, header + 20);
    const std::uint32_t entry_size = read_u32(data, header + 36);
    const std::uint16_t link = read_u16(data, header + 24);
    if (entry_size < 16 || !in_bounds(data, offset, size) || link >= shnum) {
      error = "symbol table out of bounds";
      return std::nullopt;
    }

    const std::size_t str_header = shoff + static_cast<std::size_t>(link) * shentsize;
    const std::uint32_t str_offset = read_u32(data, str_header + 16);
    const std::uint32_t str_size = read_u32(data, str_header + 20);
    if (!in_bounds(data, str_offset, str_size)) {
      error = "string table out of bounds";
      return std::nullopt;
    }

    const std::uint32_t count = size / entry_size;
    for (std::uint32_t entry = 1; entry < count; ++entry) {  // 0 is the null symbol
      const std::size_t at = offset + static_cast<std::size_t>(entry) * entry_size;
      const std::uint32_t name_offset = read_u32(data, at);
      const std::uint8_t info = static_cast<std::uint8_t>(data[at + 12]);
      const std::uint8_t type = info & 0xF;
      if (type != kTypeFunc && type != kTypeObject) {
        continue;
      }
      if (name_offset == 0 || name_offset >= str_size) {
        continue;
      }
      const char *name = reinterpret_cast<const char *>(data.data() + str_offset + name_offset);
      const std::size_t max_len = str_size - name_offset;
      const std::size_t len = strnlen(name, max_len);
      if (len == 0 || len == max_len) {
        continue;
      }
      Symbol symbol;
      symbol.name.assign(name, len);
      symbol.value = read_u32(data, at + 4);
      symbol.size = read_u32(data, at + 8);
      symbol.section = read_u16(data, at + 14);
      table.symbols_.push_back(std::move(symbol));
    }
  }

  if (table.symbols_.empty()) {
    error = "no function or object symbols";
    return std::nullopt;
  }
  std::sort(table.symbols_.begin(), table.symbols_.end(),
            [](const Symbol &a, const Symbol &b) { return a.value < b.value; });
  return table;
}

std::string ElfSymbols::resolve(std::uint32_t module_base, std::uint32_t address) const {
  if (address < module_base) {
    return std::string(kUnknown);
  }
  const std::uint32_t offset = address - module_base;
  const Symbol *best = nullptr;
  for (const auto &symbol : symbols_) {
    if (symbol.value > offset) {
      break;
    }
    best = &symbol;
  }
  if (best == nullptr) {
    return std::string(kUnknown);
  }
  /* A symbol with a size must contain the address. A size of zero is common for
   * assembly labels; accept the nearest preceding one but never beyond the next
   * symbol, which the sorted order already guarantees. */
  if (best->size != 0 && offset >= best->value + best->size) {
    return std::string(kUnknown);
  }
  return best->name;
}

}  // namespace pspstudio::symbols
