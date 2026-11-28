#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pspstudio::protocol {

/// Capability bits advertised in `CAPS`. Bits 8-63 are reserved and must be
/// zero; a receiver ignores bits it does not know.
namespace capability {
inline constexpr std::uint64_t kStreamingTelemetry = 1ull << 0;
inline constexpr std::uint64_t kEvents = 1ull << 1;
inline constexpr std::uint64_t kBulkObjects = 1ull << 2;
inline constexpr std::uint64_t kCompression = 1ull << 3;
inline constexpr std::uint64_t kCrashFlush = 1ull << 4;
inline constexpr std::uint64_t kMemoryStickFallback = 1ull << 5;
inline constexpr std::uint64_t kPerStreamRates = 1ull << 6;
inline constexpr std::uint64_t kKernelAssisted = 1ull << 7;
inline constexpr std::uint64_t kKnownMask = 0xFFull;
}  // namespace capability

inline constexpr std::uint16_t kDeviceTypeUnknown = 0;
inline constexpr std::uint16_t kDeviceTypePsp = 1;
inline constexpr std::uint16_t kDeviceTypeVita = 2;

struct Hello {
  std::uint8_t version_major = 1;
  std::uint8_t version_minor = 1;
  std::uint32_t host_nonce = 0;
};

struct HelloAck {
  std::uint8_t version_major = 1;
  std::uint8_t version_minor = 1;
  std::uint32_t host_nonce = 0;
  std::uint16_t device_type = kDeviceTypePsp;
  std::uint32_t backend_version = 0;
  std::string model;
  std::string firmware;
};

struct Caps {
  std::uint64_t features = 0;
  std::uint32_t metric_registry_version = 0;
  std::uint32_t max_control_payload = 4096;
  std::uint32_t max_telemetry_payload = 64 * 1024;
  std::uint32_t ring_bytes = 0;
};

struct StreamConfig {
  std::uint16_t stream_id = 0;
  std::uint32_t metric_id = 0;
  std::uint32_t rate_hz = 0;
  bool enabled = true;
};

struct Config {
  std::vector<StreamConfig> streams;
};

struct Ack {
  /// 0 for success; otherwise one of the protocol error codes.
  std::uint16_t status = 0;
};

struct ErrorPayload {
  std::uint16_t code = 0;
  std::string detail;
};

inline constexpr std::size_t kMaxConfigStreams = 64;

std::vector<std::byte> encode_hello(const Hello& hello);
std::optional<Hello> decode_hello(std::span<const std::byte> payload);

std::vector<std::byte> encode_hello_ack(const HelloAck& ack);
std::optional<HelloAck> decode_hello_ack(std::span<const std::byte> payload);

std::vector<std::byte> encode_caps(const Caps& caps);
std::optional<Caps> decode_caps(std::span<const std::byte> payload);

std::vector<std::byte> encode_config(const Config& config);
std::optional<Config> decode_config(std::span<const std::byte> payload);

std::vector<std::byte> encode_ack(const Ack& ack);
std::optional<Ack> decode_ack(std::span<const std::byte> payload);

std::vector<std::byte> encode_error(const ErrorPayload& error);
std::optional<ErrorPayload> decode_error(std::span<const std::byte> payload);

}  // namespace pspstudio::protocol
