#include "pspstudio/trace/trace.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>

#include "pspstudio/protocol/crc32c.hpp"
#include "pspstudio/protocol/frame.hpp"
#include "pspstudio/protocol/payload.hpp"

namespace pspstudio::trace {
namespace {

using protocol::crc32c;

constexpr std::size_t kFileHeaderLen = 36;
constexpr std::size_t kMetaPrefixLen = 12;
constexpr std::size_t kChunkHeaderLen = 44;
constexpr std::size_t kRecordHeaderLen = 30;
constexpr std::size_t kIndexEntryLen = 32;
constexpr std::size_t kFooterLen = 32;

constexpr std::array<std::byte, 8> kFileMagic = {
    std::byte{'P'}, std::byte{'S'}, std::byte{'P'}, std::byte{'T'},
    std::byte{'R'}, std::byte{'A'}, std::byte{'C'}, std::byte{'E'}};
constexpr std::array<std::byte, 4> kMetaMagic = {std::byte{'M'}, std::byte{'E'}, std::byte{'T'},
                                                 std::byte{'A'}};
constexpr std::array<std::byte, 4> kChunkMagic = {std::byte{'C'}, std::byte{'H'}, std::byte{'N'},
                                                  std::byte{'K'}};
constexpr std::array<std::byte, 4> kFooterMagic = {std::byte{'F'}, std::byte{'T'}, std::byte{'R'},
                                                   std::byte{'!'}};

void put_u16(std::vector<std::byte>& out, std::size_t at, std::uint16_t value) {
  out[at] = static_cast<std::byte>(value & 0xFFu);
  out[at + 1] = static_cast<std::byte>((value >> 8) & 0xFFu);
}

void put_u32(std::vector<std::byte>& out, std::size_t at, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) {
    out[at + static_cast<std::size_t>(i)] = static_cast<std::byte>((value >> (8 * i)) & 0xFFu);
  }
}

void put_u64(std::vector<std::byte>& out, std::size_t at, std::uint64_t value) {
  for (int i = 0; i < 8; ++i) {
    out[at + static_cast<std::size_t>(i)] = static_cast<std::byte>((value >> (8 * i)) & 0xFFu);
  }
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

bool read_exact(std::ifstream& in, std::uint64_t offset, std::span<std::byte> out) {
  in.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
  if (!in) {
    return false;
  }
  in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size()));
  return static_cast<std::size_t>(in.gcount()) == out.size();
}

std::vector<std::byte> read_range(std::ifstream& in, std::uint64_t offset, std::uint64_t size) {
  std::vector<std::byte> out(static_cast<std::size_t>(size));
  if (!read_exact(in, offset, out)) {
    out.clear();
  }
  return out;
}

void append_record(std::vector<std::byte>& out, const Record& record) {
  const std::size_t base = out.size();
  out.resize(base + kRecordHeaderLen + record.payload.size(), std::byte{0});
  put_u16(out, base + 0, static_cast<std::uint16_t>(record.type));
  put_u16(out, base + 2, static_cast<std::uint16_t>(record.payload.size()));
  put_u16(out, base + 4, record.stream_id);
  put_u64(out, base + 6, record.device_ts_us);
  put_u64(out, base + 14, record.host_ts_us);
  put_u32(out, base + 22, record.seq);
  out[base + 26] = static_cast<std::byte>(record.provenance);
  out[base + 27] = static_cast<std::byte>(record.quality);
  put_u16(out, base + 28, record.flags);
  if (!record.payload.empty()) {
    std::memcpy(out.data() + base + kRecordHeaderLen, record.payload.data(), record.payload.size());
  }
}

