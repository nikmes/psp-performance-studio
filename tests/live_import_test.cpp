#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "pspstudio/protocol/handshake.hpp"
#include "pspstudio/protocol/frame.hpp"
#include "pspstudio/protocol/payload.hpp"
#include "pspstudio/trace/live_import.hpp"
#include "pspstudio/trace/trace.hpp"

namespace {

namespace fs = std::filesystem;
using pspstudio::protocol::FrameHeader;
using pspstudio::protocol::FrameType;
using pspstudio::trace::LiveImporter;
using pspstudio::trace::Reader;
using pspstudio::trace::Summary;

fs::path fresh_dir(const std::string& name) {
  const auto dir = fs::temp_directory_path() / ("pspstudio-live-" + name);
  std::error_code ec;
  fs::remove_all(dir, ec);
  fs::create_directories(dir, ec);
  return dir;
}

void write_frame_file(const fs::path& dir, int index, FrameType type, std::uint16_t stream_id,
                      const std::vector<std::byte>& payload) {
  FrameHeader header;
  header.type = type;
  header.stream_id = stream_id;
  header.seq = static_cast<std::uint32_t>(index);
  header.device_ts_us = 1000u * static_cast<std::uint64_t>(index);
  const auto frame = pspstudio::protocol::encode(header, payload);
  char name[32];
  std::snprintf(name, sizeof(name), "f-%06d.bin", index);
  std::ofstream out(dir / name, std::ios::binary);
  out.write(reinterpret_cast<const char*>(frame.data()), static_cast<std::streamsize>(frame.size()));
}

std::vector<std::byte> telemetry_payload(std::uint32_t first_seq, std::size_t count) {
  pspstudio::protocol::TelemetryBatch batch;
  for (std::size_t i = 0; i < count; ++i) {
    pspstudio::protocol::Sample sample;
    sample.device_ts_us = 1000 + i * 10;
    sample.seq = first_seq + static_cast<std::uint32_t>(i);
    sample.quality = 0;
    sample.provenance = 2;
    sample.payload = {std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}};
    batch.samples.push_back(std::move(sample));
  }
  return pspstudio::protocol::encode_telemetry(batch);
}

void write_into(const fs::path& dir, const std::string& session, int index, FrameType type,
                std::uint16_t stream_id, const std::vector<std::byte>& payload) {
  fs::create_directories(dir / session);
  write_frame_file(dir / session, index, type, stream_id, payload);
  (void)0;
}

std::vector<pspstudio::trace::Record> read_all(const std::string& path) {
  std::string error;
  auto reader = Reader::open(path, error);
  REQUIRE(reader != nullptr);
  std::vector<pspstudio::trace::Record> records;
  for (std::size_t i = 0; i < reader->chunks().size(); ++i) {
    std::vector<pspstudio::trace::Record> chunk;
    REQUIRE(reader->read_chunk(i, chunk, error));
    records.insert(records.end(), chunk.begin(), chunk.end());
  }
  return records;
}

}  // namespace

TEST_CASE("a marker record carries kind, nonce and detail") {
  const auto marker = pspstudio::trace::make_marker(
      pspstudio::trace::MarkerKind::sequence_gap, 0x1234, 7, 99, 2);
  CHECK(marker.type == pspstudio::trace::RecordType::marker);
  REQUIRE(marker.payload.size() == 9);
  CHECK(static_cast<int>(marker.payload[0]) == 2);
  CHECK(marker.stream_id == 2);
  CHECK(marker.device_ts_us == 99);
}

