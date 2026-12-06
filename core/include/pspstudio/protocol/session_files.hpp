#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

#include "pspstudio/protocol/handshake.hpp"

namespace pspstudio::protocol {

/// File names of the session handshake on the target's file channel.
inline constexpr const char* kHelloFile = "hello.bin";
inline constexpr const char* kHelloAckFile = "hello-ack.bin";
inline constexpr const char* kCapsFile = "caps.bin";
inline constexpr const char* kIdentityTextFile = "identity.txt";
inline constexpr const char* kSessionErrorFile = "session-error.txt";

struct SessionIdentity {
  HelloAck ack;
  Caps caps;
};

/// Result of reading a session directory. A failure carries a named code the
/// CLI prints verbatim: `agent-error`, `hello-ack-missing`, `hello-ack-invalid`,
/// `caps-missing`, `caps-invalid`.
struct SessionLoad {
  bool ok = false;
  std::string code;
  std::string detail;
};

/// Reads `hello-ack.bin` and `caps.bin` from `dir`. A present
/// `session-error.txt` wins over the answer files: the agent failed closed and
/// the host must not read a stale ack as a fresh one.
SessionLoad load_session_identity(const std::filesystem::path& dir, SessionIdentity& out);

/// Writes `hello.bin` (the HELLO payload only, no framing) into `dir`,
/// creating the directory when needed.
bool write_hello_request(const std::filesystem::path& dir, const Hello& hello, std::string& error);

std::string_view device_type_name(std::uint16_t device_type);

/// Parses the `--device` value: `auto` (any known type), `psp`, `vita`.
bool parse_device_request(std::string_view text, std::uint16_t& out);

/// Empty when the session satisfies the request. `requested == kDeviceTypeUnknown`
/// means auto: any known device type passes, an unknown one does not, so a
/// broken agent is never read as a PSP.
std::string check_requested_device(std::uint16_t requested, std::uint16_t actual);

}  // namespace pspstudio::protocol
