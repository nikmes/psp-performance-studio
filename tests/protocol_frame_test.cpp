#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "pspstudio/protocol/crc32c.hpp"
#include "pspstudio/protocol/frame.hpp"

namespace {

using pspstudio::protocol::DecodeStatus;
using pspstudio::protocol::FrameClass;
using pspstudio::protocol::FrameHeader;
using pspstudio::protocol::FrameType;

std::vector<std::byte> bytes_of(const std::string& text) {
  std::vector<std::byte> out;
  out.reserve(text.size());
  for (const char ch : text) {
    out.push_back(static_cast<std::byte>(ch));
  }
  return out;
}

void set_u16(std::vector<std::byte>& frame, std::size_t offset, std::uint16_t value) {
  frame[offset] = static_cast<std::byte>(value & 0xFFu);
  frame[offset + 1] = static_cast<std::byte>((value >> 8) & 0xFFu);
}

void set_u32(std::vector<std::byte>& frame, std::size_t offset, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    frame[offset + static_cast<std::size_t>(i)] =
        static_cast<std::byte>((value >> (8 * i)) & 0xFFu);
  }
}

void fix_header_crc(std::vector<std::byte>& frame) {
  const auto crc = pspstudio::protocol::crc32c(
      std::span<const std::byte>(frame).first(28));
  set_u32(frame, 28, crc);
}

FrameHeader header_for(FrameType type, std::uint32_t seq = 1) {
  FrameHeader header;
  header.type = type;
  header.seq = seq;
  header.stream_id = 1;
  header.device_ts_us = 123456789;
  return header;
}

}  // namespace

TEST_CASE("CRC-32C matches the published vectors") {
  using pspstudio::protocol::crc32c;
  CHECK(crc32c(std::span<const std::byte>()) == 0x00000000u);
  CHECK(crc32c(bytes_of("123456789")) == 0xE3069283u);
  CHECK(crc32c(bytes_of("PSP1")) == 0x5516650Au);
  std::vector<std::byte> counting;
  for (int i = 0; i < 16; ++i) {
    counting.push_back(static_cast<std::byte>(i));
  }
  CHECK(crc32c(counting) == 0xD9C908EBu);
  CHECK(crc32c(std::vector<std::byte>(32)) == 0x8A9136AAu);
}

TEST_CASE("a frame round-trips with and without a payload") {
  auto empty = pspstudio::protocol::encode(header_for(FrameType::heartbeat), {});
  REQUIRE(empty.size() == 36);
  const auto decoded_empty = pspstudio::protocol::decode(empty);
  REQUIRE(decoded_empty.status == DecodeStatus::ok);
  CHECK(decoded_empty.header.type == FrameType::heartbeat);
  CHECK(decoded_empty.header.seq == 1);
  CHECK(decoded_empty.header.device_ts_us == 123456789);
  CHECK(decoded_empty.payload.empty());
  CHECK(decoded_empty.consumed == 36);

  const auto payload = bytes_of("sample-batch");
  auto frame = pspstudio::protocol::encode(header_for(FrameType::telemetry), payload);
  const auto decoded = pspstudio::protocol::decode(frame);
  REQUIRE(decoded.status == DecodeStatus::ok);
  CHECK(decoded.payload.size() == payload.size());
  CHECK(std::equal(payload.begin(), payload.end(), decoded.payload.begin()));
  CHECK(decoded.header.payload_len == payload.size());
}

TEST_CASE("the encoder zeroes reserved flag bits") {
  auto header = header_for(FrameType::telemetry);
  header.flags = 0xFF;
  const auto frame = pspstudio::protocol::encode(header, {});
  REQUIRE(frame.size() == 36);
  CHECK((static_cast<std::uint8_t>(frame[7]) & 0xF0u) == 0);
  CHECK((static_cast<std::uint8_t>(frame[7]) & 0x0Fu) == 0x0F);
}

