#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "pspstudio/symbols/elf.hpp"

namespace {

using pspstudio::symbols::ElfSymbols;

void put16(std::vector<std::byte>& data, std::size_t at, std::uint16_t value) {
  data[at] = static_cast<std::byte>(value & 0xFF);
  data[at + 1] = static_cast<std::byte>((value >> 8) & 0xFF);
}

void put32(std::vector<std::byte>& data, std::size_t at, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    data[at + static_cast<std::size_t>(i)] = static_cast<std::byte>((value >> (8 * i)) & 0xFF);
  }
}

/// A minimal ELF32 with one function (0x100, size 0x20) and one zero-sized
/// object (0x200), which is the shape a real PSP ELF has for assembly labels.
std::vector<std::byte> make_elf() {
  const std::size_t phoff = 52;
  const std::size_t shoff = phoff + 32;
  const std::size_t shentsize = 40;
  const std::size_t shnum = 4;
  const std::size_t symtab_off = shoff + shentsize * shnum;
  const std::size_t symtab_size = 3 * 16;
  const std::size_t strtab_off = symtab_off + symtab_size;
  std::string names(1, '\0');
  names += "known_func";
  names.push_back('\0');
  names += "data_object";
  names.push_back('\0');
  const std::size_t total = strtab_off + names.size();

  std::vector<std::byte> data(total, std::byte{0});
  data[0] = std::byte{0x7F};
  data[1] = std::byte{'E'};
  data[2] = std::byte{'L'};
  data[3] = std::byte{'F'};
  data[4] = std::byte{1};  // 32-bit
  data[5] = std::byte{1};  // little-endian
  data[6] = std::byte{1};
  put16(data, 16, 2);   // ET_EXEC
  put16(data, 18, 8);   // EM_MIPS
  put32(data, 20, 1);
  put32(data, 28, static_cast<std::uint32_t>(phoff));
  put32(data, 32, static_cast<std::uint32_t>(shoff));
  put16(data, 42, 32);  // e_phentsize
  put16(data, 44, 1);   // e_phnum
  put16(data, 40, 52);  // e_ehsize
  put16(data, 46, shentsize);
  put16(data, 48, static_cast<std::uint16_t>(shnum));
  put16(data, 50, 0);   // e_shstrndx (unused here)

  // Program header 0: an executable PT_LOAD, as a PRX has
  put32(data, phoff, 1);           // PT_LOAD
  put32(data, phoff + 8, 0x0);     // vaddr
  put32(data, phoff + 16, 0x1c1e0);  // filesz
  put32(data, phoff + 20, 0x1c1e0);  // memsz
  put32(data, phoff + 24, 0x5);    // R | X

  // Section 1: .symtab
  put32(data, shoff + shentsize + 4, 2);
  put32(data, shoff + shentsize + 16, static_cast<std::uint32_t>(symtab_off));
  put32(data, shoff + shentsize + 20, static_cast<std::uint32_t>(symtab_size));
  put32(data, shoff + shentsize + 24, 2);  // link to strtab
  put32(data, shoff + shentsize + 36, 16);

  // Section 2: .strtab
  put32(data, shoff + shentsize * 2 + 4, 3);
  put32(data, shoff + shentsize * 2 + 16, static_cast<std::uint32_t>(strtab_off));
  put32(data, shoff + shentsize * 2 + 20, static_cast<std::uint32_t>(names.size()));

  // Section 3: executable PROGBITS, the shape `.text` has in a PSP PRX
  put32(data, shoff + shentsize * 3 + 4, 1);     // SHT_PROGBITS
  put32(data, shoff + shentsize * 3 + 8, 0x6);   // ALLOC | EXEC
  put32(data, shoff + shentsize * 3 + 20, 0x1234);  // size, never read here

  // Symbol 1: function
  put32(data, symtab_off + 16, 1);    // name offset
  put32(data, symtab_off + 20, 0x100);  // value
  put32(data, symtab_off + 24, 0x20);   // size
  data[symtab_off + 28] = std::byte{0x12};  // global, STT_FUNC
  put16(data, symtab_off + 30, 1);

  // Symbol 2: zero-sized object
  put32(data, symtab_off + 32, 12);
  put32(data, symtab_off + 36, 0x200);
  put32(data, symtab_off + 40, 0);
  data[symtab_off + 44] = std::byte{0x11};  // global, STT_OBJECT
  put16(data, symtab_off + 46, 1);

  for (std::size_t i = 0; i < names.size(); ++i) {
    data[strtab_off + i] = static_cast<std::byte>(static_cast<unsigned char>(names[i]));
  }
  return data;
}

}  // namespace

TEST_CASE("ELF symbols parse and resolve an address inside a function") {
  const auto data = make_elf();
  std::string error;
  const auto table = ElfSymbols::parse(data, error);
  REQUIRE(table.has_value());
  CHECK(table->symbols().size() == 2);

  constexpr std::uint32_t base = 0x08804000;
  CHECK(table->resolve(base, base + 0x100) == "known_func");
  CHECK(table->resolve(base, base + 0x11F) == "known_func");
  CHECK(table->resolve(base, base + 0x200) == "data_object");
}

TEST_CASE("the executable section size is exposed") {
  const auto data = make_elf();
  std::string error;
  const auto table = ElfSymbols::parse(data, error);
  REQUIRE(table.has_value());
  CHECK(table->text_size() == 0x1234);
  CHECK(table->text_segment_size() == 0x1c1e0);
}

TEST_CASE("an address outside every symbol lands in the unknown bucket") {
  const auto data = make_elf();
  std::string error;
  const auto table = ElfSymbols::parse(data, error);
  REQUIRE(table.has_value());
  constexpr std::uint32_t base = 0x08804000;
  CHECK(table->resolve(base, base + 0x120) == ElfSymbols::kUnknown);  // past size
  CHECK(table->resolve(base, base + 0x50) == ElfSymbols::kUnknown);   // before the first
  CHECK(table->resolve(base, 0x08000000) == ElfSymbols::kUnknown);    // below the base
}

TEST_CASE("a truncated or foreign file is rejected with a reason") {
  auto data = make_elf();
  std::string error;
  data.resize(40);
  CHECK_FALSE(ElfSymbols::parse(data, error).has_value());
  CHECK_FALSE(error.empty());

  auto foreign = make_elf();
  foreign[0] = std::byte{'X'};
  CHECK_FALSE(ElfSymbols::parse(foreign, error).has_value());

  auto elf64 = make_elf();
  elf64[4] = std::byte{2};
  CHECK_FALSE(ElfSymbols::parse(elf64, error).has_value());
  CHECK(error.find("ELF32") != std::string::npos);
}
