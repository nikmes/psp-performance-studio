#include <doctest/doctest.h>

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "pspstudio/sim/simulator.hpp"
#include "pspstudio/trace/trace.hpp"

namespace {

using pspstudio::sim::Options;
using pspstudio::trace::Record;
using pspstudio::trace::RecordType;

std::uint64_t fold(const std::vector<Record>& records) {
  std::uint64_t hash = 1469598103934665603ull;
  for (const auto& record : records) {
    hash ^= static_cast<std::uint64_t>(record.seq);
    hash *= 1099511628211ull;
    hash ^= record.device_ts_us;
    hash *= 1099511628211ull;
    for (const std::byte value : record.payload) {
      hash ^= static_cast<std::uint8_t>(value);
      hash *= 1099511628211ull;
    }
  }
  return hash;
}

Options base_options() {
  Options options;
  options.duration_us = 2'000'000;
  options.rate_hz = 60;
  options.seed = 3;
  return options;
}

std::filesystem::path temp_path(const std::string& name) {
  const auto path = std::filesystem::temp_directory_path() / ("pspstudio-sim-" + name + ".psptrace");
  std::error_code ec;
  std::filesystem::remove(path, ec);
  return path;
}

}  // namespace

TEST_CASE("the same seed produces byte-identical records") {
  const auto first = pspstudio::sim::generate(base_options());
  const auto second = pspstudio::sim::generate(base_options());
  REQUIRE(first.size() == second.size());
  CHECK(fold(first) == fold(second));
  CHECK(first.front().type == RecordType::stream_info);
  CHECK(first.back().type == RecordType::sample);
}

TEST_CASE("a different seed produces different data") {
  auto other = base_options();
  other.seed = 4;
  CHECK(fold(pspstudio::sim::generate(base_options())) !=
        fold(pspstudio::sim::generate(other)));
}

TEST_CASE("drops appear as drop records and advance the sequence") {
  auto options = base_options();
  options.drop_every = 30;
  const auto records = pspstudio::sim::generate(options);

  std::size_t drops = 0;
  std::uint32_t previous = 0;
  for (const auto& record : records) {
    if (record.type == RecordType::drop) {
      ++drops;
      CHECK(record.payload.size() == 8);
    }
    if (record.type == RecordType::sample || record.type == RecordType::drop) {
      CHECK(record.seq > previous);
      previous = record.seq;
    }
  }
  CHECK(drops > 0);
}

TEST_CASE("a simulated capture round-trips through the trace and keeps its hash") {
  const auto path = temp_path("roundtrip");
  const auto records = pspstudio::sim::generate(base_options());

  {
    pspstudio::trace::Writer writer(path.string(), {}, 0, 0, 512);
    std::string error;
    REQUIRE(writer.open(error));
    for (const auto& record : records) {
      REQUIRE(writer.add(record, error));
    }
    REQUIRE(writer.finish(error));
    CHECK(writer.chunk_count() > 1);
  }

  std::string error;
  auto reader = pspstudio::trace::Reader::open(path.string(), error);
  REQUIRE(reader != nullptr);
  CHECK_FALSE(reader->info().partial);

  pspstudio::trace::Summary summary;
  REQUIRE(pspstudio::trace::summarize(*reader, summary, error));
  CHECK(summary.records == records.size());
  CHECK(summary.samples + summary.drops + 1 == records.size());
  CHECK(summary.streams == 1);

  // The same capture written twice yields the same content hash.
  const auto second_path = temp_path("roundtrip2");
  {
    pspstudio::trace::Writer writer(second_path.string(), {}, 0, 0, 512);
    REQUIRE(writer.open(error));
    for (const auto& record : records) {
      REQUIRE(writer.add(record, error));
    }
    REQUIRE(writer.finish(error));
  }
  auto second_reader = pspstudio::trace::Reader::open(second_path.string(), error);
  REQUIRE(second_reader != nullptr);
  pspstudio::trace::Summary second_summary;
  REQUIRE(pspstudio::trace::summarize(*second_reader, second_summary, error));
  CHECK(second_summary.content_hash == summary.content_hash);
}
