#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace pspstudio::protocol {

inline constexpr std::uint8_t kMajorVersion = 1;
inline constexpr std::uint8_t kMinorVersion = 1;
inline constexpr std::uint16_t kHeaderLength = 36;

/// ASCII "PSP1".
inline constexpr std::array<std::byte, 4> kMagic = {std::byte{'P'}, std::byte{'S'}, std::byte{'P'},
                                                   std::byte{'1'}};

enum class FrameClass : std::uint8_t { control, telemetry, bulk };

enum class FrameType : std::uint8_t {
  hello = 0x01,
  hello_ack = 0x02,
  caps = 0x03,
  config = 0x04,
  start = 0x05,
  stop = 0x06,
  heartbeat = 0x07,
  heartbeat_ack = 0x08,
  credit = 0x09,
  close = 0x0A,
  stream_info = 0x0B,
  ack = 0x0E,
  telemetry = 0x10,
  event = 0x11,
  drop_report = 0x12,
  bulk_begin = 0x20,
  bulk_chunk = 0x21,
  bulk_end = 0x22,
  error = 0x7E,
  reset = 0x7F,
};

namespace flags {
inline constexpr std::uint8_t kAckRequested = 1u << 0;
inline constexpr std::uint8_t kResponse = 1u << 1;
inline constexpr std::uint8_t kDropReportFollows = 1u << 2;
inline constexpr std::uint8_t kCompressed = 1u << 3;
/// Bits 4-7 are reserved. A sender zeroes them; a receiver ignores them.
inline constexpr std::uint8_t kReservedMask = 0xF0u;
}  // namespace flags

struct FrameHeader {
  std::uint8_t version_major = kMajorVersion;
  std::uint8_t version_minor = kMinorVersion;
  FrameType type = FrameType::hello;
  std::uint8_t flags = 0;
  std::uint16_t header_len = kHeaderLength;
  std::uint16_t stream_id = 0;
  std::uint32_t seq = 0;
  std::uint64_t device_ts_us = 0;
  std::uint32_t payload_len = 0;
};

/// Class resolution by type range, including 0x70-0x7F as control.
FrameClass frame_class(FrameType type);

/// Control 4 KiB, telemetry 64 KiB, bulk 1 MiB.
std::size_t max_payload(FrameClass cls);

enum class DecodeStatus {
  ok,
  skipped,             ///< Unknown type in a data class: caller skips `consumed`.
  need_more,           ///< Not enough bytes yet; no state was consumed.
  bad_magic,
  bad_version,
  bad_header_length,
  bad_header_crc,
  bad_payload_crc,
  payload_too_large,
  unknown_control_type,
};

struct DecodedFrame {
  DecodeStatus status = DecodeStatus::need_more;
  FrameHeader header{};
  std::span<const std::byte> payload{};
  std::size_t consumed = 0;
};

/// Decodes one frame from the front of `buffer`.
DecodedFrame decode(std::span<const std::byte> buffer,
                    std::uint8_t supported_major = kMajorVersion);

/// Offset of the next byte sequence that looks like a valid frame header, or
/// `std::dynamic_extent` when none is found. Scans from offset 1: the caller
/// already knows offset 0 is bad.
std::size_t resync(std::span<const std::byte> buffer,
                   std::uint8_t supported_major = kMajorVersion);

/// Encodes a frame, computing both checksums and enforcing the class limit.
std::vector<std::byte> encode(const FrameHeader& header, std::span<const std::byte> payload);

/// For a compressed frame, the declared uncompressed size; `nullopt` when the
/// payload is too short to carry it.
std::optional<std::uint32_t> uncompressed_size(std::span<const std::byte> payload);

}  // namespace pspstudio::protocol
