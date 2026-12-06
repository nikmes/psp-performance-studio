#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <fstream>
#include <iterator>

#include "pspstudio/protocol/frame.hpp"
#include "pspstudio/protocol/payload.hpp"
#include "pspstudio/protocol/session_files.hpp"
#include "pspstudio/protocol/session_meta.hpp"
#include "pspstudio/sim/simulator.hpp"
#include "pspstudio/trace/live_import.hpp"
#include "pspstudio/ge/list_file.hpp"
#include "pspstudio/trace/frame_times.hpp"
#include "pspstudio/trace/retention.hpp"
#include "pspstudio/trace/samples.hpp"
#include "pspstudio/trace/trace.hpp"
#include "pspstudio/version.hpp"

namespace {

using pspstudio::sim::Options;
using pspstudio::trace::Reader;
using pspstudio::trace::Record;
using pspstudio::trace::Writer;

constexpr int kExitUsage = 2;
constexpr int kExitFailure = 1;

void print_help() {
  std::cout << R"(psp-studio-cli — headless capture and replay

Usage:
  psp-studio-cli --version
  psp-studio-cli capture --frame-times <iterations.txt> --output <file>
                                  Import gu-scene per-iteration records as
                                  kind-3 events; malformed lines are counted.
  psp-studio-cli capture --frame-times <iterations.txt> --ge-lists <lists.bin> --output <file>
                                  Also attach captured GE lists as kind-4 events,
                                  joined to windows by index.
  psp-studio-cli capture --simulator --output <file> [--duration 10s]
                         [--seed 1] [--rate 60] [--drop-every <n>]
  psp-studio-cli capture ... [--identity <dir>]
                                  Embed the session identity (SESS record) read
                                  from a fetched session directory.
  psp-studio-cli replay <file> --summary
  psp-studio-cli identity-request --dir <dir> [--nonce N]
                                  Write hello.bin for the target agent.
  psp-studio-cli identity --dir <dir> [--device auto|psp|vita]
                                  Decode hello-ack.bin and caps.bin; a device
                                  mismatch is a named error.

capture writes a PSPTRACE from a deterministic synthetic source. Its records
are labelled synthetic; nothing captured here came from hardware.
replay reopens a trace and prints a summary that is stable for a given file.

Hardware capture is not implemented yet; it needs the target agent.
)";
}

bool parse_duration(const std::string& text, std::uint64_t& out_us) {
  if (text.size() < 2) {
    return false;
  }
  std::size_t digits = text.size();
  std::uint64_t scale = 0;
  if (text.size() >= 2 && text.compare(text.size() - 2, 2, "ms") == 0) {
    scale = 1000;
    digits -= 2;
  } else if (text.back() == 's') {
    scale = 1000000;
    digits -= 1;
  } else {
    return false;
  }
  std::uint64_t value = 0;
  const auto result = std::from_chars(text.data(), text.data() + digits, value);
  if (result.ec != std::errc() || value == 0) {
    return false;
  }
  out_us = value * scale;
  return true;
}

bool take_value(const std::vector<std::string>& args, std::size_t index, std::string& out) {
  if (index + 1 >= args.size()) {
    return false;
  }
  out = args[index + 1];
  return true;
}

/// Text lines first, then the binary session record, separated by a newline so
/// the records stay findable inside the opaque metadata block.
std::vector<std::byte> metadata_bytes(std::string_view text,
                                      const std::vector<std::byte>& session_meta) {
  std::vector<std::byte> out;
  out.reserve(text.size() + session_meta.size() + 1);
  for (const char ch : text) {
    out.push_back(static_cast<std::byte>(ch));
  }
  if (!session_meta.empty() && (out.empty() || out.back() != std::byte{'\n'})) {
    out.push_back(std::byte{'\n'});
  }
  out.insert(out.end(), session_meta.begin(), session_meta.end());
  return out;
}

int import_frames(const std::string& frames_path, const std::string& output, bool pin,
                  const std::vector<std::byte>& session_meta);
int import_frame_times(const std::string& path, const std::string& output, bool pin,
                       const std::string& ge_lists,
                       const std::vector<std::byte>& session_meta);
int import_samples(const std::string& path, const std::string& output,
                   const std::vector<std::byte>& session_meta);
