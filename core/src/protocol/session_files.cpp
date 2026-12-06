#include "pspstudio/protocol/session_files.hpp"

#include <fstream>
#include <iterator>
#include <system_error>
#include <vector>

namespace pspstudio::protocol {
namespace {

namespace fs = std::filesystem;

bool read_bytes(const fs::path& path, std::vector<std::byte>& out) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return false;
  }
  const std::string raw{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  out.assign(reinterpret_cast<const std::byte*>(raw.data()),
             reinterpret_cast<const std::byte*>(raw.data()) + raw.size());
  return true;
}

bool read_text(const fs::path& path, std::string& out) {
  std::ifstream in(path);
  if (!in) {
    return false;
  }
  out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  if (!out.empty() && out.back() == '\n') {
    out.pop_back();
  }
  return true;
}

}  // namespace

SessionLoad load_session_identity(const fs::path& dir, SessionIdentity& out) {
  SessionLoad result;

  std::string agent_error;
  if (read_text(dir / kSessionErrorFile, agent_error)) {
    result.code = "agent-error";
    result.detail = agent_error.empty() ? "session-error.txt is present but empty"
                                        : agent_error;
    return result;
  }

  std::vector<std::byte> ack_bytes;
  if (!read_bytes(dir / kHelloAckFile, ack_bytes)) {
    result.code = "hello-ack-missing";
    result.detail = "no hello-ack.bin in " + dir.string() + "; the agent did not answer";
    return result;
  }
  const auto ack = decode_hello_ack(std::span<const std::byte>(ack_bytes));
  if (!ack.has_value()) {
    result.code = "hello-ack-invalid";
    result.detail = "hello-ack.bin in " + dir.string() + " is not a HELLO_ACK (" +
                    std::to_string(ack_bytes.size()) + " bytes)";
    return result;
  }

  std::vector<std::byte> caps_bytes;
  if (!read_bytes(dir / kCapsFile, caps_bytes)) {
    result.code = "caps-missing";
    result.detail = "no caps.bin in " + dir.string();
    return result;
  }
  const auto caps = decode_caps(std::span<const std::byte>(caps_bytes));
  if (!caps.has_value()) {
    result.code = "caps-invalid";
    result.detail = "caps.bin in " + dir.string() + " is not a CAPS payload (" +
                    std::to_string(caps_bytes.size()) + " bytes)";
    return result;
  }

  out.ack = *ack;
  out.caps = *caps;
  result.ok = true;
  return result;
}

bool write_hello_request(const fs::path& dir, const Hello& hello, std::string& error) {
  std::error_code ec;
  fs::create_directories(dir, ec);
  if (ec) {
    error = "cannot create " + dir.string() + ": " + ec.message();
    return false;
  }
  const auto bytes = encode_hello(hello);
  const fs::path path = dir / kHelloFile;
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) {
    error = "cannot write " + path.string();
    return false;
  }
  out.write(reinterpret_cast<const char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()));
  if (!out) {
    error = "short write to " + path.string();
    return false;
  }
  return true;
}

std::string_view device_type_name(std::uint16_t device_type) {
  switch (device_type) {
    case kDeviceTypePsp:
      return "psp";
    case kDeviceTypeVita:
      return "vita";
    default:
      return "unknown";
  }
}

bool parse_device_request(std::string_view text, std::uint16_t& out) {
  if (text == "auto") {
    out = kDeviceTypeUnknown;
    return true;
  }
  if (text == "psp") {
    out = kDeviceTypePsp;
    return true;
  }
  if (text == "vita") {
    out = kDeviceTypeVita;
    return true;
  }
  return false;
}

std::string check_requested_device(std::uint16_t requested, std::uint16_t actual) {
  if (requested == kDeviceTypeUnknown) {
    if (actual == kDeviceTypePsp || actual == kDeviceTypeVita) {
      return {};
    }
    return "device-unknown: session reports device_type=" + std::to_string(actual) +
           "; expected 1 (psp) or 2 (vita)";
  }
  if (actual == requested) {
    return {};
  }
  return "device-mismatch: session reports " + std::string(device_type_name(actual)) + " (" +
         std::to_string(actual) + "), --device " + std::string(device_type_name(requested)) +
         " requested (" + std::to_string(requested) + ")";
}

}  // namespace pspstudio::protocol
