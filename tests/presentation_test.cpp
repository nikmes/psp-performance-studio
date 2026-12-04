#include <doctest/doctest.h>

#include <cstdint>
#include <string>

#include "pspstudio/ui/presentation.hpp"

using pspstudio::ui::format_bytes;
using pspstudio::ui::format_number;
using pspstudio::ui::format_ratio;
using pspstudio::ui::format_us;
using pspstudio::ui::Freshness;
using pspstudio::ui::Metric;
using pspstudio::ui::Provenance;
using pspstudio::ui::to_string;

TEST_CASE("every provenance state has a stable name") {
  CHECK(std::string(to_string(Provenance::measured)) == "measured");
  CHECK(std::string(to_string(Provenance::derived)) == "derived");
  CHECK(std::string(to_string(Provenance::documented)) == "documented");
  CHECK(std::string(to_string(Provenance::synthetic)) == "synthetic");
  CHECK(std::string(to_string(Provenance::unavailable)) == "unavailable");
  CHECK(std::string(to_string(Provenance::stale)) == "stale");
}

TEST_CASE("formatting is fixed so two front ends cannot disagree") {
  CHECK(format_number(0) == "0");
  CHECK(format_number(16682) == "16682");
  CHECK(format_us(35) == "35 us");
  CHECK(format_bytes(768) == "768 B");
  CHECK(format_bytes(1536) == "1.5 KiB");
  CHECK(format_bytes(2u * 1024u * 1024u) == "2.00 MiB");
  CHECK(format_ratio(1.0) == "1.000");
}

TEST_CASE("staleness is a threshold, not a label") {
  Freshness fresh;
  fresh.captured_ms = 1000;
  fresh.stale_after_ms = 500;
  CHECK_FALSE(fresh.is_stale(1499));
  CHECK_FALSE(fresh.is_stale(1500));  // exactly at the threshold is not stale
  CHECK(fresh.is_stale(1501));
  CHECK(fresh.age_ms(1501) == 501);

  Freshness never;
  never.captured_ms = 1000;
  never.stale_after_ms = 0;
  CHECK_FALSE(never.is_stale(999999));
}

TEST_CASE("an unavailable metric carries a reason and no number") {
  Metric metric;
  metric.provenance = Provenance::unavailable;
  metric.reason = "no API exposes Media Engine memory";
  CHECK_FALSE(metric.number.has_value());
  CHECK(metric.text.empty());
  CHECK(metric.reason.find("Media Engine") != std::string::npos);
}