int run_live(const std::string& directory, const std::string& output, std::uint64_t duration_us,
             const pspstudio::trace::RetentionPolicy& retention, bool pin,
             const std::vector<std::byte>& session_meta);

int run_capture(const std::vector<std::string>& args) {
  Options options;
  std::string output;
  std::string frames;
  std::string samples_path;
  std::string frame_times;
  std::string ge_lists;
  std::string watch;
  std::string identity_dir;
  bool simulator = false;
  bool pin = false;
  pspstudio::trace::RetentionPolicy retention;

  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string& arg = args[i];
    std::string value;
    if (arg == "--simulator") {
      simulator = true;
    } else if (arg == "--output" && take_value(args, i, value)) {
      output = value;
      ++i;
    } else if (arg == "--frames" && take_value(args, i, value)) {
      frames = value;
      ++i;
    } else if (arg == "--samples" && take_value(args, i, value)) {
      samples_path = value;
      ++i;
    } else if (arg == "--frame-times" && take_value(args, i, value)) {
      frame_times = value;
      ++i;
    } else if (arg == "--ge-lists" && take_value(args, i, value)) {
      ge_lists = value;
      ++i;
    } else if (arg == "--watch" && take_value(args, i, value)) {
      watch = value;
      ++i;
    } else if (arg == "--identity" && take_value(args, i, value)) {
      identity_dir = value;
      ++i;
    } else if (arg == "--retain-size" && take_value(args, i, value)) {
      const auto bytes = pspstudio::trace::parse_size(value);
      if (!bytes) {
        std::cerr << "capture: bad --retain-size " << value << "\n";
        return kExitUsage;
      }
      retention.max_bytes = *bytes;
      ++i;
    } else if (arg == "--retain-age" && take_value(args, i, value)) {
      const auto age = pspstudio::trace::parse_duration(value);
      if (!age) {
        std::cerr << "capture: bad --retain-age " << value << "\n";
        return kExitUsage;
      }
      retention.max_age = *age;
      ++i;
    } else if (arg == "--pin") {
      pin = true;
    } else if (arg == "--duration" && take_value(args, i, value)) {
      if (!parse_duration(value, options.duration_us)) {
        std::cerr << "capture: bad duration " << value << "\n";
        return kExitUsage;
      }
      ++i;
    } else if (arg == "--seed" && take_value(args, i, value)) {
      options.seed = static_cast<std::uint32_t>(std::strtoul(value.c_str(), nullptr, 10));
      ++i;
    } else if (arg == "--rate" && take_value(args, i, value)) {
      options.rate_hz = static_cast<std::uint32_t>(std::strtoul(value.c_str(), nullptr, 10));
      ++i;
    } else if (arg == "--drop-every" && take_value(args, i, value)) {
      options.drop_every = static_cast<std::uint32_t>(std::strtoul(value.c_str(), nullptr, 10));
      ++i;
    } else {
      std::cerr << "capture: unknown or incomplete option " << arg << "\n";
      return kExitUsage;
    }
  }

  if (output.empty()) {
    std::cerr << "capture: --output is required\n";
    return kExitUsage;
  }

  std::vector<std::byte> session_meta;
  if (!identity_dir.empty()) {
    pspstudio::protocol::SessionIdentity identity;
    const auto load = pspstudio::protocol::load_session_identity(identity_dir, identity);
    if (!load.ok) {
      std::cerr << "capture: identity: " << load.code << ": " << load.detail << "\n";
      return kExitFailure;
    }
    session_meta = pspstudio::protocol::encode_session_meta_record(
        pspstudio::protocol::session_meta_from_identity(identity));
  }

  if (!samples_path.empty()) {
    return import_samples(samples_path, output, session_meta);
  }
  if (!ge_lists.empty() && frame_times.empty()) {
    std::cerr << "capture: --ge-lists needs --frame-times to join against\n";
    return kExitUsage;
  }
  if (!frame_times.empty()) {
    return import_frame_times(frame_times, output, pin, ge_lists, session_meta);
  }
  if (!watch.empty()) {
    return run_live(watch, output, options.duration_us, retention, pin, session_meta);
  }
  if (!frames.empty()) {
    return import_frames(frames, output, pin, session_meta);
  }
  if (!simulator) {
    std::cerr << "capture: pass --simulator, --frames <file> or --watch <dir>\n";
    return kExitUsage;
  }

  const std::string metadata = "source=simulator\nseed=" + std::to_string(options.seed) +
                               "\nrate_hz=" + std::to_string(options.rate_hz) + "\n";
  const auto meta_bytes = metadata_bytes(metadata, session_meta);
  const auto created = static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(
          std::chrono::system_clock::now().time_since_epoch())
          .count());

  Writer writer(output, meta_bytes, created, 0);
  std::string error;
  if (!writer.open(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }

  const auto records = pspstudio::sim::generate(options);
  for (const Record& record : records) {
    if (!writer.add(record, error)) {
      std::cerr << "capture: " << error << "\n";
      return kExitFailure;
    }
  }
  if (!writer.finish(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  if (pin && !pspstudio::trace::set_pinned(output, true, error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }

  std::cout << "captured " << records.size() << " records to " << output << "\n";
  return 0;
}

std::vector<std::byte> read_file_bytes(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return {};
  }
  std::vector<char> raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::vector<std::byte> out;
  out.reserve(raw.size());
  for (const char ch : raw) {
    out.push_back(static_cast<std::byte>(ch));
  }
  return out;
}

int import_frames(const std::string& frames_path, const std::string& output, bool pin,
                  const std::vector<std::byte>& session_meta) {
  const auto bytes = read_file_bytes(frames_path);
  if (bytes.empty()) {
    std::cerr << "capture: cannot read " << frames_path << "\n";
    return kExitFailure;
  }

  std::vector<pspstudio::trace::Record> records;
  std::string error;
  if (!pspstudio::trace::records_from_frames(bytes, records, error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }

  const std::string metadata = "source=frames\nframes_file=" + frames_path + "\n";
  const auto meta_bytes = metadata_bytes(metadata, session_meta);

  pspstudio::trace::Writer writer(output, meta_bytes, 0, 0);
  if (!writer.open(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  for (const auto& record : records) {
    if (!writer.add(record, error)) {
      std::cerr << "capture: " << error << "\n";
      return kExitFailure;
    }
  }
  if (!writer.finish(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  if (pin && !pspstudio::trace::set_pinned(output, true, error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "imported " << records.size() << " records from " << frames_path << ": " << output
            << "\n";
  return 0;
}

/// Watches a directory of frames and appends them to a trace as they arrive.
int run_live(const std::string& directory, const std::string& output,
             std::uint64_t duration_us, const pspstudio::trace::RetentionPolicy& retention,
             bool pin, const std::vector<std::byte>& session_meta) {
  const std::string metadata = "source=live\nwatch_dir=" + directory + "\n";
  const auto meta_bytes = metadata_bytes(metadata, session_meta);

  pspstudio::trace::LiveImporter importer(directory, output, meta_bytes);
  std::string error;
  if (!importer.open(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }

  const std::string trace_dir =
      std::filesystem::path(output).parent_path().empty() ? "." : std::filesystem::path(output).parent_path().string();

  const auto start = std::chrono::steady_clock::now();
  auto last_flush = start;
  std::size_t last_reported = 0;
  for (;;) {
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - start);
    if (static_cast<std::uint64_t>(elapsed.count()) >= duration_us) {
      break;
    }
    const auto poll = importer.poll();
    if (!poll.ok) {
      std::cerr << "capture: " << poll.error << "\n";
      return kExitFailure;
    }
    if (importer.total_records() != last_reported) {
      last_reported = importer.total_records();
    }
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_flush).count() >= 500) {
      if (!importer.flush(error)) {
        std::cerr << "capture: " << error << "\n";
        return kExitFailure;
      }
      last_flush = now;
      const auto pruned = pspstudio::trace::apply_retention(trace_dir, retention);
      if (!pruned.ok) {
        std::cerr << "capture: retention: " << pruned.error << "\n";
      } else if (pruned.deleted != 0) {
        std::cerr << "  retention: deleted " << pruned.deleted << " trace(s), freed "
                  << pruned.freed_bytes << " bytes\n";
      }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }

  if (!importer.add_marker(pspstudio::trace::MarkerKind::capture_stop, 0, error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  if (!importer.finish(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  if (pin) {
    if (!pspstudio::trace::set_pinned(output, true, error)) {
      std::cerr << "capture: " << error << "\n";
      return kExitFailure;
    }
  }
  const auto final_prune = pspstudio::trace::apply_retention(trace_dir, retention);
  if (!final_prune.ok) {
    std::cerr << "capture: retention: " << final_prune.error << "\n";
  }
  std::cout << "live capture wrote " << importer.total_records() << " records from "
            << importer.total_frames() << " frames to " << output << "\n";
  return 0;
}

std::vector<std::byte> event_payload(const std::uint8_t kind, const std::uint32_t a,
                                    const std::uint32_t b, const std::uint8_t c,
                                    const std::string& name) {
  std::vector<std::byte> payload;
  payload.push_back(static_cast<std::byte>(kind));
  if (kind == 1) {  // sample: epc, mode
    for (int i = 0; i < 4; ++i) payload.push_back(static_cast<std::byte>((a >> (8 * i)) & 0xFF));
    payload.push_back(static_cast<std::byte>(c));
  } else {  // module: base, size, name
    for (int i = 0; i < 4; ++i) payload.push_back(static_cast<std::byte>((a >> (8 * i)) & 0xFF));
    for (int i = 0; i < 4; ++i) payload.push_back(static_cast<std::byte>((b >> (8 * i)) & 0xFF));
    payload.push_back(static_cast<std::byte>(name.size() & 0xFF));
    payload.push_back(static_cast<std::byte>((name.size() >> 8) & 0xFF));
    for (const char ch : name) payload.push_back(static_cast<std::byte>(ch));
  }
  return payload;
}

std::vector<std::byte> split_payload(const pspstudio::trace::FrameTime& frame) {
  std::vector<std::byte> payload(13);
  payload[0] = std::byte{5};
  const std::uint32_t values[3] = {frame.index, frame.build_us, frame.wait_us};
  for (int field = 0; field < 3; ++field) {
    for (int i = 0; i < 4; ++i) {
      payload[1 + field * 4 + i] = static_cast<std::byte>((values[field] >> (8 * i)) & 0xFF);
    }
  }
  return payload;
}

std::vector<std::byte> list_payload(const pspstudio::ge::CaptureList& list,
                                    std::uint32_t commands, std::uint32_t draw_commands) {
  std::vector<std::byte> payload(17);
  payload[0] = std::byte{4};
  const std::uint32_t values[4] = {list.index, static_cast<std::uint32_t>(list.words.size()),
                                   commands, draw_commands};
  for (int field = 0; field < 4; ++field) {
    for (int i = 0; i < 4; ++i) {
      payload[1 + field * 4 + i] = static_cast<std::byte>((values[field] >> (8 * i)) & 0xFF);
    }
  }
  return payload;
}

std::vector<std::byte> frame_payload(const pspstudio::trace::FrameTime& frame) {
  std::vector<std::byte> payload(21);
  payload[0] = std::byte{3};
  const std::uint32_t values[5] = {frame.index, frame.elapsed_us, frame.draws, frame.vertices,
                                   frame.teximages};
  for (int field = 0; field < 5; ++field) {
    for (int i = 0; i < 4; ++i) {
      payload[1 + field * 4 + i] =
          static_cast<std::byte>((values[field] >> (8 * i)) & 0xFF);
    }
  }
  return payload;
}

int import_frame_times(const std::string& path, const std::string& output, bool pin,
                       const std::string& ge_lists,
                       const std::vector<std::byte>& session_meta) {
  const auto bytes = read_file_bytes(path);
  if (bytes.empty()) {
    std::cerr << "capture: cannot read " << path << "\n";
    return kExitFailure;
  }
  const std::string text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  std::string error;
  const auto table = pspstudio::trace::parse_frame_times(text, error);
  if (!table.has_value()) {
    std::cerr << "capture: " << error << " in " << path << "\n";
    return kExitFailure;
  }

  pspstudio::ge::ListFile lists;
  bool have_lists = false;
  if (!ge_lists.empty()) {
    const auto list_bytes = read_file_bytes(ge_lists);
    if (list_bytes.empty()) {
      std::cerr << "capture: cannot read " << ge_lists << "; windows only\n";
    } else {
      std::string list_error;
      if (!pspstudio::ge::parse_lists(list_bytes, lists, list_error)) {
        std::cerr << "capture: " << list_error << " in " << ge_lists << "; windows only\n";
      } else {
        have_lists = true;
      }
    }
  }

  std::string metadata = "source=frame_times\nframes=" +
                         std::to_string(table->frames.size()) +
                         "\nmalformed=" + std::to_string(table->malformed) + "\n";
  if (have_lists) {
    metadata += "lists=" + std::to_string(lists.lists.size()) +
                "\nlists_malformed=" + std::to_string(lists.malformed) + "\n";
  }
  const auto meta_bytes = metadata_bytes(metadata, session_meta);

  pspstudio::trace::Writer writer(output, meta_bytes, 0, 0);
  if (!writer.open(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  static_cast<void>(pin);  // accepted for compatibility; nothing to pin yet

  std::uint64_t timestamp = 0;
  for (const auto& frame : table->frames) {
    pspstudio::trace::Record record;
    record.type = pspstudio::trace::RecordType::event;
    record.payload = frame_payload(frame);
    record.device_ts_us = timestamp;
    record.provenance = 1;  // measured
    timestamp += frame.elapsed_us;
    if (!writer.add(record, error)) {
      std::cerr << "capture: " << error << "\n";
      return kExitFailure;
    }
    if (frame.has_split) {
      pspstudio::trace::Record split;
      split.type = pspstudio::trace::RecordType::event;
      split.payload = split_payload(frame);
      split.device_ts_us = timestamp;
      split.provenance = 1;
      if (!writer.add(split, error)) {
        std::cerr << "capture: " << error << "\n";
        return kExitFailure;
      }
    }
  }

  if (have_lists) {
    for (const auto& list : lists.lists) {
      const auto histogram = pspstudio::ge::walk(list.words);
      const auto draw = histogram.counts.find(0x04);
      const std::uint32_t draw_commands = draw == histogram.counts.end() ? 0 : draw->second;
      pspstudio::trace::Record record;
      record.type = pspstudio::trace::RecordType::event;
      record.payload = list_payload(list, histogram.commands, draw_commands);
      record.provenance = 1;
      if (!writer.add(record, error)) {
        std::cerr << "capture: " << error << "\n";
        return kExitFailure;
      }
    }
  }
  if (!writer.finish(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "imported " << table->frames.size() << " iterations from " << path;
  if (table->malformed > 0) {
    std::cout << " (" << table->malformed << " malformed lines)";
  }
  if (have_lists) {
    std::cout << " and " << lists.lists.size() << " lists";
  }
  std::cout << " to " << output << "\n";
  return 0;
}

int import_samples(const std::string& path, const std::string& output,
                   const std::vector<std::byte>& session_meta) {
  const auto bytes = read_file_bytes(path);
  if (bytes.empty()) {
    std::cerr << "capture: cannot read " << path << "\n";
    return kExitFailure;
  }
  std::string error;
  const auto file = pspstudio::trace::SamplesFile::parse(bytes, error);
  if (!file.has_value()) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  if (file->rate_hz == 0) {
    std::cerr << "capture: sampler ran with rate 0; nothing to import\n";
    return kExitFailure;
  }

  const std::string metadata = "source=sampler\nrate_hz=" + std::to_string(file->rate_hz) +
                               "\ndropped=" + std::to_string(file->dropped) + "\n";
  const auto meta_bytes = metadata_bytes(metadata, session_meta);

  pspstudio::trace::Writer writer(output, meta_bytes, 0, 0);
  if (!writer.open(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }

  for (const auto& module : file->modules) {
    pspstudio::trace::Record record;
    record.type = pspstudio::trace::RecordType::event;
    record.payload = event_payload(2, module.base, module.size, 0, module.name);
    if (!writer.add(record, error)) {
      std::cerr << "capture: " << error << "\n";
      return kExitFailure;
    }
  }

  const std::uint32_t interval_us = 1000000u / file->rate_hz;
  for (std::size_t i = 0; i < file->samples.size(); ++i) {
    pspstudio::trace::Record record;
    record.type = pspstudio::trace::RecordType::event;
    record.payload = event_payload(1, file->samples[i].epc, 0, file->samples[i].mode, "");
    record.device_ts_us = file->start_ts + i * interval_us;
    if (!writer.add(record, error)) {
      std::cerr << "capture: " << error << "\n";
      return kExitFailure;
    }
  }
  if (!writer.finish(error)) {
    std::cerr << "capture: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "imported " << file->samples.size() << " samples from " << file->modules.size()
            << " modules, dropped=" << file->dropped << "\n";
  return 0;
}


std::string hex_u32(std::uint32_t value) {
  char text[16];
  std::snprintf(text, sizeof(text), "0x%08X", static_cast<unsigned>(value));
  return text;
}

std::string hex_u64(std::uint64_t value) {
  char text[24];
  std::snprintf(text, sizeof(text), "0x%016llX", static_cast<unsigned long long>(value));
  return text;
}

std::string caps_text(std::uint64_t features) {
  struct Bit {
    std::uint64_t mask;
    const char* name;
  };
  static constexpr Bit kBits[] = {
      {pspstudio::protocol::capability::kStreamingTelemetry, "streaming-telemetry"},
      {pspstudio::protocol::capability::kEvents, "events"},
      {pspstudio::protocol::capability::kBulkObjects, "bulk-objects"},
      {pspstudio::protocol::capability::kCompression, "compression"},
      {pspstudio::protocol::capability::kCrashFlush, "crash-flush"},
      {pspstudio::protocol::capability::kMemoryStickFallback, "memory-stick-fallback"},
      {pspstudio::protocol::capability::kPerStreamRates, "per-stream-rates"},
      {pspstudio::protocol::capability::kKernelAssisted, "kernel-assisted"},
  };
  std::string text;
  for (const auto& bit : kBits) {
    if ((features & bit.mask) == 0) {
      continue;
    }
    if (!text.empty()) {
      text += ',';
    }
    text += bit.name;
  }
  const std::uint64_t unknown = features & ~pspstudio::protocol::capability::kKnownMask;
  if (unknown != 0) {
    if (!text.empty()) {
      text += ',';
    }
    text += "unknown-bits=" + hex_u64(unknown);
  }
  return text.empty() ? "none" : text;
}

int run_identity_request(const std::vector<std::string>& args) {
  std::string dir;
  std::uint32_t nonce = 0;
  for (std::size_t i = 0; i < args.size(); ++i) {
    std::string value;
    if (args[i] == "--dir" && take_value(args, i, value)) {
      dir = value;
      ++i;
    } else if (args[i] == "--nonce" && take_value(args, i, value)) {
      const auto result = std::from_chars(value.data(), value.data() + value.size(), nonce);
      if (result.ec != std::errc()) {
        std::cerr << "identity-request: bad --nonce " << value << "\n";
        return kExitUsage;
      }
      ++i;
    } else {
      std::cerr << "identity-request: unknown or incomplete option " << args[i] << "\n";
      return kExitUsage;
    }
  }
  if (dir.empty()) {
    std::cerr << "identity-request: --dir is required\n";
    return kExitUsage;
  }

  pspstudio::protocol::Hello hello;
  hello.version_major = 1;
  hello.version_minor = 1;
  hello.host_nonce = nonce;
  std::string error;
  if (!pspstudio::protocol::write_hello_request(dir, hello, error)) {
    std::cerr << "identity-request: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "wrote " << (std::filesystem::path(dir) / pspstudio::protocol::kHelloFile).string()
            << ": version " << static_cast<int>(hello.version_major) << '.'
            << static_cast<int>(hello.version_minor) << ", nonce " << nonce << "\n";
  return 0;
}

int run_identity(const std::vector<std::string>& args) {
  std::string dir;
  std::string device = "auto";
  for (std::size_t i = 0; i < args.size(); ++i) {
    std::string value;
    if (args[i] == "--dir" && take_value(args, i, value)) {
      dir = value;
      ++i;
    } else if (args[i] == "--device" && take_value(args, i, value)) {
      device = value;
      ++i;
    } else {
      std::cerr << "identity: unknown or incomplete option " << args[i] << "\n";
      return kExitUsage;
    }
  }
  if (dir.empty()) {
    std::cerr << "identity: --dir is required\n";
    return kExitUsage;
  }
  std::uint16_t requested = 0;
  if (!pspstudio::protocol::parse_device_request(device, requested)) {
    std::cerr << "identity: --device must be auto, psp or vita\n";
    return kExitUsage;
  }

  pspstudio::protocol::SessionIdentity session;
  const auto load = pspstudio::protocol::load_session_identity(dir, session);
  if (!load.ok) {
    std::cerr << "identity: " << load.code << ": " << load.detail << "\n";
    return kExitFailure;
  }
  const std::string mismatch =
      pspstudio::protocol::check_requested_device(requested, session.ack.device_type);
  if (!mismatch.empty()) {
    std::cerr << "identity: " << mismatch << "\n";
    return kExitFailure;
  }

  const auto& ack = session.ack;
  const auto& caps = session.caps;
  std::cout << "dir=" << std::filesystem::path(dir).string() << "\n";
  std::cout << "device_type=" << pspstudio::protocol::device_type_name(ack.device_type) << " ("
            << ack.device_type << ")\n";
  std::cout << "model=" << ack.model << "\n";
  std::cout << "firmware=" << (ack.firmware.empty() ? "(unavailable)" : ack.firmware) << "\n";
  std::cout << "backend_version=" << hex_u32(ack.backend_version) << "\n";
  std::cout << "handshake_version=" << static_cast<int>(ack.version_major) << '.'
            << static_cast<int>(ack.version_minor) << "\n";
  std::cout << "host_nonce=" << ack.host_nonce << "\n";
  std::cout << "metric_registry_version=" << caps.metric_registry_version << "\n";
  std::cout << "caps_features=" << hex_u64(caps.features) << "\n";
  std::cout << "caps=" << caps_text(caps.features) << "\n";
  return 0;
}

int run_replay(const std::vector<std::string>& args) {
  std::string path;
  bool summary = false;
  for (const auto& arg : args) {
    if (arg == "--summary") {
      summary = true;
    } else if (path.empty()) {
      path = arg;
    } else {
      std::cerr << "replay: unexpected argument " << arg << "\n";
      return kExitUsage;
    }
  }
  if (path.empty()) {
    std::cerr << "replay: a trace path is required\n";
    return kExitUsage;
  }

  std::string error;
  auto reader = Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "replay: " << error << "\n";
    return kExitFailure;
  }

  pspstudio::trace::Summary result;
  if (!pspstudio::trace::summarize(*reader, result, error)) {
    std::cerr << "replay: " << error << "\n";
    return kExitFailure;
  }
  static_cast<void>(summary);  // accepted for compatibility; replay always summarises
  std::cout << pspstudio::trace::format_summary(path, result);
  const auto session = pspstudio::protocol::find_session_meta(reader->info().metadata);
  if (session.has_value()) {
    std::cout << "  device_type: "
              << pspstudio::protocol::device_type_name(session->device_type) << "\n";
    std::cout << "  model: " << session->model << "\n";
    std::cout << "  firmware: "
              << (session->firmware.empty() ? "(unavailable)" : session->firmware) << "\n";
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string> args;
  args.reserve(static_cast<std::size_t>(argc > 0 ? argc - 1 : 0));
  for (int i = 1; i < argc; ++i) {
    args.emplace_back(argv[i]);
  }

  if (args.empty()) {
    print_help();
    return 0;
  }
  if (args[0] == "--version") {
    std::cout << "psp-studio-cli " << pspstudio::version_string() << '\n';
    return 0;
  }
  if (args[0] == "--help" || args[0] == "-h") {
    print_help();
    return 0;
  }

  const std::vector<std::string> rest(args.begin() + 1, args.end());
  if (args[0] == "capture") {
    return run_capture(rest);
  }
  if (args[0] == "replay") {
    return run_replay(rest);
  }
  if (args[0] == "identity-request") {
    return run_identity_request(rest);
  }
  if (args[0] == "identity") {
    return run_identity(rest);
  }

  std::cerr << "unknown command: " << args[0] << "\n\n";
  print_help();
  return kExitUsage;
}