TEST_CASE("two sessions in separate directories stay two sessions") {
  const auto dir = fresh_dir("sessions");
  const auto trace = dir / "two.psptrace";

  pspstudio::protocol::HelloAck ack;
  ack.host_nonce = 0xAAA;
  write_into(dir, "s00000aaa", 1, FrameType::hello_ack, 0,
             pspstudio::protocol::encode_hello_ack(ack));
  write_into(dir, "s00000aaa", 2, FrameType::telemetry, 1, telemetry_payload(1, 2));

  ack.host_nonce = 0xBBB;
  write_into(dir, "s00000bbb", 1, FrameType::hello_ack, 0,
             pspstudio::protocol::encode_hello_ack(ack));
  write_into(dir, "s00000bbb", 2, FrameType::telemetry, 1, telemetry_payload(1, 2));

  LiveImporter importer(dir.string(), trace.string(), {});
  std::string error;
  REQUIRE(importer.open(error));
  const auto poll = importer.poll();
  REQUIRE(poll.ok);
  CHECK(poll.frames == 4);
  REQUIRE(importer.finish(error));

  const auto records = read_all(trace.string());
  std::size_t markers = 0;
  std::size_t samples = 0;
  for (const auto& record : records) {
    if (record.type == pspstudio::trace::RecordType::marker) {
      ++markers;
    } else if (record.type == pspstudio::trace::RecordType::sample) {
      ++samples;
    }
  }
  CHECK(markers == 2);
  CHECK(samples == 4);
}

TEST_CASE("a jump in sample sequence produces one gap marker") {
  const auto dir = fresh_dir("gap");
  const auto trace = dir / "gap.psptrace";
  fs::create_directories(dir / "s1");

  write_frame_file(dir / "s1", 1, FrameType::telemetry, 1, telemetry_payload(1, 2));
  write_frame_file(dir / "s1", 2, FrameType::telemetry, 1, telemetry_payload(5, 2));

  LiveImporter importer(dir.string(), trace.string(), {});
  std::string error;
  REQUIRE(importer.open(error));
  REQUIRE(importer.poll().ok);
  REQUIRE(importer.finish(error));

  const auto records = read_all(trace.string());
  std::size_t gaps = 0;
  for (const auto& record : records) {
    if (record.type == pspstudio::trace::RecordType::marker &&
        static_cast<int>(record.payload[0]) == 2) {
      ++gaps;
      // samples 3 and 4 were missing
      CHECK(static_cast<int>(record.payload[5]) == 2);
    }
  }
  CHECK(gaps == 1);
}

TEST_CASE("a watched directory is appended to a trace as frames appear") {
  const auto dir = fresh_dir("append");
  const auto trace = dir / "watch.psptrace";

  pspstudio::protocol::StreamInfo info;
  info.stream_id = 1;
  info.metric_id = 0x1000;
  info.name = "spike.counter";

  write_frame_file(dir, 1, FrameType::stream_info, 1,
                   pspstudio::protocol::encode_stream_info(info));
  write_frame_file(dir, 2, FrameType::telemetry, 1, telemetry_payload(1, 3));

  pspstudio::protocol::DropReport report;
  report.stream_id = 1;
  report.first_missing_seq = 4;
  report.count = 2;
  write_frame_file(dir, 3, FrameType::drop_report, 1,
                   pspstudio::protocol::encode_drop_report(report));

  LiveImporter importer(dir.string(), trace.string(), {});
  std::string error;
  REQUIRE(importer.open(error));

  const auto first = importer.poll();
  REQUIRE(first.ok);
  CHECK(first.frames == 3);
  CHECK(first.records == 5);  // 1 stream_info + 3 samples + 1 drop
  CHECK(importer.total_frames() == 3);
  CHECK(importer.total_records() == 5);

  const auto second = importer.poll();
  CHECK(second.frames == 0);

  // Consumed files are deleted, so the directory does not grow without bound.
  CHECK(std::distance(fs::directory_iterator(dir), fs::directory_iterator()) == 1);

  REQUIRE(importer.finish(error));
  auto reader = Reader::open(trace.string(), error);
  REQUIRE(reader != nullptr);
  CHECK_FALSE(reader->info().partial);

  Summary summary;
  REQUIRE(pspstudio::trace::summarize(*reader, summary, error));
  CHECK(summary.records == 5);
  CHECK(summary.samples == 3);
  CHECK(summary.drops == 1);
}