bool parse_records(std::span<const std::byte> payload, std::vector<Record>& out,
                   std::string& error) {
  std::size_t pos = 0;
  while (pos < payload.size()) {
    if (payload.size() - pos < kRecordHeaderLen) {
      error = "record header truncated";
      return false;
    }
    const std::uint16_t payload_len = get_u16(payload, pos + 2);
    if (payload.size() - pos - kRecordHeaderLen < payload_len) {
      error = "record payload truncated";
      return false;
    }
    Record record;
    record.type = static_cast<RecordType>(get_u16(payload, pos));
    record.stream_id = get_u16(payload, pos + 4);
    record.device_ts_us = get_u64(payload, pos + 6);
    record.host_ts_us = get_u64(payload, pos + 14);
    record.seq = get_u32(payload, pos + 22);
    record.provenance = static_cast<std::uint8_t>(payload[pos + 26]);
    record.quality = static_cast<std::uint8_t>(payload[pos + 27]);
    record.flags = get_u16(payload, pos + 28);
    record.payload.assign(payload.begin() + static_cast<std::ptrdiff_t>(pos + kRecordHeaderLen),
                          payload.begin() + static_cast<std::ptrdiff_t>(pos + kRecordHeaderLen +
                                                                        payload_len));
    out.push_back(std::move(record));
    pos += kRecordHeaderLen + payload_len;
  }
  return true;
}

std::array<std::byte, kFileHeaderLen> make_file_header(std::uint64_t created_utc_us,
                                                       std::uint32_t clock_id,
                                                       std::uint32_t chunk_count,
                                                       std::uint16_t flags) {
  std::vector<std::byte> header(kFileHeaderLen, std::byte{0});
  std::copy(kFileMagic.begin(), kFileMagic.end(), header.begin());
  put_u16(header, 8, kFormatMajor);
  put_u16(header, 10, kFormatMinor);
  put_u16(header, 12, static_cast<std::uint16_t>(kFileHeaderLen));
  put_u16(header, 14, flags);
  put_u64(header, 16, created_utc_us);
  put_u32(header, 24, clock_id);
  put_u32(header, 28, chunk_count);
  put_u32(header, 32, crc32c(std::span<const std::byte>(header).first(32)));
  std::array<std::byte, kFileHeaderLen> out{};
  std::copy(header.begin(), header.end(), out.begin());
  return out;
}

}  // namespace

Writer::Writer(std::string final_path, std::vector<std::byte> metadata,
               std::uint64_t created_utc_us, std::uint32_t device_clock_id,
               std::size_t chunk_target)
    : final_path_(std::move(final_path)),
      partial_path_(final_path_ + ".partial"),
      metadata_(std::move(metadata)),
      created_utc_us_(created_utc_us),
      device_clock_id_(device_clock_id),
      chunk_target_(chunk_target) {}

Writer::~Writer() {
  if (open_ && !finished_ && file_ != nullptr) {
    /* Best effort: an aborted recording keeps the records it had buffered
     * instead of losing the last chunk. The file stays `.partial`. */
    std::string ignored;
    flush_chunk(ignored);
    std::fclose(static_cast<std::FILE*>(file_));
  }
}

bool Writer::flush(std::string& error) { return flush_chunk(error); }

bool Writer::open(std::string& error) {
  std::FILE* file = std::fopen(partial_path_.c_str(), "wb");
  if (file == nullptr) {
    error = "cannot create " + partial_path_;
    return false;
  }
  file_ = file;
  open_ = true;

  const auto header = make_file_header(created_utc_us_, device_clock_id_, 0, 0);
  if (std::fwrite(header.data(), 1, header.size(), file) != header.size()) {
    error = "cannot write the file header";
    return false;
  }

  std::vector<std::byte> meta(kMetaPrefixLen + metadata_.size(), std::byte{0});
  std::copy(kMetaMagic.begin(), kMetaMagic.end(), meta.begin());
  put_u32(meta, 4, static_cast<std::uint32_t>(metadata_.size()));
  put_u32(meta, 8, metadata_.empty() ? 0u : crc32c(metadata_));
  if (!metadata_.empty()) {
    std::copy(metadata_.begin(), metadata_.end(), meta.begin() + kMetaPrefixLen);
  }
  if (std::fwrite(meta.data(), 1, meta.size(), file) != meta.size()) {
    error = "cannot write the metadata block";
    return false;
  }

  write_offset_ = kFileHeaderLen + meta.size();
  return true;
}

