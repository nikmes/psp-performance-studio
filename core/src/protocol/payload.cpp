#include "pspstudio/protocol/payload.hpp"

#include <cstring>

namespace pspstudio::protocol {
namespace {

void put_u8(std::vector<std::byte>& out, std::uint8_t value) {
  out.push_back(static_cast<std::byte>(value));
}

void put_u16(std::vector<std::byte>& out, std::uint16_t value) {
  out.push_back(static_cast<std::byte>(value & 0xFFu));
  out.push_back(static_cast<std::byte>((value >> 8) & 0xFFu));
}

void put_u32(std::vector<std::byte>& out, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    out.push_back(static_cast<std::byte>((value >> (8 * i)) & 0xFFu));
  }
}

void put_u64(std::vector<std::byte>& out, std::uint64_t value) {
  for (int i = 0; i < 8; ++i) {
    out.push_back(static_cast<std::byte>((value >> (8 * i)) & 0xFFu));
  }
}

std::uint8_t get_u8(std::span<const std::byte> in, std::size_t at) {
  return static_cast<std::uint8_t>(in[at]);
}

std::uint16_t get_u16(std::span<const std::byte> in, std::size_t at) {
  return static_cast<std::uint16_t>(static_cast<std::uint16_t>(in[at]) |
                                    (static_cast<std::uint16_t>(in[at + 1]) << 8));
}

std::uint32_t get_u32(std::span<const std::byte> in, std::size_t at) {
  std::uint32_t value = 0;
  for (int i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(in[at + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

std::uint64_t get_u64(std::span<const std::byte> in, std::size_t at) {
  std::uint64_t value = 0;
  for (int i = 0; i < 8; ++i) {
    value |= static_cast<std::uint64_t>(in[at + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

constexpr std::size_t kStreamInfoFixed = 21;
constexpr std::size_t kSampleFixedHeader = 14;
constexpr std::size_t kBatchHeader = 4;
constexpr std::size_t kDropReportLen = 11;

}  // namespace

std::vector<std::byte> encode_stream_info(const StreamInfo& info) {
  std::vector<std::byte> out;
  out.reserve(kStreamInfoFixed + info.name.size());
  put_u16(out, info.stream_id);
  put_u32(out, info.metric_id);
  put_u16(out, info.source_id);
  put_u8(out, static_cast<std::uint8_t>(info.unit));
  put_u8(out, static_cast<std::uint8_t>(info.value_type));
  put_u32(out, info.nominal_rate_hz);
  put_u8(out, info.provenance);
  put_u32(out, info.method_id);
  put_u16(out, static_cast<std::uint16_t>(info.name.size()));
  for (const char ch : info.name) {
    out.push_back(static_cast<std::byte>(ch));
  }
  return out;
}

std::optional<StreamInfo> decode_stream_info(std::span<const std::byte> payload) {
  if (payload.size() < kStreamInfoFixed) {
    return std::nullopt;
  }
  StreamInfo info;
  info.stream_id = get_u16(payload, 0);
  info.metric_id = get_u32(payload, 2);
  info.source_id = get_u16(payload, 6);
  info.unit = static_cast<Unit>(get_u8(payload, 8));
  info.value_type = static_cast<ValueType>(get_u8(payload, 9));
  info.nominal_rate_hz = get_u32(payload, 10);
  info.provenance = get_u8(payload, 14);
  info.method_id = get_u32(payload, 15);
  const std::uint16_t name_len = get_u16(payload, 19);
  if (payload.size() != kStreamInfoFixed + name_len) {
    return std::nullopt;
  }
  info.name.assign(reinterpret_cast<const char*>(payload.data() + kStreamInfoFixed), name_len);
  if (info.stream_id == 0) {
    return std::nullopt;
  }
  return info;
}

std::vector<std::byte> encode_telemetry(const TelemetryBatch& batch) {
  if (batch.samples.size() > 0xFFFFu) {
    return {};
  }
  std::size_t sample_bytes = 0;
  bool fixed = !batch.samples.empty();
  if (fixed) {
    sample_bytes = batch.samples.front().payload.size();
    for (const auto& sample : batch.samples) {
      if (sample.payload.size() != sample_bytes) {
        fixed = false;
        break;
      }
    }
  }
  /* `sample_bytes == 0` means variable-size, so an all-empty batch must use
   * the variable form rather than claim a fixed size of zero. */
  if (fixed && sample_bytes == 0) {
    fixed = false;
  }

  std::size_t total = kBatchHeader;
  for (const auto& sample : batch.samples) {
    if (sample.payload.size() > 0xFFFFu) {
      return {};
    }
    total += kSampleFixedHeader + sample.payload.size() + (fixed ? 0 : 2);
  }
  if (total > kMaxTelemetryPayload) {
    return {};
  }

  std::vector<std::byte> out;
  out.reserve(total);
  put_u16(out, static_cast<std::uint16_t>(batch.samples.size()));
  put_u16(out, static_cast<std::uint16_t>(fixed ? sample_bytes : 0));

  for (const auto& sample : batch.samples) {
    put_u64(out, sample.device_ts_us);
    put_u32(out, sample.seq);
    put_u8(out, sample.quality);
    put_u8(out, sample.provenance);
    if (!fixed) {
      put_u16(out, static_cast<std::uint16_t>(sample.payload.size()));
    }
    out.insert(out.end(), sample.payload.begin(), sample.payload.end());
  }
  return out;
}

std::optional<TelemetryBatch> decode_telemetry(std::span<const std::byte> payload) {
  if (payload.size() < kBatchHeader) {
    return std::nullopt;
  }
  const std::uint16_t count = get_u16(payload, 0);
  const std::uint16_t sample_bytes = get_u16(payload, 2);

  TelemetryBatch batch;
  batch.samples.reserve(count);
  std::size_t pos = kBatchHeader;
  for (std::uint16_t i = 0; i < count; ++i) {
    if (payload.size() - pos < kSampleFixedHeader) {
      return std::nullopt;
    }
    Sample sample;
    sample.device_ts_us = get_u64(payload, pos);
    sample.seq = get_u32(payload, pos + 8);
    sample.quality = get_u8(payload, pos + 12);
    sample.provenance = get_u8(payload, pos + 13);
    const std::size_t header = kSampleFixedHeader;
    std::size_t payload_len = sample_bytes;
    if (sample_bytes == 0) {
      if (payload.size() - pos < header + 2) {
        return std::nullopt;
      }
      payload_len = get_u16(payload, pos + header);
    }
    const std::size_t start = pos + header + (sample_bytes == 0 ? 2 : 0);
    if (payload.size() < start || payload.size() - start < payload_len) {
      return std::nullopt;
    }
    sample.payload.assign(payload.begin() + static_cast<std::ptrdiff_t>(start),
                          payload.begin() + static_cast<std::ptrdiff_t>(start + payload_len));
    batch.samples.push_back(std::move(sample));
    pos = start + payload_len;
  }
  if (pos != payload.size()) {
    return std::nullopt;
  }
  return batch;
}

std::vector<std::byte> encode_drop_report(const DropReport& report) {
  std::vector<std::byte> out;
  out.reserve(kDropReportLen);
  put_u16(out, report.stream_id);
  put_u32(out, report.first_missing_seq);
  put_u32(out, report.count);
  put_u8(out, report.reason);
  return out;
}

std::optional<DropReport> decode_drop_report(std::span<const std::byte> payload) {
  if (payload.size() != kDropReportLen) {
    return std::nullopt;
  }
  DropReport report;
  report.stream_id = get_u16(payload, 0);
  report.first_missing_seq = get_u32(payload, 2);
  report.count = get_u32(payload, 6);
  report.reason = get_u8(payload, 10);
  return report;
}

}  // namespace pspstudio::protocol