TEST_CASE("the decoder ignores reserved flag bits and accepts header extensions") {
  auto frame = pspstudio::protocol::encode(header_for(FrameType::telemetry), bytes_of("x"));
  frame[7] = static_cast<std::byte>(0x10);  // reserved bit 4
  fix_header_crc(frame);
  CHECK(pspstudio::protocol::decode(frame).status == DecodeStatus::ok);

  // header_len 40 with four extension bytes between the header and payload.
  auto extended = pspstudio::protocol::encode(header_for(FrameType::telemetry), bytes_of("x"));
  extended.insert(extended.begin() + 36, 4, std::byte{0xAA});
  set_u16(extended, 8, 40);
  fix_header_crc(extended);
  const auto decoded = pspstudio::protocol::decode(extended);
  REQUIRE(decoded.status == DecodeStatus::ok);
  CHECK(decoded.header.header_len == 40);
  CHECK(decoded.payload.size() == 1);
  CHECK(decoded.consumed == 41);
}

TEST_CASE("a header_len below the fixed size is rejected") {
  auto frame = pspstudio::protocol::encode(header_for(FrameType::telemetry), {});
  set_u16(frame, 8, 20);
  fix_header_crc(frame);
  CHECK(pspstudio::protocol::decode(frame).status == DecodeStatus::bad_header_length);
}

TEST_CASE("corruption is detected at each layer") {
  auto frame = pspstudio::protocol::encode(header_for(FrameType::telemetry), bytes_of("payload"));

  auto bad_magic = frame;
  bad_magic[0] = std::byte{'X'};
  CHECK(pspstudio::protocol::decode(bad_magic).status == DecodeStatus::bad_magic);

  auto bad_header = frame;
  bad_header[12] = static_cast<std::byte>(static_cast<std::uint8_t>(bad_header[12]) ^ 0x01);
  CHECK(pspstudio::protocol::decode(bad_header).status == DecodeStatus::bad_header_crc);

  auto bad_payload = frame;
  bad_payload[36] = static_cast<std::byte>(static_cast<std::uint8_t>(bad_payload[36]) ^ 0x01);
  CHECK(pspstudio::protocol::decode(bad_payload).status == DecodeStatus::bad_payload_crc);

  auto other_major = frame;
  other_major[4] = std::byte{2};
  fix_header_crc(other_major);
  CHECK(pspstudio::protocol::decode(other_major).status == DecodeStatus::bad_version);
}

TEST_CASE("class limits come from the type range") {
  CHECK(pspstudio::protocol::frame_class(static_cast<FrameType>(0x0C)) == FrameClass::control);
  CHECK(pspstudio::protocol::frame_class(static_cast<FrameType>(0x1F)) == FrameClass::telemetry);
  CHECK(pspstudio::protocol::frame_class(FrameType::event) == FrameClass::telemetry);
  CHECK(pspstudio::protocol::frame_class(FrameType::bulk_chunk) == FrameClass::bulk);
  CHECK(pspstudio::protocol::frame_class(FrameType::error) == FrameClass::control);
  CHECK(pspstudio::protocol::frame_class(FrameType::reset) == FrameClass::control);

  CHECK(pspstudio::protocol::max_payload(FrameClass::control) == 4096);
  CHECK(pspstudio::protocol::max_payload(FrameClass::telemetry) == 65536);
  CHECK(pspstudio::protocol::max_payload(FrameClass::bulk) == 1024 * 1024);
}

TEST_CASE("unknown types follow their class rule") {
  auto control = pspstudio::protocol::encode(header_for(static_cast<FrameType>(0x0C)), {});
  CHECK(pspstudio::protocol::decode(control).status == DecodeStatus::unknown_control_type);

  auto data = pspstudio::protocol::encode(header_for(static_cast<FrameType>(0x1F)),
                                          bytes_of("opaque"));
  const auto decoded = pspstudio::protocol::decode(data);
  CHECK(decoded.status == DecodeStatus::skipped);
  CHECK(decoded.consumed == 36 + 6);
}

