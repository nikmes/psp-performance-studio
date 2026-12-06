#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "pspstudio/protocol/session_files.hpp"

namespace pspstudio::protocol {

/// `SESS` metadata record, version 1. It lives inside the trace's opaque
/// metadata block, so the trace header does not change and a trace without it
/// still loads.
struct SessionMeta {
  std::uint8_t version = 1;
  std::uint16_t device_type = 0;
  std::uint32_t backend_version = 0;
  std::uint64_t caps_features = 0;
  std::uint32_t metric_registry_version = 0;
  std::string model;
  std::string firmware;
};

SessionMeta session_meta_from_identity(const SessionIdentity& identity);

/// Tag `SESS`, u16 payload length, then the payload:
/// version u8, device_type u16, backend_version u32, caps_features u64,
/// metric_registry_version u32, model str16, firmware str16.
std::vector<std::byte> encode_session_meta_record(const SessionMeta& meta);

/// Scans a metadata block for the first valid `SESS` record. A record must
/// start at offset 0 or after a newline, so plain text that happens to contain
/// the tag is not read as one.
std::optional<SessionMeta> find_session_meta(std::span<const std::byte> metadata);

/// Appends the record to an opaque metadata block, inserting a newline first
/// when the text does not end with one.
std::vector<std::byte> append_session_meta(std::vector<std::byte> metadata,
                                           const SessionMeta& meta);

}  // namespace pspstudio::protocol