bool Writer::add(const Record& record, std::string& error) {
  if (!open_ || finished_) {
    error = "writer is not open";
    return false;
  }
  append_record(pending_, record);
  ++pending_records_;
  if (pending_first_ts_ == 0 || record.device_ts_us < pending_first_ts_) {
    pending_first_ts_ = record.device_ts_us;
  }
  if (record.device_ts_us > pending_last_ts_) {
    pending_last_ts_ = record.device_ts_us;
  }
  if (pending_.size() >= chunk_target_) {
    return flush_chunk(error);
  }
  return true;
}

bool Writer::flush_chunk(std::string& error) {
  if (pending_records_ == 0) {
    return true;
  }

  std::vector<std::byte> chunk(kChunkHeaderLen + pending_.size(), std::byte{0});
  std::copy(kChunkMagic.begin(), kChunkMagic.end(), chunk.begin());
  chunk[4] = static_cast<std::byte>(ChunkType::telemetry);
  chunk[5] = static_cast<std::byte>(Codec::none);
  put_u16(chunk, 6, 0);
  put_u32(chunk, 8, chunk_count_);
  put_u64(chunk, 12, pending_first_ts_);
  put_u64(chunk, 20, pending_last_ts_);
  put_u32(chunk, 28, static_cast<std::uint32_t>(pending_.size()));
  put_u32(chunk, 32, static_cast<std::uint32_t>(pending_.size()));
  put_u32(chunk, 36, crc32c(pending_));
  put_u32(chunk, 40, crc32c(pending_));
  std::copy(pending_.begin(), pending_.end(), chunk.begin() + kChunkHeaderLen);

  auto* file = static_cast<std::FILE*>(file_);
  if (std::fwrite(chunk.data(), 1, chunk.size(), file) != chunk.size()) {
    error = "cannot write a chunk";
    return false;
  }
  /* Make the chunk visible to a reader while the capture is still running. */
  std::fflush(file);

  ChunkInfo info;
  info.seq = chunk_count_;
  info.offset = write_offset_;
  info.stored_len = static_cast<std::uint32_t>(pending_.size());
  info.first_ts_us = pending_first_ts_;
  info.last_ts_us = pending_last_ts_;
  info.record_count = pending_records_;
  index_.push_back(info);

  write_offset_ += chunk.size();
  ++chunk_count_;
  if (first_ts_ == 0 || pending_first_ts_ < first_ts_) {
    first_ts_ = pending_first_ts_;
  }
  if (pending_last_ts_ > last_ts_) {
    last_ts_ = pending_last_ts_;
  }

  pending_.clear();
  pending_records_ = 0;
  pending_first_ts_ = 0;
  pending_last_ts_ = 0;
  return true;
}

bool Writer::finish(std::string& error) {
  if (!open_ || finished_) {
    error = "writer is not open";
    return false;
  }
  if (!flush_chunk(error)) {
    return false;
  }

  auto* file = static_cast<std::FILE*>(file_);
  const std::uint64_t index_offset = write_offset_;

  std::vector<std::byte> index(index_.size() * kIndexEntryLen, std::byte{0});
  for (std::size_t i = 0; i < index_.size(); ++i) {
    const std::size_t at = i * kIndexEntryLen;
    put_u32(index, at + 0, index_[i].seq);
    put_u64(index, at + 4, index_[i].offset);
    put_u32(index, at + 12, index_[i].stored_len);
    put_u64(index, at + 16, index_[i].first_ts_us);
    put_u64(index, at + 24, index_[i].last_ts_us);
    put_u32(index, at + 28, index_[i].record_count);
  }
  if (!index.empty() &&
      std::fwrite(index.data(), 1, index.size(), file) != index.size()) {
    error = "cannot write the index";
    return false;
  }

  std::vector<std::byte> footer(kFooterLen, std::byte{0});
  std::copy(kFooterMagic.begin(), kFooterMagic.end(), footer.begin());
  put_u64(footer, 4, index_offset);
  put_u32(footer, 12, chunk_count_);
  put_u64(footer, 16, last_ts_ > first_ts_ ? last_ts_ - first_ts_ : 0);
  footer[24] = std::byte{0};
  put_u32(footer, 28, crc32c(std::span<const std::byte>(footer).first(28)));
  if (std::fwrite(footer.data(), 1, footer.size(), file) != footer.size()) {
    error = "cannot write the footer";
    return false;
  }

  const auto header = make_file_header(created_utc_us_, device_clock_id_, chunk_count_, 0);
  if (std::fseek(file, 0, SEEK_SET) != 0 ||
      std::fwrite(header.data(), 1, header.size(), file) != header.size()) {
    error = "cannot patch the file header";
    return false;
  }

  if (std::fflush(file) != 0) {
    error = "cannot flush the trace";
    return false;
  }
  std::fclose(file);
  file_ = nullptr;
  open_ = false;
  finished_ = true;

  std::error_code ec;
  std::filesystem::rename(partial_path_, final_path_, ec);
  if (ec) {
    error = "cannot rename the partial trace: " + ec.message();
    return false;
  }
  return true;
}

