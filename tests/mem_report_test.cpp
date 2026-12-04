#include <doctest/doctest.h>

#include <string>

#include "pspstudio/mem/report.hpp"

using pspstudio::mem::find;
using pspstudio::mem::is_done;
using pspstudio::mem::number_or;
using pspstudio::mem::parse_report;

TEST_CASE("a report parses key=value lines and detects completion") {
  const auto report = parse_report(
      "module=memmap\n"
      "context=module\n"
      "free_before=786432\n"
      "done=1\n");

  CHECK(report.malformed == 0);
  CHECK(report.duplicates == 0);
  CHECK(is_done(report));
  REQUIRE(find(report, "context") != nullptr);
  CHECK(*find(report, "context") == "module");
  CHECK(number_or(report, "free_before", 0) == 786432);
}

TEST_CASE("malformed and duplicate lines are counted, not dropped") {
  const auto report = parse_report(
      "free_before=1\n"
      "free_before=2\n"
      "no equals sign\n"
      "=value-without-key\n"
      "done=1\n");

  CHECK(report.malformed == 2);
  CHECK(report.duplicates == 1);
  CHECK(number_or(report, "free_before", 0) == 2);  // last value wins
}

TEST_CASE("a torn write is visible through the missing done marker") {
  const auto report = parse_report("module=memmap\nfree_before=786432\n");
  CHECK_FALSE(is_done(report));
}

TEST_CASE("non-numeric values fall back instead of throwing") {
  const auto report = parse_report("largest_ok=not_a_number\n");
  CHECK(number_or(report, "largest_ok", 7) == 7);
  CHECK(number_or(report, "absent", 9) == 9);
}

TEST_CASE("comments and blank lines are ignored") {
  const auto report = parse_report("# a comment\n\nfree_after=4\r\n");
  CHECK(report.malformed == 0);
  CHECK(number_or(report, "free_after", 0) == 4);
}