TEST_CASE("an oversize payload is refused by the encoder and by the decoder") {
  const std::vector<std::byte> too_big(65537);
  CHECK(pspstudio::protocol::encode(header_for(FrameType::telemetry), too_big).empty());

  auto frame = pspstudio::protocol::encode(header_for(FrameType::telemetry), bytes_of("ok"));
  set_u32(frame, 24, 65537);
  fix_header_crc(frame);
  CHECK(pspstudio::protocol::decode(frame).status == DecodeStatus::payload_too_large);

  // A control frame cannot carry a payload over 4 KiB.
  const std::vector<std::byte> control_too_big(4097);
  CHECK(pspstudio::protocol::encode(header_for(FrameType::config), control_too_big).empty());
}

TEST_CASE("truncated input asks for more without consuming anything") {
  const auto frame = pspstudio::protocol::encode(header_for(FrameType::telemetry), bytes_of("abcd"));

  auto short_header = frame;
  short_header.resize(20);
  const auto first = pspstudio::protocol::decode(short_header);
  CHECK(first.status == DecodeStatus::need_more);
  CHECK(first.consumed == 0);

  auto short_payload = frame;
  short_payload.resize(frame.size() - 2);
  const auto second = pspstudio::protocol::decode(short_payload);
  CHECK(second.status == DecodeStatus::need_more);
  CHECK(second.consumed == 0);
}

TEST_CASE("the decoder reports only the first frame of a buffer") {
  const auto one = pspstudio::protocol::encode(header_for(FrameType::heartbeat, 1), {});
  const auto two = pspstudio::protocol::encode(header_for(FrameType::heartbeat, 2), {});
  std::vector<std::byte> both = one;
  both.insert(both.end(), two.begin(), two.end());

  const auto first = pspstudio::protocol::decode(both);
  REQUIRE(first.status == DecodeStatus::ok);
  CHECK(first.header.seq == 1);
  CHECK(first.consumed == 36);

  const auto second = pspstudio::protocol::decode(
      std::span<const std::byte>(both).subspan(first.consumed));
  REQUIRE(second.status == DecodeStatus::ok);
  CHECK(second.header.seq == 2);
}

TEST_CASE("resync finds the next valid header and rejects a magic in payload") {
  const auto valid = pspstudio::protocol::encode(header_for(FrameType::heartbeat), {});
  std::vector<std::byte> garbage = {std::byte{0xDE}, std::byte{0xAD}};
  garbage.insert(garbage.end(), valid.begin(), valid.end());
  CHECK(pspstudio::protocol::resync(garbage) == 2);

  // A payload that happens to contain PSP1 is not a header.
  auto tricky = pspstudio::protocol::encode(header_for(FrameType::telemetry), bytes_of("PSP1PsP1"));
  tricky.erase(tricky.begin(), tricky.begin() + 36);
  CHECK(pspstudio::protocol::resync(tricky) == std::dynamic_extent);

  CHECK(pspstudio::protocol::resync(valid) == std::dynamic_extent);
}

TEST_CASE("a compressed payload declares its uncompressed size") {
  auto header = header_for(FrameType::bulk_chunk);
  header.flags = pspstudio::protocol::flags::kCompressed;
  std::vector<std::byte> payload = {std::byte{0x00}, std::byte{0x00}, std::byte{0x01}, std::byte{0x00},
                                    std::byte{0xAB}};
  const auto frame = pspstudio::protocol::encode(header, payload);
  const auto decoded = pspstudio::protocol::decode(frame);
  REQUIRE(decoded.status == DecodeStatus::ok);
  CHECK(pspstudio::protocol::uncompressed_size(decoded.payload) == 65536u);
  CHECK_FALSE(pspstudio::protocol::uncompressed_size(decoded.payload.first(2)).has_value());
}

TEST_CASE("an empty payload must carry a zero payload checksum") {
  auto frame = pspstudio::protocol::encode(header_for(FrameType::heartbeat), {});
  REQUIRE(pspstudio::protocol::decode(frame).status == DecodeStatus::ok);
  set_u32(frame, 32, 0xDEADBEEFu);
  CHECK(pspstudio::protocol::decode(frame).status == DecodeStatus::bad_payload_crc);
}