std::unique_ptr<Reader> Reader::open(const std::string& path, std::string& error) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    error = "cannot open " + path;
    return nullptr;
  }
  in.seekg(0, std::ios::end);
  const auto size = static_cast<std::uint64_t>(in.tellg());
  if (size < kFileHeaderLen + kMetaPrefixLen) {
    error = "file is too short to be a trace";
    return nullptr;
  }

  auto reader = std::unique_ptr<Reader>(new Reader());
  reader->path_ = path;
  reader->file_size_ = size;

  std::vector<std::byte> header(kFileHeaderLen);
  if (!read_exact(in, 0, header)) {
    error = "cannot read the file header";
    return nullptr;
  }
  if (!std::equal(kFileMagic.begin(), kFileMagic.end(), header.begin())) {
    error = "bad magic";
    return nullptr;
  }
  if (get_u32(header, 32) != crc32c(std::span<const std::byte>(header).first(32))) {
    error = "bad header checksum";
    return nullptr;
  }
  reader->info_.format_major = get_u16(header, 8);
  reader->info_.format_minor = get_u16(header, 10);
  reader->info_.flags = get_u16(header, 14);
  reader->info_.created_utc_us = get_u64(header, 16);
  reader->info_.device_clock_id = get_u32(header, 24);
  if (reader->info_.format_major != kFormatMajor) {
    error = "unsupported format major version";
    return nullptr;
  }

  const std::uint16_t header_len = get_u16(header, 12);
  std::vector<std::byte> meta_prefix(kMetaPrefixLen);
  if (!read_exact(in, header_len, meta_prefix)) {
    error = "cannot read the metadata prefix";
    return nullptr;
  }
  if (!std::equal(kMetaMagic.begin(), kMetaMagic.end(), meta_prefix.begin())) {
    error = "bad metadata magic";
    return nullptr;
  }
  const std::uint32_t meta_len = get_u32(meta_prefix, 4);
  const std::uint32_t meta_crc = get_u32(meta_prefix, 8);
  if (meta_len > size) {
    error = "metadata length exceeds the file";
    return nullptr;
  }
  reader->info_.metadata = read_range(in, header_len + kMetaPrefixLen, meta_len);
  if (reader->info_.metadata.size() != meta_len) {
    error = "metadata truncated";
    return nullptr;
  }
  if (meta_len != 0 && crc32c(reader->info_.metadata) != meta_crc) {
    error = "bad metadata checksum";
    return nullptr;
  }
  reader->data_start_ = header_len + kMetaPrefixLen + meta_len;

  bool footer_ok = false;
  if (size >= kFooterLen) {
    std::vector<std::byte> footer(kFooterLen);
    if (read_exact(in, size - kFooterLen, footer) &&
        std::equal(kFooterMagic.begin(), kFooterMagic.end(), footer.begin()) &&
        get_u32(footer, 28) == crc32c(std::span<const std::byte>(footer).first(28))) {
      const std::uint64_t index_offset = get_u64(footer, 4);
      const std::uint32_t count = get_u32(footer, 12);
      reader->info_.duration_us = get_u64(footer, 16);
      const std::uint64_t index_bytes = static_cast<std::uint64_t>(count) * kIndexEntryLen;
      if (index_offset >= reader->data_start_ && index_offset + index_bytes <= size - kFooterLen) {
        std::vector<std::byte> index = read_range(in, index_offset, index_bytes);
        if (index.size() == index_bytes) {
          for (std::uint32_t i = 0; i < count; ++i) {
            const std::size_t at = static_cast<std::size_t>(i) * kIndexEntryLen;
            ChunkInfo info;
            info.seq = get_u32(index, at + 0);
            info.offset = get_u64(index, at + 4);
            info.stored_len = get_u32(index, at + 12);
            info.first_ts_us = get_u64(index, at + 16);
            info.last_ts_us = get_u64(index, at + 24);
            info.record_count = get_u32(index, at + 28);
            reader->chunks_.push_back(info);
          }
          footer_ok = true;
        }
      }
    }
  }

  if (!footer_ok) {
    reader->chunks_.clear();
    reader->info_.partial = true;
    if (!reader->scan_index(error)) {
      return nullptr;
    }
  }
  return reader;
}

