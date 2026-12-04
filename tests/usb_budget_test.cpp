#include <doctest/doctest.h>

#include "pspstudio/analysis/usb.hpp"

using pspstudio::analysis::transfer_budget;

TEST_CASE("transfer budget is arithmetic on a dated rate") {
  // 27 MiB/s, 19118 bytes: 0.675 ms, 4.04% of a 16.7 ms frame (Sprint 11).
  const auto budget = transfer_budget(19118, 27.0);
  CHECK(budget.transfer_ms > 0.67);
  CHECK(budget.transfer_ms < 0.68);
  CHECK(budget.percent_of_frame > 4.0);
  CHECK(budget.percent_of_frame < 4.1);
}

TEST_CASE("a zero rate yields an empty budget, not a divide by zero") {
  const auto budget = transfer_budget(1000, 0.0);
  CHECK(budget.transfer_ms == 0.0);
  CHECK(budget.percent_of_frame == 0.0);
}
