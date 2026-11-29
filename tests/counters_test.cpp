#include <doctest/doctest.h>

#include <cstdint>
#include <string>

#include "pspstudio/counters/counters.hpp"

using pspstudio::counters::Entry;
using pspstudio::counters::Table;

TEST_CASE("counters: parses one function per line") {
  const Table table = pspstudio::counters::parse(
      "# name calls ticks_us\n"
      "hot_loop 8240 310000\n"
      "\n"
      "light_loop 32960 41000\n");

  REQUIRE(table.malformed == 0);
  REQUIRE(table.entries.size() == 2);
  CHECK(table.entries[0].name == "hot_loop");
  CHECK(table.entries[0].calls == 8240u);
  CHECK(table.entries[0].ticks_us == 310000u);
  CHECK(table.entries[1].name == "light_loop");
  CHECK(table.entries[1].calls == 32960u);
}

TEST_CASE("counters: malformed lines are counted, not dropped") {
  const Table table = pspstudio::counters::parse(
      "hot_loop 8240\n"
      "light_loop 32960 41000\n"
      "broken x y\n"
      "zero 0 0\n");

  CHECK(table.malformed == 2);
  REQUIRE(table.entries.size() == 2);
  CHECK(table.entries[1].name == "zero");
}

TEST_CASE("counters: ranks by cost, not by call count") {
  Table table;
  table.entries = {Entry{"light_loop", 32960, 41000}, Entry{"hot_loop", 8240, 310000}};

  const auto ranked = pspstudio::counters::rank(table);
  REQUIRE(ranked.size() == 2);
  CHECK(ranked[0].name == "hot_loop");
  CHECK(ranked[1].name == "light_loop");
}

TEST_CASE("counters: equal ticks rank by name so runs agree") {
  Table table;
  table.entries = {Entry{"zeta", 1, 500}, Entry{"alpha", 2, 500}};

  const auto ranked = pspstudio::counters::rank(table);
  CHECK(ranked[0].name == "alpha");
  CHECK(ranked[1].name == "zeta");
}

TEST_CASE("counters: format reports per-call time and malformed count") {
  Table table;
  table.entries = {Entry{"hot_loop", 8240, 310000}};
  table.malformed = 1;

  const std::string text = pspstudio::counters::format(table, pspstudio::counters::rank(table));
  CHECK(text.find("1 malformed lines") != std::string::npos);
  CHECK(text.find("hot_loop") != std::string::npos);
  CHECK(text.find("us_per_call=37.62") != std::string::npos);
}