bool Reader::scan_index(std::string& error) {
  std::ifstream in(path_, std::ios::binary);
  if (!in) {
    error = "cannot reopen " + path_;
    return false;
  }
  std::uint64_t offset = data_start_;
  std::uint32_t seq = 0;
  while (offset + kChunkHeaderLen <= file_size_) {
    std::vector<std::byte> header(kChunkHeaderLen);
    if (!read_exact(in, offset, header)) {
      break;
    }
    if (!std::equal(kChunkMagic.begin(), kChunkMagic.end(), header.begin())) {
      break;
    }
    ChunkInfo info;
    info.seq = get_u32(header, 8);
    info.offset = offset;
    info.stored_len = get_u32(header, 32);
    info.first_ts_us = get_u64(header, 12);
    info.last_ts_us = get_u64(header, 20);
    info.record_count = 0;
    if (offset + kChunkHeaderLen + info.stored_len > file_size_) {
      break;
    }
    chunks_.push_back(info);
    offset += kChunkHeaderLen + info.stored_len;
    ++seq;
  }
  if (chunks_.empty() && offset != data_start_) {
    error = "no readable chunk";
    return false;
  }
  return true;
}

bool Reader::read_chunk(std::size_t index, std::vector<Record>& out, std::string& error) {
  if (index >= chunks_.size()) {
    error = "chunk index out of range";
    return false;
  }
  std::ifstream in(path_, std::ios::binary);
  if (!in) {
    error = "cannot reopen " + path_;
    return false;
  }
  const auto& info = chunks_[index];
  std::vector<std::byte> header(kChunkHeaderLen);
  if (!read_exact(in, info.offset, header)) {
    error = "cannot read the chunk header";
    return false;
  }
  if (!std::equal(kChunkMagic.begin(), kChunkMagic.end(), header.begin())) {
    error = "bad chunk magic";
    return false;
  }
  if (static_cast<Codec>(header[5]) != Codec::none) {
    error = "unsupported chunk codec";
    return false;
  }
  const std::uint32_t stored_len = get_u32(header, 32);
  const std::uint32_t expected_crc = get_u32(header, 40);
  if (stored_len > file_size_) {
    error = "chunk length exceeds the file";
    return false;
  }
  std::vector<std::byte> payload = read_range(in, info.offset + kChunkHeaderLen, stored_len);
  if (payload.size() != stored_len) {
    error = "chunk truncated";
    return false;
  }
  if (crc32c(payload) != expected_crc) {
    error = "bad chunk checksum";
    return false;
  }
  return parse_records(payload, out, error);
}

namespace {

void hash_bytes(std::uint64_t& hash, const void* data, std::size_t size) {
  const auto* bytes = static_cast<const unsigned char*>(data);
  for (std::size_t i = 0; i < size; ++i) {
    hash ^= bytes[i];
    hash *= 1099511628211ull;
  }
}

template <typename T>
void hash_value(std::uint64_t& hash, T value) {
  hash_bytes(hash, &value, sizeof(value));
}

}  // namespace

