#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "pspstudio/protocol/payload.hpp"

namespace {

using pspstudio::protocol::DropReport;
using pspstudio::protocol::Sample;
using pspstudio::protocol::StreamInfo;
using pspstudio::protocol::TelemetryBatch;

Sample make_sample(std::uint32_t seq, std::uint64_t ts, std::size_t payload) {
  Sample sample;
  sample.device_ts_us = ts;
  sample.seq = seq;
  sample.quality = 3;
  sample.provenance = 2;
  sample.payload.assign(payload, std::byte{0x5A});
  return sample;
}

}  // namespace

TEST_CASE("stream info round-trips with its name") {
  StreamInfo info;
  info.stream_id = 7;
  info.metric_id = 0x0001'0002;
  info.source_id = 2;
  info.unit = pspstudio::protocol::Unit::bytes;
  info.value_type = pspstudio::protocol::ValueType::u32;
  info.nominal_rate_hz = 60;
  info.provenance = 1;
  info.method_id = 42;
  info.name = "mem.main_free";

  const auto encoded = pspstudio::protocol::encode_stream_info(info);
  REQUIRE(encoded.size() == 21 + info.name.size());
  const auto decoded = pspstudio::protocol::decode_stream_info(encoded);
  REQUIRE(decoded.has_value());
  CHECK(decoded->stream_id == 7);
  CHECK(decoded->metric_id == 0x0001'0002);
  CHECK(decoded->unit == pspstudio::protocol::Unit::bytes);
  CHECK(decoded->nominal_rate_hz == 60);
  CHECK(decoded->name == "mem.main_free");
}

TEST_CASE("stream info rejects a truncated or inconsistent name length") {
  StreamInfo info;
  info.stream_id = 1;
  info.name = "counter";
  auto encoded = pspstudio::protocol::encode_stream_info(info);

  auto truncated = encoded;
  truncated.pop_back();
  CHECK_FALSE(pspstudio::protocol::decode_stream_info(truncated).has_value());

  auto zero_stream = encoded;
  zero_stream[0] = std::byte{0};
  zero_stream[1] = std::byte{0};
  CHECK_FALSE(pspstudio::protocol::decode_stream_info(zero_stream).has_value());

  CHECK_FALSE(pspstudio::protocol::decode_stream_info(std::span<const std::byte>())
                  .has_value());
}

TEST_CASE("a fixed-size telemetry batch round-trips and omits per-sample lengths") {
  TelemetryBatch batch;
  batch.samples.push_back(make_sample(1, 1000, 4));
  batch.samples.push_back(make_sample(2, 2000, 4));
  batch.samples.push_back(make_sample(3, 3000, 4));

  const auto encoded = pspstudio::protocol::encode_telemetry(batch);
  REQUIRE(encoded.size() == 4 + 3 * (14 + 4));
  CHECK(static_cast<std::uint8_t>(encoded[3]) == 0);

  const auto decoded = pspstudio::protocol::decode_telemetry(encoded);
  REQUIRE(decoded.has_value());
  REQUIRE(decoded->samples.size() == 3);
  CHECK(decoded->samples[1].seq == 2);
  CHECK(decoded->samples[1].device_ts_us == 2000);
  CHECK(decoded->samples[0].payload.size() == 4);
  CHECK(decoded->samples[0].quality == 3);
  CHECK(decoded->samples[0].provenance == 2);
}

TEST_CASE("a variable-size telemetry batch carries per-sample lengths") {
  TelemetryBatch batch;
  batch.samples.push_back(make_sample(1, 10, 2));
  batch.samples.push_back(make_sample(2, 20, 5));

  const auto encoded = pspstudio::protocol::encode_telemetry(batch);
  REQUIRE(!encoded.empty());
  CHECK(static_cast<std::uint8_t>(encoded[3]) == 0);
  const auto decoded = pspstudio::protocol::decode_telemetry(encoded);
  REQUIRE(decoded.has_value());
  REQUIRE(decoded->samples.size() == 2);
  CHECK(decoded->samples[0].payload.size() == 2);
  CHECK(decoded->samples[1].payload.size() == 5);

  TelemetryBatch empty_payloads;
  empty_payloads.samples.push_back(make_sample(1, 1, 0));
  empty_payloads.samples.push_back(make_sample(2, 2, 0));
  const auto empty_encoded = pspstudio::protocol::encode_telemetry(empty_payloads);
  const auto empty_decoded = pspstudio::protocol::decode_telemetry(empty_encoded);
  REQUIRE(empty_decoded.has_value());
  CHECK(empty_decoded->samples.size() == 2);
  CHECK(empty_decoded->samples[0].payload.empty());
}

TEST_CASE("a telemetry batch that would exceed the payload limit is refused") {
  TelemetryBatch batch;
  for (int i = 0; i < 2200; ++i) {
    batch.samples.push_back(make_sample(static_cast<std::uint32_t>(i), i, 16));
  }
  CHECK(pspstudio::protocol::encode_telemetry(batch).empty());
}

TEST_CASE("a truncated telemetry batch is rejected, not partially decoded") {
  TelemetryBatch batch;
  batch.samples.push_back(make_sample(1, 10, 4));
  batch.samples.push_back(make_sample(2, 20, 4));
  auto encoded = pspstudio::protocol::encode_telemetry(batch);
  encoded.pop_back();
  CHECK_FALSE(pspstudio::protocol::decode_telemetry(encoded).has_value());

  // Trailing bytes are also a mismatch, not something to ignore.
  auto padded = pspstudio::protocol::encode_telemetry(batch);
  padded.push_back(std::byte{0});
  CHECK_FALSE(pspstudio::protocol::decode_telemetry(padded).has_value());
}

TEST_CASE("a drop report round-trips and has a fixed size") {
  DropReport report;
  report.stream_id = 3;
  report.first_missing_seq = 1234;
  report.count = 5;
  report.reason = 2;

  const auto encoded = pspstudio::protocol::encode_drop_report(report);
  CHECK(encoded.size() == 11);
  const auto decoded = pspstudio::protocol::decode_drop_report(encoded);
  REQUIRE(decoded.has_value());
  CHECK(decoded->stream_id == 3);
  CHECK(decoded->first_missing_seq == 1234);
  CHECK(decoded->count == 5);
  CHECK(decoded->reason == 2);

  auto short_report = encoded;
  short_report.pop_back();
  CHECK_FALSE(pspstudio::protocol::decode_drop_report(short_report).has_value());
}
