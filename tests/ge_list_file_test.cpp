#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "pspstudio/ge/list_file.hpp"

namespace {

using pspstudio::ge::ListFile;

void put_u32(std::vector<std::byte>& bytes, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    bytes.push_back(static_cast<std::byte>((value >> (8 * i)) & 0xFF));
  }
}

std::vector<std::byte> make_file(const std::vector<std::vector<std::uint32_t>>& lists,
                                 std::uint32_t declared = 0) {
  std::vector<std::byte> bytes;
  for (const char c : std::string("PSPGE1\0\0", 8)) {
    bytes.push_back(static_cast<std::byte>(static_cast<unsigned char>(c)));
  }
  put_u32(bytes, declared == 0 ? static_cast<std::uint32_t>(lists.size()) : declared);
  for (const auto& words : lists) {
    put_u32(bytes, 7);                                  // index
    put_u32(bytes, 41);                                 // elapsed_us
    put_u32(bytes, static_cast<std::uint32_t>(words.size() * 4));  // bytes
    for (const auto word : words) {
      put_u32(bytes, word);
    }
  }
  return bytes;
}

}  // namespace

TEST_CASE("every GE list word is one command") {
  // Two command words: opcode counts are per word, data in the low 24 bits.
  const auto bytes = make_file({{0x04030003u, 0x9c000000u}});
  ListFile file;
  std::string error;
  REQUIRE(pspstudio::ge::parse_lists(bytes, file, error));
  REQUIRE(file.lists.size() == 1);
  CHECK(file.lists[0].index == 7);
  CHECK(file.lists[0].elapsed_us == 41);
  CHECK(file.lists[0].words.size() == 2);

  const auto histogram = pspstudio::ge::walk(file.lists[0].words);
  CHECK(histogram.commands == 2);
  REQUIRE(histogram.counts.size() == 2);
  CHECK(histogram.counts.at(0x04) == 1);
  CHECK(histogram.counts.at(0x9c) == 1);
}

TEST_CASE("the draw opcode count tracks the number of draw commands") {
  // Four draw words and two state words, as a small list would have.
  const auto bytes = make_file({{0x04030003u, 0x04030003u, 0x04030003u, 0x04030003u,
                                 0x9c000000u, 0x0f000000u}});
  ListFile file;
  std::string error;
  REQUIRE(pspstudio::ge::parse_lists(bytes, file, error));

  const auto histogram = pspstudio::ge::walk(file.lists[0].words);
  CHECK(histogram.commands == 6);
  CHECK(histogram.counts.at(0x04) == 4);
  CHECK(histogram.counts.at(0x9c) == 1);
  CHECK(histogram.counts.at(0x0f) == 1);
}

TEST_CASE("a list size that is not a multiple of four is malformed") {
  auto bytes = make_file({{0x04000000u}});
  // Declared size 6 bytes instead of 4.
  bytes[12 + 8] = std::byte{6};
  bytes[12 + 9] = std::byte{0};
  bytes[12 + 10] = std::byte{0};
  bytes[12 + 11] = std::byte{0};

  ListFile file;
  std::string error;
  REQUIRE(pspstudio::ge::parse_lists(bytes, file, error));
  CHECK(file.lists.empty());
  CHECK(file.malformed == 1);
}

TEST_CASE("a foreign file is rejected") {
  std::vector<std::byte> bytes(12, std::byte{0});
  ListFile file;
  std::string error;
  CHECK_FALSE(pspstudio::ge::parse_lists(bytes, file, error));
  CHECK(error.find("PSPGE1") != std::string::npos);
}

TEST_CASE("a count larger than the file is malformed, not a crash") {
  const auto bytes = make_file({{0x04000000u}}, 5);
  ListFile file;
  std::string error;
  REQUIRE(pspstudio::ge::parse_lists(bytes, file, error));
  CHECK(file.lists.size() == 1);
  CHECK(file.malformed == 1);
}
