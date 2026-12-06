#include "pspstudio/protocol/session_meta.hpp"

#include <string_view>

#include "wire.hpp"

namespace pspstudio::protocol {
namespace {

using namespace wire;

constexpr std::string_view kTag = "SESS";
constexpr std::size_t kHeaderBytes = 4 + 2;
constexpr std::uint16_t kMaxPayload = 4096;

std::optional<SessionMeta> decode_payload(std::span<const std::byte> payload) {
  if (payload.size() < 23) {
    return std::nullopt;
  }
  SessionMeta meta;
  meta.version = get_u8(payload, 0);
  if (meta.version != 1) {
    return std::nullopt;
  }
  meta.device_type = get_u16(payload, 1);
  meta.backend_version = get_u32(payload, 3);
  meta.caps_features = get_u64(payload, 7);
  meta.metric_registry_version = get_u32(payload, 15);

  std::size_t pos = 19;
  const auto read_string = [&](std::string& out) {
    if (payload.size() - pos < 2) {
      return false;
    }
    const std::uint16_t len = get_u16(payload, pos);
    pos += 2;
    if (payload.size() - pos < len) {
      return false;
    }
    out.assign(reinterpret_cast<const char*>(payload.data() + pos), len);
    pos += len;
    return true;
  };
  if (!read_string(meta.model) || !read_string(meta.firmware)) {
    return std::nullopt;
  }
  if (pos != payload.size()) {
    return std::nullopt;
  }
  return meta;
}

void put_string(std::vector<std::byte>& out, std::string_view text) {
  put_u16(out, static_cast<std::uint16_t>(text.size()));
  for (const char ch : text) {
    out.push_back(static_cast<std::byte>(ch));
  }
}

}  // namespace

SessionMeta session_meta_from_identity(const SessionIdentity& identity) {
  SessionMeta meta;
  meta.version = 1;
  meta.device_type = identity.ack.device_type;
  meta.backend_version = identity.ack.backend_version;
  meta.caps_features = identity.caps.features;
  meta.metric_registry_version = identity.caps.metric_registry_version;
  meta.model = identity.ack.model;
  meta.firmware = identity.ack.firmware;
  return meta;
}

std::vector<std::byte> encode_session_meta_record(const SessionMeta& meta) {
  std::vector<std::byte> payload;
  put_u8(payload, meta.version);
  put_u16(payload, meta.device_type);
  put_u32(payload, meta.backend_version);
  put_u64(payload, meta.caps_features);
  put_u32(payload, meta.metric_registry_version);
  put_string(payload, meta.model);
  put_string(payload, meta.firmware);

  std::vector<std::byte> out;
  for (const char ch : kTag) {
    out.push_back(static_cast<std::byte>(ch));
  }
  put_u16(out, static_cast<std::uint16_t>(payload.size()));
  out.insert(out.end(), payload.begin(), payload.end());
  return out;
}

std::optional<SessionMeta> find_session_meta(std::span<const std::byte> metadata) {
  for (std::size_t i = 0; i + kHeaderBytes <= metadata.size(); ++i) {
    if (i != 0 && metadata[i - 1] != std::byte{'\n'}) {
      continue;
    }
    bool tag_matches = true;
    for (std::size_t k = 0; k < kTag.size(); ++k) {
      if (metadata[i + k] != static_cast<std::byte>(kTag[k])) {
        tag_matches = false;
        break;
      }
    }
    if (!tag_matches) {
      continue;
    }
    const std::uint16_t len = get_u16(metadata, i + 4);
    if (len > kMaxPayload || i + kHeaderBytes + len > metadata.size()) {
      continue;
    }
    const auto meta = decode_payload(metadata.subspan(i + kHeaderBytes, len));
    if (meta.has_value()) {
      return meta;
    }
  }
  return std::nullopt;
}

std::vector<std::byte> append_session_meta(std::vector<std::byte> metadata,
                                           const SessionMeta& meta) {
  if (!metadata.empty() && metadata.back() != std::byte{'\n'}) {
    metadata.push_back(std::byte{'\n'});
  }
  const auto record = encode_session_meta_record(meta);
  metadata.insert(metadata.end(), record.begin(), record.end());
  return metadata;
}

}  // namespace pspstudio::protocol