bool summarize(Reader& reader, Summary& out, std::string& error) {
  out.chunks = reader.chunks().size();
  out.partial = reader.info().partial;
  out.metadata_present = !reader.info().metadata.empty();
  out.duration_us = reader.info().duration_us;

  std::uint64_t hash = 1469598103934665603ull;
  std::vector<std::uint16_t> streams;
  for (std::size_t i = 0; i < reader.chunks().size(); ++i) {
    std::vector<Record> records;
    if (!reader.read_chunk(i, records, error)) {
      /* One damaged chunk is a gap in the recording, not the end of the
       * summary: report it and carry on with the rest. */
      ++out.damaged_chunks;
      error.clear();
      continue;
    }
    for (const auto& record : records) {
      ++out.records;
      switch (record.type) {
        case RecordType::sample:
          ++out.samples;
          break;
        case RecordType::event:
          ++out.events;
          break;
        case RecordType::drop:
          ++out.drops;
          break;
        case RecordType::gap:
          ++out.gaps;
          break;
        case RecordType::marker:
          ++out.markers;
          if (!record.payload.empty() &&
              static_cast<int>(record.payload[0]) == static_cast<int>(MarkerKind::session_start)) {
            ++out.sessions;
          }
          if (!record.payload.empty() &&
              static_cast<int>(record.payload[0]) ==
                  static_cast<int>(MarkerKind::quarantined_file)) {
            ++out.quarantined;
          }
          break;
        default:
          break;
      }
      /* A marker is not a stream: it is written with stream_id 0 and would
       * otherwise inflate the count. */
      if (record.type != RecordType::marker && record.stream_id != 0 &&
          std::find(streams.begin(), streams.end(), record.stream_id) == streams.end()) {
        streams.push_back(record.stream_id);
      }
      if (out.records == 1 || record.device_ts_us < out.first_ts_us) {
        out.first_ts_us = record.device_ts_us;
      }
      if (record.device_ts_us > out.last_ts_us) {
        out.last_ts_us = record.device_ts_us;
      }
      hash_value(hash, static_cast<std::uint16_t>(record.type));
      hash_value(hash, record.stream_id);
      hash_value(hash, record.seq);
      hash_value(hash, record.device_ts_us);
      hash_bytes(hash, record.payload.data(), record.payload.size());
    }
  }
  out.streams = streams.size();
  out.content_hash = hash;
  return true;
}

std::string format_summary(const std::string& path, const Summary& summary) {
  char buffer[512];
  std::string out = "trace: " + path + "\n";
  out += std::string("  partial: ") + (summary.partial ? "yes" : "no") + "\n";
  std::snprintf(buffer, sizeof(buffer),
                "  chunks: %zu\n  records: %zu\n  samples: %zu\n  events: %zu\n"
                "  drops: %zu\n  gaps: %zu\n  streams: %zu\n  markers: %zu\n"
                "  sessions: %zu\n  quarantined: %zu\n  damaged_chunks: %zu\n",
                summary.chunks, summary.records, summary.samples, summary.events, summary.drops,
                summary.gaps, summary.streams, summary.markers, summary.sessions,
                summary.quarantined, summary.damaged_chunks);
  out += buffer;
  std::snprintf(buffer, sizeof(buffer),
                "  first_ts_us: %llu\n  last_ts_us: %llu\n  duration_us: %llu\n"
                "  content_hash: %016llx\n",
                static_cast<unsigned long long>(summary.first_ts_us),
                static_cast<unsigned long long>(summary.last_ts_us),
                static_cast<unsigned long long>(summary.duration_us),
                static_cast<unsigned long long>(summary.content_hash));
  out += buffer;
  return out;
}

Record make_marker(MarkerKind kind, std::uint32_t nonce, std::uint32_t detail,
                   std::uint64_t device_ts_us, std::uint16_t stream_id) {
  Record record;
  record.type = RecordType::marker;
  record.stream_id = stream_id;
  record.device_ts_us = device_ts_us;
  record.payload.resize(9);
  record.payload[0] = static_cast<std::byte>(kind);
  put_u32(record.payload, 1, nonce);
  put_u32(record.payload, 5, detail);
  return record;
}

