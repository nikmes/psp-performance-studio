#include "pspstudio/sim/simulator.hpp"

#include <cstddef>

namespace pspstudio::sim {
namespace {

constexpr std::uint32_t kMetricIdSimCounter = 0x1000;

std::uint32_t next(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

void put_u32(std::vector<std::byte>& out, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    out.push_back(static_cast<std::byte>((value >> (8 * i)) & 0xFFu));
  }
}

trace::Record make(const trace::RecordType type, const Options& options,
                   std::uint32_t seq, std::uint64_t device_ts_us,
                   std::uint64_t host_ts_us) {
  trace::Record record;
  record.type = type;
  record.stream_id = options.stream_id;
  record.seq = seq;
  record.device_ts_us = device_ts_us;
  record.host_ts_us = host_ts_us;
  record.provenance = 1;  // Synthetic, per ADR-0004
  return record;
}

}  // namespace

std::vector<trace::Record> generate(const Options& options) {
  std::vector<trace::Record> records;
  if (options.rate_hz == 0) {
    return records;
  }

  std::uint32_t state = options.seed == 0 ? 1u : options.seed;
  const std::uint64_t interval_us = 1'000'000u / options.rate_hz;

  {
    auto info = make(trace::RecordType::stream_info, options, 0, 0, 0);
    put_u32(info.payload, kMetricIdSimCounter);
    records.push_back(std::move(info));
  }

  std::uint32_t seq = 0;
  for (std::uint64_t ts = 0; ts < options.duration_us; ts += interval_us) {
    if (options.drop_every != 0 && seq != 0 && seq % options.drop_every == 0) {
      const std::uint32_t missing = 1 + (next(state) % 3u);
      auto drop = make(trace::RecordType::drop, options, seq + 1, ts,
                       ts + 100 + (next(state) % 400u));
      put_u32(drop.payload, seq + 1);
      put_u32(drop.payload, missing);
      records.push_back(std::move(drop));
      seq += missing;
      ts += static_cast<std::uint64_t>(missing - 1) * interval_us;
      continue;
    }
    auto sample = make(trace::RecordType::sample, options, seq + 1, ts,
                       ts + 100 + (next(state) % 400u));
    put_u32(sample.payload, seq + 1);
    put_u32(sample.payload, next(state) % 1000u);
    records.push_back(std::move(sample));
    ++seq;
  }
  return records;
}

}  // namespace pspstudio::sim
