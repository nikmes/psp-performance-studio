#include "pspstudio/protocol/handshake.hpp"

#include <string_view>

#include "wire.hpp"

namespace pspstudio::protocol {
namespace {

using namespace wire;

std::vector<std::byte> with_string(std::string_view text) {
  std::vector<std::byte> out;
  put_u16(out, static_cast<std::uint16_t>(text.size()));
  for (const char ch : text) {
    out.push_back(static_cast<std::byte>(ch));
  }
  return out;
}

bool read_string(std::span<const std::byte> in, std::size_t& pos, std::string& out) {
  if (in.size() - pos < 2) {
    return false;
  }
  const std::uint16_t len = get_u16(in, pos);
  pos += 2;
  if (in.size() - pos < len) {
    return false;
  }
  out.assign(reinterpret_cast<const char*>(in.data() + pos), len);
  pos += len;
  return true;
}

}  // namespace

std::vector<std::byte> encode_hello(const Hello& hello) {
  std::vector<std::byte> out;
  put_u8(out, hello.version_major);
  put_u8(out, hello.version_minor);
  put_u32(out, hello.host_nonce);
  return out;
}

std::optional<Hello> decode_hello(std::span<const std::byte> payload) {
  if (payload.size() != 6) {
    return std::nullopt;
  }
  Hello hello;
  hello.version_major = get_u8(payload, 0);
  hello.version_minor = get_u8(payload, 1);
  hello.host_nonce = get_u32(payload, 2);
  if (hello.version_major == 0) {
    return std::nullopt;
  }
  return hello;
}

std::vector<std::byte> encode_hello_ack(const HelloAck& ack) {
  std::vector<std::byte> out;
  put_u8(out, ack.version_major);
  put_u8(out, ack.version_minor);
  put_u32(out, ack.host_nonce);
  put_u16(out, ack.device_type);
  put_u32(out, ack.backend_version);
  const auto model = with_string(ack.model);
  out.insert(out.end(), model.begin(), model.end());
  const auto firmware = with_string(ack.firmware);
  out.insert(out.end(), firmware.begin(), firmware.end());
  return out;
}

std::optional<HelloAck> decode_hello_ack(std::span<const std::byte> payload) {
  if (payload.size() < 12) {
    return std::nullopt;
  }
  HelloAck ack;
  ack.version_major = get_u8(payload, 0);
  ack.version_minor = get_u8(payload, 1);
  ack.host_nonce = get_u32(payload, 2);
  ack.device_type = get_u16(payload, 6);
  ack.backend_version = get_u32(payload, 8);
  std::size_t pos = 12;
  if (!read_string(payload, pos, ack.model) || !read_string(payload, pos, ack.firmware)) {
    return std::nullopt;
  }
  if (pos != payload.size()) {
    return std::nullopt;
  }
  if (ack.version_major == 0) {
    return std::nullopt;
  }
  return ack;
}

std::vector<std::byte> encode_caps(const Caps& caps) {
  std::vector<std::byte> out;
  put_u64(out, caps.features);
  put_u32(out, caps.metric_registry_version);
  put_u32(out, caps.max_control_payload);
  put_u32(out, caps.max_telemetry_payload);
  put_u32(out, caps.ring_bytes);
  return out;
}

std::optional<Caps> decode_caps(std::span<const std::byte> payload) {
  if (payload.size() != 24) {
    return std::nullopt;
  }
  Caps caps;
  caps.features = get_u64(payload, 0);
  caps.metric_registry_version = get_u32(payload, 8);
  caps.max_control_payload = get_u32(payload, 12);
  caps.max_telemetry_payload = get_u32(payload, 16);
  caps.ring_bytes = get_u32(payload, 20);
  /* Unknown feature bits are ignored, not rejected: a newer device can
   * advertise more than this host understands. */
  if (caps.max_telemetry_payload > 64 * 1024) {
    caps.max_telemetry_payload = 64 * 1024;
  }
  return caps;
}

std::vector<std::byte> encode_config(const Config& config) {
  if (config.streams.size() > kMaxConfigStreams) {
    return {};
  }
  std::vector<std::byte> out;
  put_u16(out, static_cast<std::uint16_t>(config.streams.size()));
  put_u16(out, 0);
  for (const auto& stream : config.streams) {
    if (stream.stream_id == 0) {
      return {};
    }
    put_u16(out, stream.stream_id);
    put_u32(out, stream.metric_id);
    put_u32(out, stream.rate_hz);
    put_u8(out, stream.enabled ? 1 : 0);
    put_u8(out, 0);
  }
  return out;
}

std::optional<Config> decode_config(std::span<const std::byte> payload) {
  if (payload.size() < 4) {
    return std::nullopt;
  }
  const std::uint16_t count = get_u16(payload, 0);
  if (count > kMaxConfigStreams) {
    return std::nullopt;
  }
  if (payload.size() != 4 + static_cast<std::size_t>(count) * 12) {
    return std::nullopt;
  }
  Config config;
  config.streams.reserve(count);
  std::size_t pos = 4;
  for (std::uint16_t i = 0; i < count; ++i) {
    StreamConfig stream;
    stream.stream_id = get_u16(payload, pos);
    stream.metric_id = get_u32(payload, pos + 2);
    stream.rate_hz = get_u32(payload, pos + 6);
    stream.enabled = get_u8(payload, pos + 10) != 0;
    if (stream.stream_id == 0) {
      return std::nullopt;
    }
    for (const auto& existing : config.streams) {
      if (existing.stream_id == stream.stream_id) {
        return std::nullopt;
      }
    }
    config.streams.push_back(stream);
    pos += 12;
  }
  return config;
}

std::vector<std::byte> encode_ack(const Ack& ack) {
  std::vector<std::byte> out;
  put_u16(out, ack.status);
  return out;
}

std::optional<Ack> decode_ack(std::span<const std::byte> payload) {
  if (payload.size() != 2) {
    return std::nullopt;
  }
  Ack ack;
  ack.status = get_u16(payload, 0);
  return ack;
}

std::vector<std::byte> encode_error(const ErrorPayload& error) {
  std::vector<std::byte> out;
  put_u16(out, error.code);
  const auto detail = with_string(error.detail);
  out.insert(out.end(), detail.begin(), detail.end());
  return out;
}

std::optional<ErrorPayload> decode_error(std::span<const std::byte> payload) {
  if (payload.size() < 4) {
    return std::nullopt;
  }
  ErrorPayload error;
  error.code = get_u16(payload, 0);
  std::size_t pos = 2;
  if (!read_string(payload, pos, error.detail)) {
    return std::nullopt;
  }
  if (pos != payload.size()) {
    return std::nullopt;
  }
  return error;
}

}  // namespace pspstudio::protocol
