#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pspstudio::protocol {

/// Unit codes from the metric registry.
enum class Unit : std::uint8_t {
  percent = 1,
  nanoseconds = 2,
  microseconds = 3,
  bytes = 4,
  count = 5,
  hertz = 6,
  celsius = 7,
  unknown = 0,
};

/// Value encodings a stream may carry.
enum class ValueType : std::uint8_t {
  u8 = 1,
  u16 = 2,
  u32 = 3,
  u64 = 4,
  f32 = 5,
  f64 = 6,
  tlv = 7,
};

struct StreamInfo {
  std::uint16_t stream_id = 0;
  std::uint32_t metric_id = 0;
  std::uint16_t source_id = 0;
  Unit unit = Unit::unknown;
  ValueType value_type = ValueType::u32;
  std::uint32_t nominal_rate_hz = 0;
  std::uint8_t provenance = 0;
  std::uint32_t method_id = 0;
  std::string name;
};

struct Sample {
  std::uint64_t device_ts_us = 0;
  std::uint32_t seq = 0;
  std::uint8_t quality = 0;
  std::uint8_t provenance = 0;
  std::vector<std::byte> payload;
};

struct TelemetryBatch {
  std::vector<Sample> samples;
};

struct DropReport {
  std::uint16_t stream_id = 0;
  std::uint32_t first_missing_seq = 0;
  std::uint32_t count = 0;
  std::uint8_t reason = 0;
};

/// Payload limits: a telemetry frame payload must stay inside one 64 KiB
/// transport block, including the record headers.
inline constexpr std::size_t kMaxTelemetryPayload = 64u * 1024u;

std::vector<std::byte> encode_stream_info(const StreamInfo& info);
std::optional<StreamInfo> decode_stream_info(std::span<const std::byte> payload);

/// Samples are fixed-size when every payload is the same length, and
/// variable-size otherwise (`sample_bytes == 0`). Encoding picks the fixed
/// form when it can, because it halves the per-sample overhead.
std::vector<std::byte> encode_telemetry(const TelemetryBatch& batch);
std::optional<TelemetryBatch> decode_telemetry(std::span<const std::byte> payload);

std::vector<std::byte> encode_drop_report(const DropReport& report);
std::optional<DropReport> decode_drop_report(std::span<const std::byte> payload);

}  // namespace pspstudio::protocol
