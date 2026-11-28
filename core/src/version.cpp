#include "pspstudio/version.hpp"

namespace pspstudio {

std::string version_string() {
  return std::string(kVersion) + " (" + std::string(kTarget) + ")";
}

}  // namespace pspstudio
