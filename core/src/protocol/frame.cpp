#include "pspstudio/protocol/frame.hpp"

#include <algorithm>

#include "pspstudio/protocol/crc32c.hpp"

namespace pspstudio::protocol {
namespace {

constexpr std::size_t kHeaderCrcOffset = 28;
constexpr std::size_t kPayloadCrcOffset = 32;

void write_u16(std::span<std::byte> out, std::size_t offset, std::uint16_t value) {
  out[offset] = static_cast<std::byte>(value & 0xFFu);
  out[offset + 1] = static_cast<std::byte>((value >> 8) & 0xFFu);
}

void write_u32(std::span<std::byte> out, std::size_t offset, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    out[offset + static_cast<std::size_t>(i)] =
        static_cast<std::byte>((value >> (8 * i)) & 0xFFu);
  }
}

void write_u64(std::span<std::byte> out, std::size_t offset, std::uint64_t value) {
  for (int i = 0; i < 8; ++i) {
    out[offset + static_cast<std::size_t>(i)] =
        static_cast<std::byte>((value >> (8 * i)) & 0xFFu);
  }
}

std::uint16_t read_u16(std::span<const std::byte> in, std::size_t offset) {
  return static_cast<std::uint16_t>(static_cast<std::uint16_t>(in[offset]) |
                                    (static_cast<std::uint16_t>(in[offset + 1]) << 8));
}

std::uint32_t read_u32(std::span<const std::byte> in, std::size_t offset) {
  std::uint32_t value = 0;
  for (int i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(in[offset + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

std::uint64_t read_u64(std::span<const std::byte> in, std::size_t offset) {
  std::uint64_t value = 0;
  for (int i = 0; i < 8; ++i) {
    value |= static_cast<std::uint64_t>(in[offset + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

bool is_known(FrameType type) {
  switch (type) {
    case FrameType::hello:
    case FrameType::hello_ack:
    case FrameType::caps:
    case FrameType::config:
    case FrameType::start:
    case FrameType::stop:
    case FrameType::heartbeat:
    case FrameType::heartbeat_ack:
    case FrameType::credit:
    case FrameType::close:
    case FrameType::stream_info:
    case FrameType::ack:
    case FrameType::telemetry:
    case FrameType::event:
    case FrameType::drop_report:
    case FrameType::bulk_begin:
    case FrameType::bulk_chunk:
    case FrameType::bulk_end:
    case FrameType::error:
    case FrameType::reset:
      return true;
  }
  return false;
}

bool magic_at(std::span<const std::byte> buffer, std::size_t offset) {
  if (buffer.size() < offset + kMagic.size()) {
    return false;
  }
  return std::equal(kMagic.begin(), kMagic.end(), buffer.begin() + static_cast<std::ptrdiff_t>(offset));
}

}  // namespace

FrameClass frame_class(FrameType type) {
  const auto value = static_cast<std::uint8_t>(type);
  if (value <= 0x0F) {
    return FrameClass::control;
  }
  if (value <= 0x1F) {
    return FrameClass::telemetry;
  }
  if (value <= 0x2F) {
    return FrameClass::bulk;
  }
  return FrameClass::control;
}

std::size_t max_payload(FrameClass cls) {
  switch (cls) {
    case FrameClass::control:
      return 4u * 1024u;
    case FrameClass::telemetry:
      return 64u * 1024u;
    case FrameClass::bulk:
      return 1024u * 1024u;
  }
  return 0;
}

std::optional<std::uint32_t> uncompressed_size(std::span<const std::byte> payload) {
  if (payload.size() < 4) {
    return std::nullopt;
  }
  return read_u32(payload, 0);
}

DecodedFrame decode(std::span<const std::byte> buffer, std::uint8_t supported_major) {
  DecodedFrame frame;

  if (buffer.size() < kMagic.size()) {
    frame.status = DecodeStatus::need_more;
    return frame;
  }
  if (!magic_at(buffer, 0)) {
    frame.status = DecodeStatus::bad_magic;
    return frame;
  }
  if (buffer.size() < kHeaderLength) {
    frame.status = DecodeStatus::need_more;
    return frame;
  }

  auto& header = frame.header;
  header.version_major = static_cast<std::uint8_t>(buffer[4]);
  header.version_minor = static_cast<std::uint8_t>(buffer[5]);
  header.type = static_cast<FrameType>(static_cast<std::uint8_t>(buffer[6]));
  header.flags = static_cast<std::uint8_t>(buffer[7]);
  header.header_len = read_u16(buffer, 8);
  header.stream_id = read_u16(buffer, 10);
  header.seq = read_u32(buffer, 12);
  header.device_ts_us = read_u64(buffer, 16);
  header.payload_len = read_u32(buffer, 24);

  if (header.header_len < kHeaderLength) {
    frame.status = DecodeStatus::bad_header_length;
    return frame;
  }

  const std::uint32_t expected_header_crc = read_u32(buffer, kHeaderCrcOffset);
  if (crc32c(buffer.first(kHeaderCrcOffset)) != expected_header_crc) {
    frame.status = DecodeStatus::bad_header_crc;
    return frame;
  }

  if (header.version_major != supported_major) {
    frame.status = DecodeStatus::bad_version;
    return frame;
  }

  const FrameClass cls = frame_class(header.type);
  if (header.payload_len > max_payload(cls)) {
    frame.status = DecodeStatus::payload_too_large;
    return frame;
  }

  const std::size_t total = static_cast<std::size_t>(header.header_len) + header.payload_len;
  if (buffer.size() < total) {
    frame.status = DecodeStatus::need_more;
    return frame;
  }

  const auto payload = buffer.subspan(header.header_len, header.payload_len);
  const std::uint32_t expected_payload_crc = read_u32(buffer, kPayloadCrcOffset);
  if (header.payload_len == 0) {
    if (expected_payload_crc != 0) {
      frame.status = DecodeStatus::bad_payload_crc;
      return frame;
    }
  } else if (crc32c(payload) != expected_payload_crc) {
    frame.status = DecodeStatus::bad_payload_crc;
    return frame;
  }

  frame.payload = payload;
  frame.consumed = total;

  if (is_known(header.type)) {
    frame.status = DecodeStatus::ok;
    return frame;
  }
  frame.status = cls == FrameClass::control ? DecodeStatus::unknown_control_type
                                            : DecodeStatus::skipped;
  return frame;
}

std::size_t resync(std::span<const std::byte> buffer, std::uint8_t supported_major) {
  for (std::size_t offset = 1; offset + kHeaderLength <= buffer.size(); ++offset) {
    if (!magic_at(buffer, offset)) {
      continue;
    }
    const auto candidate = buffer.subspan(offset);
    const auto decoded = decode(candidate, supported_major);
    if (decoded.status == DecodeStatus::ok || decoded.status == DecodeStatus::skipped ||
        decoded.status == DecodeStatus::unknown_control_type) {
      return offset;
    }
  }
  return std::dynamic_extent;
}

std::vector<std::byte> encode(const FrameHeader& header, std::span<const std::byte> payload) {
  const FrameClass cls = frame_class(header.type);
  if (payload.size() > max_payload(cls)) {
    return {};
  }

  std::vector<std::byte> out(kHeaderLength + payload.size(), std::byte{0});
  const auto view = std::span<std::byte>(out);
  std::copy(kMagic.begin(), kMagic.end(), out.begin());
  out[4] = static_cast<std::byte>(header.version_major);
  out[5] = static_cast<std::byte>(header.version_minor);
  out[6] = static_cast<std::byte>(static_cast<std::uint8_t>(header.type));
  out[7] = static_cast<std::byte>(header.flags & static_cast<std::uint8_t>(~flags::kReservedMask));
  write_u16(view, 8, kHeaderLength);
  write_u16(view, 10, header.stream_id);
  write_u32(view, 12, header.seq);
  write_u64(view, 16, header.device_ts_us);
  write_u32(view, 24, static_cast<std::uint32_t>(payload.size()));
  write_u32(view, kHeaderCrcOffset, crc32c(std::span<const std::byte>(out).first(kHeaderCrcOffset)));
  write_u32(view, kPayloadCrcOffset, payload.empty() ? 0u : crc32c(payload));
  if (!payload.empty()) {
    std::copy(payload.begin(), payload.end(), out.begin() + kHeaderLength);
  }
  return out;
}

}  // namespace pspstudio::protocol
