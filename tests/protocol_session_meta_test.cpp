#include <doctest/doctest.h>

#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "pspstudio/protocol/session_meta.hpp"

namespace {

using namespace pspstudio::protocol;

SessionMeta vita_meta() {
  SessionMeta meta;
  meta.version = 1;
  meta.device_type = kDeviceTypeVita;
  meta.backend_version = 0x00010000;
  meta.caps_features = capability::kStreamingTelemetry | capability::kEvents |
                       capability::kCrashFlush;
  meta.metric_registry_version = 0;
  meta.model = "PS Vita";
  meta.firmware = "3.70";
  return meta;
}

std::vector<std::byte> text_bytes(const std::string& text) {
  std::vector<std::byte> out;
  for (const char ch : text) {
    out.push_back(static_cast<std::byte>(ch));
  }
  return out;
}

}  // namespace

TEST_CASE("SESS round-trips every identity field") {
  const auto meta = vita_meta();
  const auto record = encode_session_meta_record(meta);
  REQUIRE(record.size() > 6);

  const auto decoded = find_session_meta(std::span<const std::byte>(record));
  REQUIRE(decoded.has_value());
  CHECK(decoded->version == 1);
  CHECK(decoded->device_type == kDeviceTypeVita);
  CHECK(decoded->backend_version == 0x00010000);
  CHECK(decoded->caps_features == meta.caps_features);
  CHECK(decoded->metric_registry_version == 0);
  CHECK(decoded->model == "PS Vita");
  CHECK(decoded->firmware == "3.70");
}

TEST_CASE("SESS is found after text lines in the metadata block") {
  auto metadata = text_bytes("source=frame_times\nframes=12\n");
  metadata = append_session_meta(metadata, vita_meta());

  const auto decoded = find_session_meta(std::span<const std::byte>(metadata));
  REQUIRE(decoded.has_value());
  CHECK(decoded->model == "PS Vita");

  // The text before the record is untouched.
  const std::string prefix(reinterpret_cast<const char*>(metadata.data()), 28);
  CHECK(prefix == "source=frame_times\nframes=12");
}

TEST_CASE("append adds the separating newline only when the text needs one") {
  auto without_newline = text_bytes("source=simulator");
  without_newline = append_session_meta(without_newline, vita_meta());
  CHECK(without_newline[16] == std::byte{'\n'});
  CHECK(without_newline[17] == std::byte{'S'});
  CHECK(find_session_meta(std::span<const std::byte>(without_newline)).has_value());

  auto with_newline = text_bytes("source=simulator\n");
  with_newline = append_session_meta(with_newline, vita_meta());
  CHECK(with_newline[17] == std::byte{'S'});
}

TEST_CASE("plain text without a SESS record has no identity") {
  const auto metadata = text_bytes("source=sampler\nrate_hz=500\n");
  CHECK_FALSE(find_session_meta(std::span<const std::byte>(metadata)).has_value());
}

TEST_CASE("a tagged but truncated record is ignored") {
  auto record = encode_session_meta_record(vita_meta());
  record.resize(record.size() - 3);
  CHECK_FALSE(find_session_meta(std::span<const std::byte>(record)).has_value());

  // A lying length must not read past the block.
  auto lying = encode_session_meta_record(vita_meta());
  lying[4] = std::byte{0xFF};
  lying[5] = std::byte{0xFF};
  CHECK_FALSE(find_session_meta(std::span<const std::byte>(lying)).has_value());
}

TEST_CASE("SESS carries the values reported by the agent") {
  SessionIdentity identity;
  identity.ack.device_type = kDeviceTypeVita;
  identity.ack.backend_version = 0x00010000;
  identity.ack.model = "PS Vita";
  identity.ack.firmware = "3.70";
  identity.caps.features = capability::kStreamingTelemetry;
  identity.caps.metric_registry_version = 2;

  const auto meta = session_meta_from_identity(identity);
  CHECK(meta.device_type == kDeviceTypeVita);
  CHECK(meta.backend_version == 0x00010000);
  CHECK(meta.model == "PS Vita");
  CHECK(meta.firmware == "3.70");
  CHECK(meta.caps_features == capability::kStreamingTelemetry);
  CHECK(meta.metric_registry_version == 2);
}
