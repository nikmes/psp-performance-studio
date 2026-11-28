#pragma once

#include <string>
#include <string_view>

#ifndef PSPSTUDIO_TARGET
#define PSPSTUDIO_TARGET "unknown"
#endif

namespace pspstudio {

inline constexpr std::string_view kVersion = "0.1.0";
inline constexpr std::string_view kTarget = PSPSTUDIO_TARGET;

std::string version_string();

}  // namespace pspstudio
