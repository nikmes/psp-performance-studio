#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <string>

#include "pspstudio/version.hpp"

TEST_CASE("version reports a non-empty target") {
  CHECK_FALSE(pspstudio::kVersion.empty());
  CHECK_FALSE(pspstudio::kTarget.empty());
  CHECK(pspstudio::version_string().find("0.1.0") != std::string::npos);
  CHECK(pspstudio::version_string().find(std::string(pspstudio::kTarget)) !=
        std::string::npos);
}
