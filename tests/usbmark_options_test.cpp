#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "options.hpp"

namespace {

using pspstudio::usbmark::Direction;
using pspstudio::usbmark::ParseStatus;

pspstudio::usbmark::ParseResult parse_args(const std::vector<std::string_view>& args) {
  return pspstudio::usbmark::parse(args);
}

std::vector<std::string_view> contract_args() {
  return {"--device", "psp-street", "--direction", "read", "--block", "64K",
          "--duration", "30s",     "--repeats", "3",       "--output", "results/street.json"};
}

}  // namespace

TEST_CASE("the documented contract command parses") {
  const auto result = parse_args(contract_args());
  REQUIRE(result.status == ParseStatus::ok);
  CHECK(result.options.device == "psp-street");
  CHECK(result.options.port == 10000);
  CHECK(result.options.direction == Direction::read);
  CHECK(result.options.block_bytes == 64 * 1024);
  CHECK(result.options.duration.count() == 30000);
  CHECK(result.options.repeats == 3);
  CHECK(result.options.output == "results/street.json");
}

TEST_CASE("the device label selects its PSPLink port") {
  CHECK(parse_args({"--device", "psp-street"}).options.port == 10000);
  CHECK(parse_args({"--device", "psp-1000"}).options.port == 11000);
  CHECK(parse_args({"--device", "psp-1000", "--port", "11001"}).options.port == 11001);
}

TEST_CASE("an unlisted device needs an explicit port") {
  const auto result = parse_args({"--device", "psp-go"});
  CHECK(result.status == ParseStatus::error);
  CHECK(result.error.find("--port") != std::string::npos);
  CHECK(parse_args({"--device", "psp-go", "--port", "12000"}).status == ParseStatus::ok);
}

TEST_CASE("sizes accept binary suffixes") {
  using pspstudio::usbmark::parse_size;
  CHECK(parse_size("4096") == 4096u);
  CHECK(parse_size("4K") == 4096u);
  CHECK(parse_size("4KiB") == 4096u);
  CHECK(parse_size("1M") == 1024u * 1024u);
  CHECK(parse_size("1MiB") == 1024u * 1024u);
  CHECK_FALSE(parse_size(""));
  CHECK_FALSE(parse_size("K"));
  CHECK_FALSE(parse_size("4KB4"));
}

TEST_CASE("durations accept seconds and milliseconds") {
  using pspstudio::usbmark::parse_duration;
  CHECK(parse_duration("30s")->count() == 30000);
  CHECK(parse_duration("500ms")->count() == 500);
  CHECK_FALSE(parse_duration("30"));
  CHECK_FALSE(parse_duration("30m"));
  CHECK_FALSE(parse_duration("s"));
}

TEST_CASE("invalid block sizes are rejected, not clamped") {
  for (const std::string_view block : {"512", "3K", "2M", "0"}) {
    const auto result = parse_args({"--device", "psp-street", "--block", block});
    CHECK(result.status == ParseStatus::error);
    CHECK(result.error.find("power of two") != std::string::npos);
  }
}

TEST_CASE("a single run is refused") {
  const auto result = parse_args({"--device", "psp-street", "--repeats", "1"});
  CHECK(result.status == ParseStatus::error);
  CHECK(result.error.find("at least 3") != std::string::npos);
}

TEST_CASE("short durations are refused so startup is excluded") {
  const auto result = parse_args({"--device", "psp-street", "--duration", "200ms"});
  CHECK(result.status == ParseStatus::error);
}

TEST_CASE("unknown options name the offender") {
  const auto result = parse_args({"--device", "psp-street", "--turbo", "1"});
  CHECK(result.status == ParseStatus::error);
  CHECK(result.error.find("--turbo") != std::string::npos);
}

TEST_CASE("a flag without a value is an error, not a crash") {
  const auto result = parse_args({"--device"});
  CHECK(result.status == ParseStatus::error);
  CHECK(result.error.find("--device") != std::string::npos);
}

TEST_CASE("help wins over validation") {
  CHECK(parse_args({"--help"}).status == ParseStatus::help);
  CHECK(parse_args({"--device", "psp-street", "-h"}).status == ParseStatus::help);
}
