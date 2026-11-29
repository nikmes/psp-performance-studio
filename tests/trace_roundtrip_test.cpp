#include <doctest/doctest.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "pspstudio/trace/trace.hpp"

namespace {

using pspstudio::trace::Record;
using pspstudio::trace::RecordType;
using pspstudio::trace::Reader;
using pspstudio::trace::Writer;

std::filesystem::path temp_path(const std::string& name) {
  const auto path = std::filesystem::temp_directory_path() / ("pspstudio-" + name + ".psptrace");
  std::error_code ec;
  std::filesystem::remove(path, ec);
  std::filesystem::remove(path.string() + ".partial", ec);
  return path;
}

Record make_record(std::uint32_t seq, std::uint64_t ts, const std::string& payload = "sample") {
  Record record;
  record.type = RecordType::sample;
  record.stream_id = 1;
  record.seq = seq;
  record.device_ts_us = ts;
  record.host_ts_us = ts + 5;
  record.provenance = 1;
  record.quality = 0;
  record.payload.assign(reinterpret_cast<const std::byte*>(payload.data()),
                        reinterpret_cast<const std::byte*>(payload.data()) + payload.size());
  return record;
}

}  // namespace

TEST_CASE("a finished trace round-trips its records and metadata") {
  const auto path = temp_path("roundtrip");
  const std::vector<std::byte> metadata = {std::byte{'k'}, std::byte{'='}, std::byte{'v'}};

  {
    Writer writer(path.string(), metadata, 1234, 7);
    std::string error;
    REQUIRE(writer.open(error));
    REQUIRE(writer.add(make_record(1, 100), error));
    REQUIRE(writer.add(make_record(2, 200), error));
    REQUIRE(writer.add(make_record(3, 300, ""), error));
    REQUIRE(writer.finish(error));
  }

  std::string error;
  auto reader = Reader::open(path.string(), error);
  REQUIRE(reader != nullptr);
  CHECK_FALSE(reader->info().partial);
  CHECK(reader->info().metadata == metadata);
  CHECK(reader->info().created_utc_us == 1234);
  CHECK(reader->info().device_clock_id == 7);
  CHECK(reader->info().duration_us == 200);
  CHECK(reader->chunks().size() == 1);

  std::vector<Record> records;
  REQUIRE(reader->read_chunk(0, records, error));
  REQUIRE(records.size() == 3);
  CHECK(records[0].seq == 1);
  CHECK(records[1].device_ts_us == 200);
  CHECK(records[2].payload.empty());
  CHECK(records[0].host_ts_us == 105);
}

TEST_CASE("a small chunk target produces several chunks and an index that matches a rescan") {
  const auto path = temp_path("chunks");
  {
    Writer writer(path.string(), {}, 0, 0, 100);
    std::string error;
    REQUIRE(writer.open(error));
    for (std::uint32_t i = 0; i < 20; ++i) {
      REQUIRE(writer.add(make_record(i, 1000 + i * 10), error));
    }
    REQUIRE(writer.finish(error));
    CHECK(writer.chunk_count() > 1);
  }

  std::string error;
  auto reader = Reader::open(path.string(), error);
  REQUIRE(reader != nullptr);
  CHECK(reader->chunks().size() > 1);

  std::vector<pspstudio::trace::ChunkInfo> rebuilt;
  CHECK(Reader::rebuild_index(path.string(), rebuilt, error));
  REQUIRE(rebuilt.size() == reader->chunks().size());

  std::size_t total = 0;
  for (std::size_t i = 0; i < reader->chunks().size(); ++i) {
    std::vector<Record> records;
    REQUIRE(reader->read_chunk(i, records, error));
    total += records.size();
  }
  CHECK(total == 20);
}