TEST_CASE("records are readable while the capture is still running") {
  const auto dir = fresh_dir("midrun");
  const auto trace = dir / "mid.psptrace";

  write_frame_file(dir, 1, FrameType::telemetry, 1, telemetry_payload(1, 2));

  LiveImporter importer(dir.string(), trace.string(), {});
  std::string error;
  REQUIRE(importer.open(error));
  REQUIRE(importer.poll().ok);
  REQUIRE(importer.flush(error));

  // The trace is still a .partial file; a reader must see what has been written.
  auto reader = Reader::open(importer.partial_path(), error);
  REQUIRE(reader != nullptr);
  CHECK(reader->info().partial);
  std::vector<pspstudio::trace::Record> records;
  REQUIRE(reader->chunks().size() == 1);
  REQUIRE(reader->read_chunk(0, records, error));
  CHECK(records.size() == 2);

  REQUIRE(importer.finish(error));
  CHECK_FALSE(fs::exists(importer.partial_path()));
}

TEST_CASE("a killed capture leaves a partial trace with a readable prefix") {
  const auto dir = fresh_dir("killed");
  const auto trace = dir / "killed.psptrace";

  write_frame_file(dir, 1, FrameType::telemetry, 1, telemetry_payload(1, 4));
  write_frame_file(dir, 2, FrameType::telemetry, 1, telemetry_payload(5, 4));

  {
    LiveImporter importer(dir.string(), trace.string(), {});
    std::string error;
    REQUIRE(importer.open(error));
    REQUIRE(importer.poll().ok);
    REQUIRE(importer.flush(error));
    // Destroyed without finish(): the writer's destructor flushes what it has
    // and leaves the .partial file behind.
  }

  CHECK_FALSE(fs::exists(trace));
  const std::string partial = trace.string() + ".partial";
  REQUIRE(fs::exists(partial));

  std::string error;
  auto reader = Reader::open(partial, error);
  REQUIRE(reader != nullptr);
  CHECK(reader->info().partial);
  Summary summary;
  REQUIRE(pspstudio::trace::summarize(*reader, summary, error));
  CHECK(summary.records == 8);
}

TEST_CASE("a bad frame file is quarantined and the capture continues") {
  const auto dir = fresh_dir("garbage");
  const auto trace = dir / "garbage.psptrace";

  {
    std::ofstream out(dir / "f-000001.bin", std::ios::binary);
    out << "not a PSP1 frame, just text long enough to fail a decode";
  }
  write_frame_file(dir, 2, FrameType::telemetry, 1, telemetry_payload(1, 2));

  LiveImporter importer(dir.string(), trace.string(), {});
  std::string error;
  REQUIRE(importer.open(error));

  const auto poll = importer.poll();
  CHECK(poll.ok);  // one bad file must not end a long capture
  CHECK(importer.total_quarantined() == 1);
  CHECK(poll.records == 3);  // marker + two samples
  CHECK(fs::exists(dir / "f-000001.bin.bad"));
  CHECK_FALSE(fs::exists(dir / "f-000001.bin"));

  REQUIRE(importer.finish(error));
  const auto records = read_all(trace.string());
  std::size_t quarantine_markers = 0;
  for (const auto& record : records) {
    if (record.type == pspstudio::trace::RecordType::marker &&
        static_cast<int>(record.payload[0]) == 3) {
      ++quarantine_markers;
    }
  }
  CHECK(quarantine_markers == 1);
}

TEST_CASE("a file that never becomes a valid frame is quarantined after the deadline") {
  const auto dir = fresh_dir("torn");
  const auto trace = dir / "torn.psptrace";

  auto full = pspstudio::protocol::encode(
      [] {
        FrameHeader header;
        header.type = FrameType::telemetry;
        header.stream_id = 1;
        return header;
      }(),
      telemetry_payload(1, 2));
  {
    std::ofstream out(dir / "f-000001.bin", std::ios::binary);
    out.write(reinterpret_cast<const char*>(full.data()),
              static_cast<std::streamsize>(full.size() - 5));  // torn tail
  }

  LiveImporter importer(dir.string(), trace.string(), {}, true, std::chrono::milliseconds(0));
  std::string error;
  REQUIRE(importer.open(error));

  const auto first = importer.poll();
  CHECK(first.ok);
  CHECK(importer.total_quarantined() == 0);  // first sighting only records it

  const auto second = importer.poll();
  CHECK(second.ok);
  CHECK(importer.total_quarantined() == 1);
  CHECK(fs::exists(dir / "f-000001.bin.bad"));
}
