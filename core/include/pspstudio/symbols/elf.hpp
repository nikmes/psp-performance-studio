#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace pspstudio::symbols {

struct Symbol {
  std::string name;
  std::uint32_t value = 0;
  std::uint32_t size = 0;
  std::uint16_t section = 0;
};

/// Function and object symbols from an ELF32 little-endian file.
///
/// The PSP builds ELF32; a PRX has no symbol table of its own, so the ELF that
/// produced it is the source of names. Addresses are module-relative offsets in
/// the ELF and absolute at runtime, which is why `resolve` takes a base.
class ElfSymbols {
 public:
  static std::optional<ElfSymbols> parse(std::span<const std::byte> data, std::string& error);

  const std::vector<Symbol>& symbols() const { return symbols_; }

  /// Size of the first executable PROGBITS section, which is `.text` in a PSP
  /// PRX. Zero when no such section exists.
  std::uint32_t text_size() const { return text_size_; }

  /// File size of the first executable PT_LOAD segment. This is what the
  /// loader maps as text and what `modinfo` reports, so it — not `.text` — is
  /// the number to compare with a live module.
  std::uint32_t text_segment_size() const { return text_segment_size_; }

  /// Name for `address`, given the module's load base. Returns "unknown" when
  /// no symbol covers the address — an explicit bucket, never a guess.
  std::string resolve(std::uint32_t module_base, std::uint32_t address) const;

  static constexpr std::string_view kUnknown = "unknown";

 private:
  std::vector<Symbol> symbols_;
  std::uint32_t text_size_ = 0;
  std::uint32_t text_segment_size_ = 0;
};

}  // namespace pspstudio::symbols
