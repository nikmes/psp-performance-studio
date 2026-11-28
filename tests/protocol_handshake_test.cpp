#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "pspstudio/protocol/handshake.hpp"

namespace {

using pspstudio::protocol::Ack;
using pspstudio::protocol::Caps;
using pspstudio::protocol::Config;
using pspstudio::protocol::ErrorPayload;
using pspstudio::protocol::Hello;
using pspstudio::protocol::HelloAck;
using pspstudio::protocol::StreamConfig;

}  // namespace

TEST_CASE("HELLO carries the version and nonce") {
  Hello hello;
  hello.version_major = 1;
  hello.version_minor = 1;
  hello.host_nonce = 0xDEADBEEF;

  const auto encoded = pspstudio::protocol::encode_hello(hello);
  REQUIRE(encoded.size() == 6);
  const auto decoded = pspstudio::protocol::decode_hello(encoded);
  REQUIRE(decoded.has_value());
  CHECK(decoded->version_minor == 1);
  CHECK(decoded->host_nonce == 0xDEADBEEF);

  CHECK_FALSE(pspstudio::protocol::decode_hello(std::span<const std::byte>()).has_value());
  auto bad_major = encoded;
  bad_major[0] = std::byte{0};
  CHECK_FALSE(pspstudio::protocol::decode_hello(bad_major).has_value());
  auto long_payload = encoded;
  long_payload.push_back(std::byte{0});
  CHECK_FALSE(pspstudio::protocol::decode_hello(long_payload).has_value());
}

TEST_CASE("HELLO_ACK echoes the nonce and carries identity strings") {
  HelloAck ack;
  ack.host_nonce = 0x12345678;
  ack.device_type = pspstudio::protocol::kDeviceTypePsp;
  ack.backend_version = 7;
  ack.model = "PSP Street 1002";
  ack.firmware = "6.60 ARK-5";

  const auto encoded = pspstudio::protocol::encode_hello_ack(ack);
  const auto decoded = pspstudio::protocol::decode_hello_ack(encoded);
  REQUIRE(decoded.has_value());
  CHECK(decoded->host_nonce == 0x12345678);
  CHECK(decoded->device_type == pspstudio::protocol::kDeviceTypePsp);
  CHECK(decoded->backend_version == 7);
  CHECK(decoded->model == "PSP Street 1002");
  CHECK(decoded->firmware == "6.60 ARK-5");

  auto truncated = encoded;
  truncated.resize(truncated.size() - 3);
  CHECK_FALSE(pspstudio::protocol::decode_hello_ack(truncated).has_value());

  // A length that runs past the payload is a rejection, not a partial read.
  auto lying = encoded;
  lying[12] = std::byte{0xFF};
  lying[13] = std::byte{0xFF};
  CHECK_FALSE(pspstudio::protocol::decode_hello_ack(lying).has_value());
}

TEST_CASE("CAPS round-trips limits and keeps unknown feature bits") {
  Caps caps;
  caps.features = pspstudio::protocol::capability::kStreamingTelemetry |
                  pspstudio::protocol::capability::kPerStreamRates | (1ull << 40);
  caps.metric_registry_version = 3;
  caps.max_control_payload = 4096;
  caps.max_telemetry_payload = 65536;
  caps.ring_bytes = 65536;

  const auto encoded = pspstudio::protocol::encode_caps(caps);
  REQUIRE(encoded.size() == 24);
  const auto decoded = pspstudio::protocol::decode_caps(encoded);
  REQUIRE(decoded.has_value());
  CHECK(decoded->features == caps.features);
  CHECK(decoded->metric_registry_version == 3);
  CHECK(decoded->ring_bytes == 65536);

  auto oversize = caps;
  oversize.max_telemetry_payload = 200000;
  const auto clamped = pspstudio::protocol::decode_caps(
      pspstudio::protocol::encode_caps(oversize));
  REQUIRE(clamped.has_value());
  CHECK(clamped->max_telemetry_payload == 65536);
}

TEST_CASE("CONFIG carries per-stream rates and rejects bad streams") {
  Config config;
  config.streams.push_back({1, 0x1000, 60, true});
  config.streams.push_back({2, 0x0101, 1, true});
  config.streams.push_back({3, 0x0102, 0, false});

  const auto encoded = pspstudio::protocol::encode_config(config);
  REQUIRE(encoded.size() == 4 + 3 * 12);
  const auto decoded = pspstudio::protocol::decode_config(encoded);
  REQUIRE(decoded.has_value());
  REQUIRE(decoded->streams.size() == 3);
  CHECK(decoded->streams[0].stream_id == 1);
  CHECK(decoded->streams[0].rate_hz == 60);
  CHECK(decoded->streams[1].metric_id == 0x0101);
  CHECK_FALSE(decoded->streams[2].enabled);

  Config zero_id;
  zero_id.streams.push_back({0, 1, 60, true});
  CHECK(pspstudio::protocol::encode_config(zero_id).empty());

  auto count_lie = encoded;
  count_lie[0] = std::byte{4};
  CHECK_FALSE(pspstudio::protocol::decode_config(count_lie).has_value());

  auto truncated = encoded;
  truncated.pop_back();
  CHECK_FALSE(pspstudio::protocol::decode_config(truncated).has_value());

  Config duplicate;
  duplicate.streams.push_back({5, 1, 60, true});
  duplicate.streams.push_back({5, 2, 60, true});
  CHECK_FALSE(pspstudio::protocol::decode_config(
                  pspstudio::protocol::encode_config(duplicate))
                  .has_value());

  Config too_many;
  for (int i = 1; i <= 65; ++i) {
    too_many.streams.push_back({static_cast<std::uint16_t>(i), 1, 60, true});
  }
  CHECK(pspstudio::protocol::encode_config(too_many).empty());
}

TEST_CASE("ACK and ERROR round-trip") {
  Ack ack;
  ack.status = 0x0006;  // BAD_CONFIG
  const auto encoded_ack = pspstudio::protocol::encode_ack(ack);
  REQUIRE(encoded_ack.size() == 2);
  const auto decoded_ack = pspstudio::protocol::decode_ack(encoded_ack);
  REQUIRE(decoded_ack.has_value());
  CHECK(decoded_ack->status == 0x0006);
  CHECK_FALSE(pspstudio::protocol::decode_ack(std::span<const std::byte>()).has_value());

  ErrorPayload error;
  error.code = 0x0002;
  error.detail = "bad frame";
  const auto encoded_error = pspstudio::protocol::encode_error(error);
  const auto decoded_error = pspstudio::protocol::decode_error(encoded_error);
  REQUIRE(decoded_error.has_value());
  CHECK(decoded_error->code == 0x0002);
  CHECK(decoded_error->detail == "bad frame");

  auto truncated = encoded_error;
  truncated.pop_back();
  CHECK_FALSE(pspstudio::protocol::decode_error(truncated).has_value());
}