TEST_CASE("an unfinished trace opens as partial and still yields its chunks") {
  const auto path = temp_path("partial");
  {
    Writer writer(path.string(), {}, 0, 0);
    std::string error;
    REQUIRE(writer.open(error));
    REQUIRE(writer.add(make_record(1, 50), error));
    REQUIRE(writer.add(make_record(2, 60), error));
    // No finish: the destructor leaves the partial file behind.
  }
  CHECK(std::filesystem::exists(path.string() + ".partial"));
  CHECK_FALSE(std::filesystem::exists(path.string()));

  std::string error;
  auto reader = Reader::open(path.string() + ".partial", error);
  REQUIRE(reader != nullptr);
  CHECK(reader->info().partial);
  REQUIRE(reader->chunks().size() == 1);

  std::vector<Record> records;
  REQUIRE(reader->read_chunk(0, records, error));
  CHECK(records.size() == 2);
}

TEST_CASE("a damaged chunk is reported instead of silently accepted") {
  const auto path = temp_path("damaged");
  {
    Writer writer(path.string(), {}, 0, 0);
    std::string error;
    REQUIRE(writer.open(error));
    REQUIRE(writer.add(make_record(1, 10, "abcdefgh"), error));
    REQUIRE(writer.finish(error));
  }

  std::string error;
  auto reader = Reader::open(path.string(), error);
  REQUIRE(reader != nullptr);
  REQUIRE(reader->chunks().size() == 1);
  const auto payload_offset = reader->chunks()[0].offset + 44;

  std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
  REQUIRE(file);
  file.seekp(static_cast<std::streamoff>(payload_offset), std::ios::beg);
  char original = 0;
  file.read(&original, 1);
  file.seekp(static_cast<std::streamoff>(payload_offset), std::ios::beg);
  file.put(static_cast<char>(original ^ 0x01));
  file.close();

  reader = Reader::open(path.string(), error);
  REQUIRE(reader != nullptr);
  std::vector<Record> records;
  CHECK_FALSE(reader->read_chunk(0, records, error));
  CHECK(error.find("checksum") != std::string::npos);
}

TEST_CASE("a file that is not a trace is rejected with a reason") {
  const auto path = temp_path("garbage");
  {
    std::ofstream out(path, std::ios::binary);
    out << "this is not a trace file, just some text that is long enough";
  }
  std::string error;
  CHECK(Reader::open(path.string(), error) == nullptr);
  CHECK(error.find("magic") != std::string::npos);
}

TEST_CASE("an empty trace with no records is still valid") {
  const auto path = temp_path("empty");
  {
    Writer writer(path.string(), {}, 0, 0);
    std::string error;
    REQUIRE(writer.open(error));
    REQUIRE(writer.finish(error));
  }
  std::string error;
  auto reader = Reader::open(path.string(), error);
  REQUIRE(reader != nullptr);
  CHECK(reader->chunks().empty());
  CHECK(reader->info().duration_us == 0);
}

TEST_CASE("a damaged chunk is a gap in the summary, not the end of it") {
  const auto path = temp_path("damaged-summary");
  {
    Writer writer(path.string(), {}, 0, 0, 100);  // small target: several chunks
    std::string error;
    REQUIRE(writer.open(error));
    for (std::uint32_t i = 0; i < 20; ++i) {
      REQUIRE(writer.add(make_record(i, 1000 + i * 10), error));
    }
    REQUIRE(writer.finish(error));
  }

  std::string error;
  auto reader = Reader::open(path.string(), error);
  REQUIRE(reader != nullptr);
  REQUIRE(reader->chunks().size() > 1);
  const auto payload_offset = reader->chunks()[0].offset + 44;

  {
    std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
    REQUIRE(file);
    file.seekp(static_cast<std::streamoff>(payload_offset), std::ios::beg);
    char original = 0;
    file.read(&original, 1);
    file.seekp(static_cast<std::streamoff>(payload_offset), std::ios::beg);
    file.put(static_cast<char>(original ^ 0x01));
  }

  reader = Reader::open(path.string(), error);
  REQUIRE(reader != nullptr);
  pspstudio::trace::Summary summary;
  REQUIRE(pspstudio::trace::summarize(*reader, summary, error));
  CHECK(summary.damaged_chunks == 1);
  CHECK(summary.records > 0);
  CHECK(summary.records < 20);
}
