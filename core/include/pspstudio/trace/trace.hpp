#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace pspstudio::trace {

inline constexpr std::uint16_t kFormatMajor = 1;
inline constexpr std::uint16_t kFormatMinor = 0;
inline constexpr std::size_t kDefaultChunkTarget = 256u * 1024u;

enum class RecordType : std::uint16_t {
  sample = 1,
  stream_info = 2,
  event = 3,
  drop = 4,
  gap = 5,
  marker = 6,
};

enum class ChunkType : std::uint8_t {
  telemetry = 1,
  event = 2,
  bulk = 3,
  metadata = 4,
  gap = 5,
  snapshot = 6,
};

enum class Codec : std::uint8_t { none = 0, zstd = 1 };

struct Record {
  RecordType type = RecordType::sample;
  std::uint16_t stream_id = 0;
  std::uint64_t device_ts_us = 0;
  std::uint64_t host_ts_us = 0;
  std::uint32_t seq = 0;
  std::uint8_t provenance = 0;
  std::uint8_t quality = 0;
  std::uint16_t flags = 0;
  std::vector<std::byte> payload;
};

struct ChunkInfo {
  std::uint32_t seq = 0;
  std::uint64_t offset = 0;
  std::uint32_t stored_len = 0;
  std::uint64_t first_ts_us = 0;
  std::uint64_t last_ts_us = 0;
  std::uint32_t record_count = 0;
};

struct TraceInfo {
  bool partial = false;
  std::uint16_t format_major = kFormatMajor;
  std::uint16_t format_minor = kFormatMinor;
  std::uint16_t flags = 0;
  std::uint64_t created_utc_us = 0;
  std::uint32_t device_clock_id = 0;
  std::uint64_t duration_us = 0;
  std::vector<std::byte> metadata;
};

/// Writes `<path>.partial` and renames to `path` only on a successful finish.
/// An unfinished writer leaves the partial file, which the reader accepts.
class Writer {
 public:
  Writer(std::string final_path, std::vector<std::byte> metadata,
         std::uint64_t created_utc_us = 0, std::uint32_t device_clock_id = 0,
         std::size_t chunk_target = kDefaultChunkTarget);
  ~Writer();

  Writer(const Writer&) = delete;
  Writer& operator=(const Writer&) = delete;

  bool open(std::string& error);
  bool add(const Record& record, std::string& error);
  /// Writes the buffered records as a chunk without finalising the trace.
  bool flush(std::string& error);
  bool finish(std::string& error);

  const std::string& partial_path() const { return partial_path_; }
  std::uint32_t chunk_count() const { return chunk_count_; }

 private:
  bool flush_chunk(std::string& error);

  std::string final_path_;
  std::string partial_path_;
  std::vector<std::byte> metadata_;
  std::uint64_t created_utc_us_ = 0;
  std::uint32_t device_clock_id_ = 0;
  std::size_t chunk_target_ = kDefaultChunkTarget;

  std::vector<std::byte> pending_;
  std::uint32_t pending_records_ = 0;
  std::uint64_t pending_first_ts_ = 0;
  std::uint64_t pending_last_ts_ = 0;

  std::vector<ChunkInfo> index_;
  std::uint32_t chunk_count_ = 0;
  std::uint64_t first_ts_ = 0;
  std::uint64_t last_ts_ = 0;
  bool open_ = false;
  bool finished_ = false;
  void* file_ = nullptr;
  std::uint64_t write_offset_ = 0;
};

struct Summary {
  std::size_t chunks = 0;
  std::size_t records = 0;
  std::size_t samples = 0;
  std::size_t events = 0;
  std::size_t drops = 0;
  std::size_t gaps = 0;
  std::size_t streams = 0;
  std::size_t markers = 0;
  std::size_t sessions = 0;
  std::size_t quarantined = 0;
  std::size_t damaged_chunks = 0;
  std::uint64_t first_ts_us = 0;
  std::uint64_t last_ts_us = 0;
  std::uint64_t duration_us = 0;
  std::uint64_t content_hash = 0;
  bool partial = false;
  bool metadata_present = false;
};

/// Reads a trace, using the footer index when present and scanning when not.
class Reader {
 public:
  static std::unique_ptr<Reader> open(const std::string& path, std::string& error);

  const TraceInfo& info() const { return info_; }
  const std::vector<ChunkInfo>& chunks() const { return chunks_; }
  bool read_chunk(std::size_t index, std::vector<Record>& out, std::string& error);

  /// Scans chunk headers from the data start and builds an index without
  /// consulting the footer.
  static bool rebuild_index(const std::string& path, std::vector<ChunkInfo>& out,
                            std::string& error);

 private:
  bool scan_index(std::string& error);

  std::string path_;
  TraceInfo info_;
  std::vector<ChunkInfo> chunks_;
  std::uint64_t data_start_ = 0;
  std::uint64_t file_size_ = 0;
};

/// Reads every chunk and reduces it to counts, a time range and a content
/// hash. The hash covers record fields and payloads in file order, so two
/// runs can be compared exactly rather than by eye.
/// Marker payload kinds, defined by Sprint 4. An unknown kind is opaque and
/// must not stop a reader.
enum class MarkerKind : std::uint8_t {
  session_start = 1,
  sequence_gap = 2,
  quarantined_file = 3,
  capture_stop = 4,
};

/// Builds a marker record: `kind` u8, `nonce` u32, `detail` u32.
Record make_marker(MarkerKind kind, std::uint32_t nonce, std::uint32_t detail,
                   std::uint64_t device_ts_us = 0, std::uint16_t stream_id = 0);

/// State carried across frame files so sessions and gaps are visible. Without
/// it, two sessions look like one and a lost frame looks like nothing.
struct FrameConversionState {
  std::map<std::uint16_t, std::uint32_t> last_sample_seq;
  bool have_nonce = false;
  std::uint32_t nonce = 0;
};

/// Converts a byte stream of PSP1 frames into trace records. Identity and ACK
/// frames carry no measured data and produce no record; an unknown data type is
/// skipped; an invalid frame is an error with its offset.
///
/// When `state` is supplied, a session-start marker is emitted on `HELLO_ACK`
/// and a sequence-gap marker whenever a sample sequence jumps.
bool records_from_frames(std::span<const std::byte> bytes, std::vector<Record>& out,
                         std::string& error, FrameConversionState* state = nullptr);

bool summarize(Reader& reader, Summary& out, std::string& error);

/// Stable text form, used by replay and by tests.
std::string format_summary(const std::string& path, const Summary& summary);

}  // namespace pspstudio::trace
