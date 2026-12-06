#include <doctest/doctest.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "pspstudio/protocol/handshake.hpp"
#include "pspstudio/protocol/session_files.hpp"

namespace {

namespace fs = std::filesystem;
using namespace pspstudio::protocol;

fs::path fixture_dir() {
  return fs::path(TEST_VITA_FIXTURE_DIR);
}

fs::path temp_dir(const std::string& name) {
  const auto dir = fs::temp_directory_path() / ("pspstudio-session-" + name);
  fs::remove_all(dir);
  fs::create_directories(dir);
  return dir;
}

void copy_fixture(const char* name, const fs::path& dir) {
  fs::copy_file(fixture_dir() / name, dir / name);
}

void write_bytes(const fs::path& path, const std::vector<std::byte>& bytes) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out.write(reinterpret_cast<const char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()));
}

std::vector<std::byte> read_bytes(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  const std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  return std::vector<std::byte>(reinterpret_cast<const std::byte*>(raw.data()),
                                reinterpret_cast<const std::byte*>(raw.data()) + raw.size());
}

}  // namespace

TEST_CASE("session files recorded on the Vita decode to the reported identity") {
  SessionIdentity session;
  const auto load = load_session_identity(fixture_dir(), session);
  REQUIRE_MESSAGE(load.ok, load.code << ": " << load.detail);

  CHECK(session.ack.version_major == 1);
  CHECK(session.ack.version_minor == 1);
  CHECK(session.ack.host_nonce == 0);
  CHECK(session.ack.device_type == kDeviceTypeVita);
  CHECK(session.ack.backend_version == 0x00010000u);
  CHECK(session.ack.model == "PS Vita");
  CHECK(session.ack.firmware == "3.70");

  CHECK(session.caps.features == (capability::kStreamingTelemetry | capability::kEvents |
                                  capability::kCrashFlush));
  CHECK(session.caps.metric_registry_version == 0);
  CHECK(session.caps.max_control_payload == 4096);
  CHECK(session.caps.max_telemetry_payload == 65536);
  CHECK(session.caps.ring_bytes == 0);
}

TEST_CASE("a missing hello-ack is a named error, not a default identity") {
  const auto dir = temp_dir("ack-missing");
  copy_fixture(kCapsFile, dir);

  SessionIdentity session;
  const auto load = load_session_identity(dir, session);
  CHECK_FALSE(load.ok);
  CHECK(load.code == "hello-ack-missing");
  CHECK(load.detail.find("hello-ack.bin") != std::string::npos);
}

TEST_CASE("a truncated hello-ack is rejected") {
  const auto dir = temp_dir("ack-invalid");
  write_bytes(dir / kHelloAckFile, {std::byte{0x01}, std::byte{0x01}, std::byte{0x00}});
  copy_fixture(kCapsFile, dir);

  SessionIdentity session;
  const auto load = load_session_identity(dir, session);
  CHECK_FALSE(load.ok);
  CHECK(load.code == "hello-ack-invalid");
}

TEST_CASE("a missing caps file is a named error") {
  const auto dir = temp_dir("caps-missing");
  copy_fixture(kHelloAckFile, dir);

  SessionIdentity session;
  const auto load = load_session_identity(dir, session);
  CHECK_FALSE(load.ok);
  CHECK(load.code == "caps-missing");
}

TEST_CASE("session-error.txt wins over a stale answer") {
  const auto dir = temp_dir("agent-error");
  copy_fixture(kHelloAckFile, dir);
  copy_fixture(kCapsFile, dir);
  const std::string detail = "code=hello-missing\ndetail=no hello.bin in session\n";
  std::ofstream(dir / kSessionErrorFile) << detail;

  SessionIdentity session;
  const auto load = load_session_identity(dir, session);
  CHECK_FALSE(load.ok);
  CHECK(load.code == "agent-error");
  CHECK(load.detail.find("hello-missing") != std::string::npos);
}

TEST_CASE("--device accepts the matching type and rejects a mismatch") {
  CHECK(check_requested_device(kDeviceTypeUnknown, kDeviceTypeVita).empty());
  CHECK(check_requested_device(kDeviceTypeUnknown, kDeviceTypePsp).empty());
  CHECK(check_requested_device(kDeviceTypeVita, kDeviceTypeVita).empty());
  CHECK(check_requested_device(kDeviceTypePsp, kDeviceTypePsp).empty());

  const auto mismatch = check_requested_device(kDeviceTypePsp, kDeviceTypeVita);
  CHECK(mismatch.rfind("device-mismatch:", 0) == 0);
  CHECK(mismatch.find("vita (2)") != std::string::npos);
  CHECK(mismatch.find("--device psp") != std::string::npos);

  const auto unknown = check_requested_device(kDeviceTypeUnknown, 7);
  CHECK(unknown.rfind("device-unknown:", 0) == 0);
}

TEST_CASE("--device values parse") {
  std::uint16_t device = 99;
  REQUIRE(parse_device_request("auto", device));
  CHECK(device == kDeviceTypeUnknown);
  REQUIRE(parse_device_request("psp", device));
  CHECK(device == kDeviceTypePsp);
  REQUIRE(parse_device_request("vita", device));
  CHECK(device == kDeviceTypeVita);
  CHECK_FALSE(parse_device_request("vita3k", device));
}

TEST_CASE("hello.bin round-trips through the request writer") {
  const auto dir = temp_dir("hello-request");
  Hello hello;
  hello.version_major = 1;
  hello.version_minor = 1;
  hello.host_nonce = 0xBEEF;

  std::string error;
  REQUIRE_MESSAGE(write_hello_request(dir, hello, error), error);

  const auto bytes = read_bytes(dir / kHelloFile);
  REQUIRE(bytes.size() == 6);
  const auto decoded = decode_hello(std::span<const std::byte>(bytes));
  REQUIRE(decoded.has_value());
  CHECK(decoded->host_nonce == 0xBEEF);
  CHECK(decoded->version_minor == 1);
}