bool records_from_frames(std::span<const std::byte> bytes, std::vector<Record>& out,
                         std::string& error, FrameConversionState* state) {
  std::size_t offset = 0;
  while (offset < bytes.size()) {
    const auto decoded = protocol::decode(bytes.subspan(offset));
    if (decoded.status == protocol::DecodeStatus::need_more) {
      error = "truncated frame at offset " + std::to_string(offset);
      return false;
    }
    if (decoded.status != protocol::DecodeStatus::ok &&
        decoded.status != protocol::DecodeStatus::skipped) {
      error = "invalid frame at offset " + std::to_string(offset);
      return false;
    }
    if (decoded.status == protocol::DecodeStatus::ok) {
      const auto type = static_cast<std::uint8_t>(decoded.header.type);
      if (type == 0x0B) {
        Record record;
        record.type = RecordType::stream_info;
        record.stream_id = decoded.header.stream_id;
        record.device_ts_us = decoded.header.device_ts_us;
        record.payload.assign(decoded.payload.begin(), decoded.payload.end());
        out.push_back(std::move(record));
      } else if (type == 0x02 && state != nullptr) {
        /* HELLO_ACK: nonce is at payload offset 2. A session start is a fact
         * worth recording before any sample arrives. */
        if (decoded.payload.size() >= 6) {
          state->nonce = get_u32(decoded.payload, 2);
          state->have_nonce = true;
          out.push_back(make_marker(MarkerKind::session_start, state->nonce, 0,
                                    decoded.header.device_ts_us));
        }
      } else if (type == 0x10) {
        const auto batch = protocol::decode_telemetry(decoded.payload);
        if (!batch.has_value()) {
          error = "invalid telemetry payload at offset " + std::to_string(offset);
          return false;
        }
        for (const auto& sample : batch->samples) {
          if (state != nullptr) {
            const auto previous = state->last_sample_seq.find(decoded.header.stream_id);
            if (previous != state->last_sample_seq.end() && sample.seq > previous->second + 1) {
              out.push_back(make_marker(MarkerKind::sequence_gap, state->nonce,
                                        sample.seq - previous->second - 1,
                                        sample.device_ts_us, decoded.header.stream_id));
            }
            state->last_sample_seq[decoded.header.stream_id] = sample.seq;
          }
          Record record;
          record.type = RecordType::sample;
          record.stream_id = decoded.header.stream_id;
          record.device_ts_us = sample.device_ts_us;
          record.host_ts_us = decoded.header.device_ts_us;
          record.seq = sample.seq;
          record.quality = sample.quality;
          record.provenance = sample.provenance;
          record.payload = sample.payload;
          out.push_back(std::move(record));
        }
      } else if (type == 0x12) {
        const auto report = protocol::decode_drop_report(decoded.payload);
        if (!report.has_value()) {
          error = "invalid drop report at offset " + std::to_string(offset);
          return false;
        }
        Record record;
        record.type = RecordType::drop;
        record.stream_id = report->stream_id;
        record.device_ts_us = decoded.header.device_ts_us;
        record.seq = report->first_missing_seq;
        record.payload.assign(decoded.payload.begin(), decoded.payload.end());
        out.push_back(std::move(record));
      }
    }
    offset += decoded.consumed;
  }
  return true;
}

bool Reader::rebuild_index(const std::string& path, std::vector<ChunkInfo>& out,
                           std::string& error) {
  std::string ignored;
  auto reader = Reader::open(path, ignored);
  if (reader == nullptr) {
    error = ignored;
    return false;
  }
  const auto stored = reader->chunks();
  std::vector<ChunkInfo> rebuilt;
  Reader scanner;
  scanner.path_ = path;
  scanner.data_start_ = reader->data_start_;
  scanner.file_size_ = reader->file_size_;
  if (!scanner.scan_index(error)) {
    return false;
  }
  out = scanner.chunks();
  if (out.size() != stored.size()) {
    error = "rebuilt index has a different chunk count";
    return false;
  }
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (out[i].offset != stored[i].offset || out[i].stored_len != stored[i].stored_len) {
      error = "rebuilt index disagrees with the stored index";
      return false;
    }
  }
  return true;
}

}  // namespace pspstudio::trace
