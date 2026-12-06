/* Session handshake for the Vita agent.
 *
 * The transport is a file channel (ADR-0021): the host drops hello.bin into
 * ux0:data/pspstudio/session/, launches the agent, and reads back the files
 * written here. Nothing is inferred: a missing or malformed request produces
 * session-error.txt with a named code instead of a default identity. */

#include "pspstudio/protocol/handshake.hpp"

#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/sysmem.h>

#include <cstddef>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#ifndef PSPSTUDIO_AGENT_BACKEND_VERSION
#define PSPSTUDIO_AGENT_BACKEND_VERSION 0x00010000u
#endif

namespace {

namespace protocol = pspstudio::protocol;

constexpr const char* kSessionDir = "ux0:data/pspstudio/session";

std::string session_path(const char* name) {
    std::string path = kSessionDir;
    path += '/';
    path += name;
    return path;
}

bool write_bytes(const std::string& path, std::span<const std::byte> bytes) {
    const SceUID fd = sceIoOpen(path.c_str(), SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (fd < 0) {
        return false;
    }
    std::size_t written = 0;
    bool ok = true;
    while (written < bytes.size()) {
        const int n = sceIoWrite(fd, bytes.data() + written,
                                 static_cast<SceSize>(bytes.size() - written));
        if (n <= 0) {
            ok = false;
            break;
        }
        written += static_cast<std::size_t>(n);
    }
    sceIoClose(fd);
    return ok;
}

bool write_text(const std::string& path, std::string_view text) {
    return write_bytes(path, std::span<const std::byte>(
                                 reinterpret_cast<const std::byte*>(text.data()), text.size()));
}

/// Reads at most 64 bytes: a HELLO is 6 and anything larger is malformed.
std::optional<std::vector<std::byte>> read_small_file(const std::string& path) {
    const SceUID fd = sceIoOpen(path.c_str(), SCE_O_RDONLY, 0);
    if (fd < 0) {
        return std::nullopt;
    }
    std::vector<std::byte> bytes(64);
    const int n = sceIoRead(fd, bytes.data(), static_cast<SceSize>(bytes.size()));
    sceIoClose(fd);
    if (n < 0) {
        return std::nullopt;
    }
    bytes.resize(static_cast<std::size_t>(n));
    return bytes;
}

std::string model_name(int model) {
    switch (model) {
        case SCE_KERNEL_MODEL_VITA:
            return "PS Vita";
        case SCE_KERNEL_MODEL_VITATV:
            return "PS TV";
        default: {
            char text[32];
            std::snprintf(text, sizeof(text), "unknown 0x%08X", static_cast<unsigned>(model));
            return text;
        }
    }
}

std::string hex64(std::uint64_t value) {
    char text[24];
    std::snprintf(text, sizeof(text), "0x%016llX", static_cast<unsigned long long>(value));
    return text;
}

std::string hex32(std::uint32_t value) {
    char text[16];
    std::snprintf(text, sizeof(text), "0x%08X", static_cast<unsigned>(value));
    return text;
}

void remove_outputs() {
    sceIoRemove(session_path("hello-ack.bin").c_str());
    sceIoRemove(session_path("caps.bin").c_str());
    sceIoRemove(session_path("identity.txt").c_str());
}

void write_error(const char* code, const std::string& detail) {
    remove_outputs();
    std::string text = "code=";
    text += code;
    text += "\ndetail=";
    text += detail;
    text += '\n';
    write_text(session_path("session-error.txt"), text);
}

}  // namespace

extern "C" int pspstudio_write_session(void) {
    sceIoMkdir("ux0:data/pspstudio", 0777);
    sceIoMkdir(kSessionDir, 0777);

    const std::string hello_path = session_path("hello.bin");
    sceIoRemove(session_path("session-error.txt").c_str());
    remove_outputs();

    const auto request = read_small_file(hello_path);
    if (!request.has_value()) {
        write_error("hello-missing",
                    "no hello.bin in ux0:data/pspstudio/session; the host must write it before launch");
        return 1;
    }

    const auto hello = protocol::decode_hello(std::span<const std::byte>(*request));
    if (!hello.has_value()) {
        write_error("hello-invalid",
                    "hello.bin is not a HELLO payload (expected 6 bytes, version_major != 0); got " +
                        std::to_string(request->size()) + " bytes");
        return 2;
    }

    const int model = sceKernelGetModel();
    const int model_code = model;
    const std::string model_text = model_name(model);

    SceKernelSystemSwVersion version;
    version.size = sizeof(version);
    const int version_rc = sceKernelGetSystemSwVersion(&version);
    const std::string firmware = version_rc >= 0 ? std::string(version.versionString) : std::string();

    protocol::HelloAck ack;
    ack.version_major = hello->version_major;
    ack.version_minor = hello->version_minor;
    ack.host_nonce = hello->host_nonce;
    ack.device_type = protocol::kDeviceTypeVita;
    ack.backend_version = PSPSTUDIO_AGENT_BACKEND_VERSION;
    ack.model = model_text;
    ack.firmware = firmware;

    protocol::Caps caps;
    caps.features = protocol::capability::kStreamingTelemetry |
                    protocol::capability::kEvents | protocol::capability::kCrashFlush;
    caps.metric_registry_version = 0;
    caps.max_control_payload = 4096;
    caps.max_telemetry_payload = 64 * 1024;
    caps.ring_bytes = 0;

    const auto ack_bytes = protocol::encode_hello_ack(ack);
    const auto caps_bytes = protocol::encode_caps(caps);

    std::string identity;
    identity += "device_type=" + std::to_string(ack.device_type) + "\n";
    identity += "model=" + model_text + "\n";
    identity += "model_code=" + hex32(static_cast<std::uint32_t>(model_code)) + "\n";
    identity += "firmware=" + firmware + "\n";
    identity += "firmware_rc=" + hex32(static_cast<std::uint32_t>(version_rc)) + "\n";
    identity += "backend_version=" + hex32(ack.backend_version) + "\n";
    identity += "caps_features=" + hex64(caps.features) + "\n";
    identity += "metric_registry_version=" + std::to_string(caps.metric_registry_version) + "\n";
    identity += "handshake_version=" + std::to_string(ack.version_major) + "." +
                std::to_string(ack.version_minor) + "\n";
    identity += "host_nonce=" + std::to_string(ack.host_nonce) + "\n";

    if (!write_bytes(session_path("hello-ack.bin"), ack_bytes) ||
        !write_bytes(session_path("caps.bin"), caps_bytes) ||
        !write_text(session_path("identity.txt"), identity)) {
        write_error("write-failed", "could not write the session files under " + std::string(kSessionDir));
        return 3;
    }
    return 0;
}
