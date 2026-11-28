#pragma once

#include <cstdint>
#include <span>
#include <cstddef>

namespace pspstudio::protocol {

/// CRC-32C (Castagnoli), reflected polynomial 0x82F63B78, initial value and
/// final XOR 0xFFFFFFFF. The ASCII string "123456789" yields 0xE3069283.
inline constexpr std::uint32_t kCrc32cCheck = 0xE3069283u;

std::uint32_t crc32c(std::span<const std::byte> data, std::uint32_t seed = 0);

}  // namespace pspstudio::protocol
