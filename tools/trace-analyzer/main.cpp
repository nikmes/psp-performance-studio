#include <iostream>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <map>
#include <optional>
#include <vector>

#include "pspstudio/analysis/bench_results.hpp"
#include "pspstudio/counters/counters.hpp"
#include "pspstudio/ge/list_file.hpp"
#include "pspstudio/mem/report.hpp"
#include "pspstudio/trace/frame_times.hpp"
#include "pspstudio/trace/timeline.hpp"
#include "pspstudio/trace/retention.hpp"
#include "pspstudio/symbols/elf.hpp"
#include "pspstudio/trace/trace.hpp"

namespace {

constexpr int kExitFailure = 1;

void print_help() {
  std::cout << R"(trace-analyzer — inspect a PSPTRACE recording

Usage:
  trace-analyzer verify <file>    Rebuild the index by scanning and compare it
                                  with the stored index.
  trace-analyzer summary <file>   Print the replay summary.
  trace-analyzer streams <file>   Per stream: sample count and the value range
                                  of 4-byte payloads, so a "measured" claim can
                                  be checked against the numbers.
  trace-analyzer hotpaths <trace> [--symbols name=path]... [--top 10]
                                  Rank PC samples by symbol; user and kernel
                                  counted separately, misses in `unknown`.
  trace-analyzer counts <file>    Rank instrumented functions by cost. Lines
                                  are `name calls ticks_us`; malformed lines are
                                  counted, never dropped.
  trace-analyzer bench <results-dir> [--baseline <dir>]
                                  Median benchmark rows, or verdicts against a
                                  baseline directory.
  trace-analyzer memory <memory.txt> [--allocations <allocations.txt>]
                                  Print a memmap inventory and, when given, an
                                  allocprobe report; unknown and malformed lines
                                  are counted.
  trace-analyzer timeline <trace>
                                  Join windows, build/wait splits and captured
                                  lists by index; classify each window against
                                  its own work group.
  trace-analyzer gelists <file> [--draw-opcode 0xNN]
                                  Count captured GE lists per opcode. Every word
                                  is one command; 0x04 is the draw command as
                                  measured by the DRAWS=0 experiment.
  trace-analyzer frames <trace>  Summarise gu-scene iteration records: count,
                                  p50 and p99 by nearest rank, total draws and
                                  the slowest iteration.
  trace-analyzer resolve <elf> [--base 0x...] <addr>...
                                  Resolve addresses against an ELF; prints the
                                  text size and `unknown` for misses.
  trace-analyzer symbols <elf> [--match TEXT]
                                  List function and object symbols with their
                                  sizes.
  trace-analyzer prune <dir> [--size 100M] [--age 1h]
                                  Apply rolling retention to a directory of
                                  traces. Pinned traces and *.partial are kept.

verify exists to prove the index is reproducible: the footer index and a full
chunk scan must agree, or the file is not trustworthy.
)";
}

int verify(const std::string& path) {
  std::vector<pspstudio::trace::ChunkInfo> rebuilt;
  std::string error;
  if (!pspstudio::trace::Reader::rebuild_index(path, rebuilt, error)) {
    std::cerr << "verify: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "verify: ok, " << rebuilt.size() << " chunks agree with the stored index\n";
  return 0;
}

int streams(const std::string& path) {
  std::string error;
  auto reader = pspstudio::trace::Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "streams: " << error << "\n";
    return kExitFailure;
  }
  struct Stats {
    std::size_t samples = 0;
    std::uint32_t min = 0xFFFFFFFFu;
    std::uint32_t max = 0;
    std::string name;
    int provenance = -1;
  };
  std::map<std::uint16_t, Stats> stats;

  for (std::size_t i = 0; i < reader->chunks().size(); ++i) {
    std::vector<pspstudio::trace::Record> records;
    if (!reader->read_chunk(i, records, error)) {
      continue;
    }
    for (const auto& record : records) {
      if (record.type == pspstudio::trace::RecordType::stream_info &&
          record.payload.size() > 21) {
        stats[record.stream_id].name.assign(
            reinterpret_cast<const char*>(record.payload.data() + 21), record.payload.size() - 21);
        stats[record.stream_id].provenance = static_cast<int>(record.payload[14]);
      }
      if (record.type != pspstudio::trace::RecordType::sample || record.payload.size() != 4) {
        continue;
      }
      const std::uint32_t value = static_cast<std::uint32_t>(record.payload[0]) |
                                  (static_cast<std::uint32_t>(record.payload[1]) << 8) |
                                  (static_cast<std::uint32_t>(record.payload[2]) << 16) |
                                  (static_cast<std::uint32_t>(record.payload[3]) << 24);
      auto& entry = stats[record.stream_id];
      ++entry.samples;
      entry.min = std::min(entry.min, value);
      entry.max = std::max(entry.max, value);
    }
  }

  for (const auto& [id, entry] : stats) {
    std::cout << "stream " << id << " (" << (entry.name.empty() ? "unnamed" : entry.name)
              << "): samples=" << entry.samples;
    if (entry.provenance >= 0) {
      std::cout << " provenance="
                << (entry.provenance == 1 ? "measured"
                                          : entry.provenance == 2 ? "synthetic" : "other");
    }
    if (entry.samples > 0) {
      std::cout << " min=" << entry.min << " max=" << entry.max
                << " span=" << (entry.max - entry.min);
    }
    std::cout << "\n";
  }
  return 0;
}

std::uint32_t payload_u32(const std::vector<std::byte>& payload, std::size_t at) {
  std::uint32_t value = 0;
  for (int i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(payload[at + static_cast<std::size_t>(i)]) << (8 * i);
  }
  return value;
}

struct ModuleRange {
  std::string name;
  std::uint32_t base = 0;
  std::uint32_t size = 0;
  std::optional<pspstudio::symbols::ElfSymbols> symbols;
};

int hotpaths(const std::string& path, int argc, char** argv) {
  std::map<std::string, std::string> symbol_files;
  std::size_t top = 10;
  for (int i = 3; i < argc; ++i) {  // argv[2] is the trace
    const std::string arg = argv[i];
    if (arg == "--symbols" && i + 1 < argc) {
      const std::string spec = argv[++i];
      const auto eq = spec.find('=');
      if (eq == std::string::npos) {
        std::cerr << "hotpaths: --symbols expects name=path\n";
        return 2;
      }
      symbol_files[spec.substr(0, eq)] = spec.substr(eq + 1);
    } else if (arg == "--top" && i + 1 < argc) {
      top = static_cast<std::size_t>(std::atoi(argv[++i]));
    } else {
      std::cerr << "hotpaths: unknown option " << arg << "\n";
      return 2;
    }
  }

  std::string error;
  auto reader = pspstudio::trace::Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "hotpaths: " << error << "\n";
    return kExitFailure;
  }

  std::vector<ModuleRange> modules;
  std::vector<std::pair<std::uint32_t, std::uint8_t>> samples;
  for (std::size_t i = 0; i < reader->chunks().size(); ++i) {
    std::vector<pspstudio::trace::Record> records;
    if (!reader->read_chunk(i, records, error)) {
      continue;
    }
    for (const auto& record : records) {
      if (record.type != pspstudio::trace::RecordType::event || record.payload.size() < 2) {
        continue;
      }
      const auto kind = static_cast<std::uint8_t>(record.payload[0]);
      if (kind == 2 && record.payload.size() >= 11) {
        ModuleRange module;
        module.base = payload_u32(record.payload, 1);
        module.size = payload_u32(record.payload, 5);
        const std::uint16_t name_len = static_cast<std::uint16_t>(
            static_cast<std::uint8_t>(record.payload[9]) |
            (static_cast<std::uint8_t>(record.payload[10]) << 8));
        if (record.payload.size() >= static_cast<std::size_t>(11) + name_len) {
          module.name.assign(reinterpret_cast<const char*>(record.payload.data() + 11), name_len);
        }
        modules.push_back(std::move(module));
      } else if (kind == 1 && record.payload.size() >= 6) {
        samples.emplace_back(payload_u32(record.payload, 1),
                             static_cast<std::uint8_t>(record.payload[5]));
      }
    }
  }

  for (auto& module : modules) {
    const auto it = symbol_files.find(module.name);
    if (it == symbol_files.end()) {
      continue;
    }
    std::ifstream in(it->second, std::ios::binary);
    if (!in) {
      continue;
    }
    std::vector<char> raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const auto span = std::span<const std::byte>(
        reinterpret_cast<const std::byte*>(raw.data()), raw.size());
    std::string elf_error;
    module.symbols = pspstudio::symbols::ElfSymbols::parse(span, elf_error);
  }

  std::map<std::string, std::size_t> user_counts;
  std::size_t kernel = 0;
  std::size_t unknown = 0;
  for (const auto& [epc, mode] : samples) {
    if (mode != 1) {
      ++kernel;
      continue;
    }
    std::string name = "unknown";
    for (const auto& module : modules) {
      if (epc < module.base || epc >= module.base + module.size) {
        continue;
      }
      name = module.name;
      if (module.symbols.has_value()) {
        auto symbol = module.symbols->resolve(module.base, epc);
        if (symbol == pspstudio::symbols::ElfSymbols::kUnknown) {
          /* ELF symbol values may already be link-time addresses. */
          symbol = module.symbols->resolve(0, epc);
        }
        if (symbol != pspstudio::symbols::ElfSymbols::kUnknown) {
          name = module.name + "!" + symbol;
        }
      }
      break;
    }
    if (name == "unknown") {
      ++unknown;
    } else {
      ++user_counts[name];
    }
  }

  std::vector<std::pair<std::string, std::size_t>> ranked(user_counts.begin(), user_counts.end());
  std::sort(ranked.begin(), ranked.end(),
            [](const auto& a, const auto& b) { return a.second > b.second; });
  const std::size_t user_total = samples.size() - kernel;
  std::cout << "samples " << samples.size() << " user " << user_total << " kernel " << kernel
            << "\n";
  for (std::size_t i = 0; i < ranked.size() && i < top; ++i) {
    const double share = user_total == 0 ? 0.0 : 100.0 * static_cast<double>(ranked[i].second) / static_cast<double>(user_total);
    std::cout << "  " << std::setw(6) << std::fixed << std::setprecision(1) << share << "%  "
              << ranked[i].second << "  " << ranked[i].first << "\n";
  }
  if (unknown > 0) {
    const double share = user_total == 0 ? 0.0 : 100.0 * static_cast<double>(unknown) / static_cast<double>(user_total);
    std::cout << "  " << std::setw(6) << std::fixed << std::setprecision(1) << share << "%  "
              << unknown << "  unknown\n";
  }
  return 0;
}

int prune(const std::string& directory, int argc, char** argv) {
  pspstudio::trace::RetentionPolicy policy;
  for (int i = 3; i < argc; ++i) {  // argv[2] is the directory
    const std::string arg = argv[i];
    if (arg == "--size" && i + 1 < argc) {
      const auto bytes = pspstudio::trace::parse_size(argv[++i]);
      if (!bytes) {
        std::cerr << "prune: bad --size\n";
        return 2;
      }
      policy.max_bytes = *bytes;
    } else if (arg == "--age" && i + 1 < argc) {
      const auto age = pspstudio::trace::parse_duration(argv[++i]);
      if (!age) {
        std::cerr << "prune: bad --age\n";
        return 2;
      }
      policy.max_age = *age;
    } else {
      std::cerr << "prune: unknown option " << arg << "\n";
      return 2;
    }
  }
  const auto outcome = pspstudio::trace::apply_retention(directory, policy);
  if (!outcome.ok) {
    std::cerr << "prune: " << outcome.error << "\n";
    return kExitFailure;
  }
  std::cout << "prune: deleted " << outcome.deleted << ", freed " << outcome.freed_bytes
            << " bytes, kept " << outcome.kept << "\n";
  return 0;
}

std::optional<pspstudio::symbols::ElfSymbols> load_elf(const std::string& path,
                                                      std::string& error) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    error = "cannot open " + path;
    return std::nullopt;
  }
  std::vector<char> raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  const auto span =
      std::span<const std::byte>(reinterpret_cast<const std::byte*>(raw.data()), raw.size());
  return pspstudio::symbols::ElfSymbols::parse(span, error);
}

int resolve(const std::string& path, int argc, char** argv) {
  std::uint32_t base = 0;
  std::vector<std::uint32_t> addresses;
  for (int i = 3; i < argc; ++i) {  // argv[2] is the ELF
    const std::string arg = argv[i];
    if (arg == "--base" && i + 1 < argc) {
      base = static_cast<std::uint32_t>(std::strtoul(argv[++i], nullptr, 0));
    } else {
      addresses.push_back(static_cast<std::uint32_t>(std::strtoul(arg.c_str(), nullptr, 0)));
    }
  }
  if (addresses.empty()) {
    std::cerr << "resolve: give at least one address\n";
    return 2;
  }

  std::string error;
  const auto table = load_elf(path, error);
  if (!table.has_value()) {
    std::cerr << "resolve: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "text_size=" << table->text_size()
            << " text_segment=" << table->text_segment_size() << "\n";
  for (const auto address : addresses) {
    std::cout << "0x" << std::hex << address << std::dec << " "
              << table->resolve(base, address) << "\n";
  }
  return 0;
}

int symbols(const std::string& path, int argc, char** argv) {
  std::string match;
  for (int i = 3; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--match" && i + 1 < argc) {
      match = argv[++i];
    } else {
      std::cerr << "symbols: unknown option " << arg << "\n";
      return 2;
    }
  }

  std::string error;
  const auto table = load_elf(path, error);
  if (!table.has_value()) {
    std::cerr << "symbols: " << error << "\n";
    return kExitFailure;
  }
  std::cout << "text_size=" << table->text_size()
            << " text_segment=" << table->text_segment_size() << "\n";
  for (const auto& symbol : table->symbols()) {
    if (!match.empty() && symbol.name.find(match) == std::string::npos) {
      continue;
    }
    std::cout << symbol.name << " 0x" << std::hex << symbol.value << std::dec << " "
              << symbol.size << "\n";
  }
  return 0;
}

bool is_inventory_key(const std::string& key) {
  static const char* const known[] = {
      "module",     "context",        "free_before",    "max_block_before", "ladder",
      "largest_ok", "free_after",     "max_block_after", "edram_ge_size",   "edram_ge_base",
      "edram_me",   "modules",        "done"};
  for (const char* each : known) {
    if (key == each) {
      return true;
    }
  }
  return false;
}

bool is_allocation_key(const std::string& key) {
  static const char* const known[] = {
      "module",          "scope",           "pattern",        "malloc_calls",
      "calloc_calls",    "realloc_calls",   "free_calls",     "requested_bytes",
      "live_bytes",      "peak_live_bytes", "table_overflow", "done"};
  for (const char* each : known) {
    if (key == each) {
      return true;
    }
  }
  return key.rfind("bucket_", 0) == 0;
}

int bench(const std::string& root, int argc, char** argv) {
  std::string baseline;
  for (int i = 3; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--baseline" && i + 1 < argc) {
      baseline = argv[++i];
    } else {
      std::cerr << "bench: unknown option " << arg << "\n";
      return 2;
    }
  }
  std::string error;
  if (baseline.empty()) {
    std::vector<pspstudio::analysis::BenchRow> rows;
    if (!pspstudio::analysis::load_results(root, rows, error)) {
      std::cerr << "bench: " << error << "\n";
      return kExitFailure;
    }
    for (const auto& row : rows) {
      std::cout << "bench=" << row.bench << " adapter=" << row.adapter
                << " window=" << row.window << " preswap_us=" << row.preswap_us
                << " frame_us=" << row.frame_us << " runs=" << row.runs << "\n";
    }
    return 0;
  }
  pspstudio::analysis::BenchComparison comparison;
  if (!pspstudio::analysis::compare_benchmarks(root, baseline, comparison, error)) {
    std::cerr << "bench: " << error << "\n";
    return kExitFailure;
  }
  for (const auto& row : comparison.rows) {
    std::cout << "bench=" << row.row.bench << " adapter=" << row.row.adapter
              << " baseline=" << row.baseline_preswap_us
              << " new=" << row.row.preswap_us << " delta=" << row.delta_percent
              << " verdict=" << pspstudio::analysis::to_string(row.kind) << "\n";
  }
  if (comparison.mixed_benchmarks != 0) {
    std::cout << "mixed_benchmarks=" << comparison.mixed_benchmarks << "\n";
  }
  return 0;
}

int memory(const std::string& path, int argc, char** argv) {
  std::string allocations_path;
  for (int i = 3; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--allocations" && i + 1 < argc) {
      allocations_path = argv[++i];
    } else {
      std::cerr << "memory: unknown option " << arg << "\n";
      return 2;
    }
  }

  std::ifstream inventory_in(path);
  if (!inventory_in) {
    std::cerr << "memory: cannot open " << path << "\n";
    return kExitFailure;
  }
  const std::string inventory_text((std::istreambuf_iterator<char>(inventory_in)),
                                   std::istreambuf_iterator<char>());
  const auto inventory = pspstudio::mem::parse_report(inventory_text);

  std::size_t unknown = 0;
  for (const auto& [key, value] : inventory.values) {
    static_cast<void>(value);
    if (!is_inventory_key(key)) {
      ++unknown;
    }
  }

  std::cout << "report " << path
            << (pspstudio::mem::is_done(inventory) ? " (complete)" : " (TRUNCATED)")
            << " unknown=" << unknown << " malformed=" << inventory.malformed
            << " duplicates=" << inventory.duplicates << "\n";
  std::cout << "context=" << (pspstudio::mem::find(inventory, "context")
                                  ? *pspstudio::mem::find(inventory, "context")
                                  : "?")
            << "\n";
  const auto free_before = pspstudio::mem::number_or(inventory, "free_before", 0);
  const auto max_before = pspstudio::mem::number_or(inventory, "max_block_before", 0);
  const auto free_after = pspstudio::mem::number_or(inventory, "free_after", 0);
  const auto max_after = pspstudio::mem::number_or(inventory, "max_block_after", 0);
  const auto largest = pspstudio::mem::number_or(inventory, "largest_ok", 0);
  std::cout << "free=" << free_before << "->" << free_after << "  max_block=" << max_before
            << "->" << max_after << "  largest_ok=" << largest << "\n";
  std::cout << "fragmentation=largest_ok(" << largest << ")/max_block_before(" << max_before
            << ")=";
  if (max_before == 0) {
    std::cout << "n/a";
  } else {
    std::cout << std::fixed << std::setprecision(3)
              << (static_cast<double>(largest) / static_cast<double>(max_before));
  }
  std::cout << std::defaultfloat << "\n";
  const auto* ladder = pspstudio::mem::find(inventory, "ladder");
  std::cout << "ladder=" << (ladder ? *ladder : "?") << "\n";
  const auto* ge_size = pspstudio::mem::find(inventory, "edram_ge_size");
  const auto* ge_base = pspstudio::mem::find(inventory, "edram_ge_base");
  const auto* me = pspstudio::mem::find(inventory, "edram_me");
  std::cout << "edram_ge=" << (ge_size ? *ge_size : "?") << "B at "
            << (ge_base ? *ge_base : "?") << "  edram_me=" << (me ? *me : "?") << "\n";

  if (allocations_path.empty()) {
    std::cout << "allocations=not provided\n";
    return 0;
  }

  std::ifstream allocations_in(allocations_path);
  if (!allocations_in) {
    std::cerr << "memory: cannot open " << allocations_path << "\n";
    return kExitFailure;
  }
  const std::string allocations_text((std::istreambuf_iterator<char>(allocations_in)),
                                     std::istreambuf_iterator<char>());
  const auto allocations = pspstudio::mem::parse_report(allocations_text);
  std::size_t alloc_unknown = 0;
  for (const auto& [key, value] : allocations.values) {
    static_cast<void>(value);
    if (!is_allocation_key(key)) {
      ++alloc_unknown;
    }
  }
  std::cout << "allocations " << allocations_path
            << (pspstudio::mem::is_done(allocations) ? " (complete)" : " (TRUNCATED)")
            << " unknown=" << alloc_unknown << " malformed=" << allocations.malformed
            << "\n";
  const auto scope = pspstudio::mem::find(allocations, "scope");
  const auto pattern = pspstudio::mem::find(allocations, "pattern");
  std::cout << "scope=" << (scope ? *scope : "?") << " pattern=" << (pattern ? *pattern : "?")
            << "\n";
  std::cout << "calls malloc=" << pspstudio::mem::number_or(allocations, "malloc_calls", 0)
            << " calloc=" << pspstudio::mem::number_or(allocations, "calloc_calls", 0)
            << " realloc=" << pspstudio::mem::number_or(allocations, "realloc_calls", 0)
            << " free=" << pspstudio::mem::number_or(allocations, "free_calls", 0) << "\n";
  std::cout << "bytes requested=" << pspstudio::mem::number_or(allocations, "requested_bytes", 0)
            << " live=" << pspstudio::mem::number_or(allocations, "live_bytes", 0)
            << " peak=" << pspstudio::mem::number_or(allocations, "peak_live_bytes", 0)
            << " overflow=" << pspstudio::mem::number_or(allocations, "table_overflow", 0) << "\n";
  for (int bucket = 0; bucket < 16; ++bucket) {
    const std::string calls_key = "bucket_" + std::to_string(bucket) + "_calls";
    const std::string live_key = "bucket_" + std::to_string(bucket) + "_live";
    const auto* calls = pspstudio::mem::find(allocations, calls_key);
    const auto* live = pspstudio::mem::find(allocations, live_key);
    if (calls == nullptr && live == nullptr) {
      continue;
    }
    std::cout << calls_key << "=" << (calls ? *calls : "0") << " " << live_key << "="
              << (live ? *live : "0") << "\n";
  }
  return 0;
}

int timeline(const std::string& path) {
  std::string error;
  auto reader = pspstudio::trace::Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "timeline: " << error << "\n";
    return kExitFailure;
  }

  std::map<std::uint32_t, pspstudio::trace::TimelineWindow> windows;
  struct ListFacts {
    std::uint32_t words = 0;
    std::uint32_t commands = 0;
    std::uint32_t draws = 0;
  };
  std::map<std::uint32_t, ListFacts> lists;

  for (std::size_t i = 0; i < reader->chunks().size(); ++i) {
    std::vector<pspstudio::trace::Record> records;
    if (!reader->read_chunk(i, records, error)) {
      continue;
    }
    for (const auto& record : records) {
      if (record.type != pspstudio::trace::RecordType::event || record.payload.size() < 1) {
        continue;
      }
      const auto kind = static_cast<std::uint8_t>(record.payload[0]);
      if (kind == 3 && record.payload.size() == 21) {
        auto& window = windows[payload_u32(record.payload, 1)];
        window.index = payload_u32(record.payload, 1);
        window.elapsed_us = payload_u32(record.payload, 5);
        window.draws = payload_u32(record.payload, 9);
      } else if (kind == 5 && record.payload.size() == 13) {
        auto& window = windows[payload_u32(record.payload, 1)];
        window.index = payload_u32(record.payload, 1);
        window.build_us = payload_u32(record.payload, 5);
        window.wait_us = payload_u32(record.payload, 9);
        window.has_split = true;
      } else if (kind == 4 && record.payload.size() == 17) {
        ListFacts facts;
        facts.words = payload_u32(record.payload, 5);
        facts.commands = payload_u32(record.payload, 9);
        facts.draws = payload_u32(record.payload, 13);
        lists[payload_u32(record.payload, 1)] = facts;
      }
    }
  }

  if (windows.empty()) {
    std::cerr << "timeline: no window records in " << path << "\n";
    return kExitFailure;
  }

  std::vector<pspstudio::trace::TimelineWindow> ordered;
  ordered.reserve(windows.size());
  for (const auto& [index, window] : windows) {
    static_cast<void>(index);
    ordered.push_back(window);
  }
  const auto classes = pspstudio::trace::classify(ordered);

  std::map<std::string, std::size_t> totals;
  std::size_t joined = 0;
  for (std::size_t i = 0; i < ordered.size(); ++i) {
    const auto& window = ordered[i];
    ++totals[pspstudio::trace::class_name(classes[i])];
    std::cout << "i=" << window.index << " elapsed=" << window.elapsed_us;
    if (window.has_split) {
      std::cout << " build=" << window.build_us << " wait=" << window.wait_us;
    } else {
      std::cout << " build=- wait=-";
    }
    std::cout << " draws=";
    if (pspstudio::trace::is_uninstrumented(window.draws)) {
      std::cout << "-";
    } else {
      std::cout << window.draws;
    }
    std::cout << " class=" << pspstudio::trace::class_name(classes[i]);
    const auto list = lists.find(window.index);
    if (list != lists.end()) {
      ++joined;
      std::cout << " list=" << list->second.words << "w/" << list->second.commands << "c/"
                << list->second.draws << "d";
    } else {
      std::cout << " list=-";
    }
    std::cout << "\n";
  }

  std::size_t orphans = 0;
  for (const auto& [index, facts] : lists) {
    static_cast<void>(facts);
    if (windows.find(index) == windows.end()) {
      ++orphans;
    }
  }

  std::cout << "windows=" << ordered.size();
  for (const auto& [name, total] : totals) {
    std::cout << " " << name << "=" << total;
  }
  std::cout << " lists=" << lists.size() << " joined=" << joined << " orphans=" << orphans;
  if (totals.count("uniform") != 0) {
    std::cout << " (uniform, no outlier)";
  }
  std::cout << "\n";
  return 0;
}

int gelists(const std::string& path, int argc, char** argv) {
  /* Measured 2026-11-30: a ten-draw list has forty more words and ten more
   * occurrences of 0x04 than the same list with draws disabled. */
  int draw_opcode = 0x04;
  for (int i = 3; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--draw-opcode" && i + 1 < argc) {
      draw_opcode = static_cast<int>(std::strtoul(argv[++i], nullptr, 0));
    } else {
      std::cerr << "gelists: unknown option " << arg << "\n";
      return 2;
    }
  }

  std::ifstream in(path, std::ios::binary);
  if (!in) {
    std::cerr << "gelists: cannot open " << path << "\n";
    return kExitFailure;
  }
  std::vector<char> raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  const auto bytes =
      std::span<const std::byte>(reinterpret_cast<const std::byte*>(raw.data()), raw.size());

  pspstudio::ge::ListFile file;
  std::string error;
  if (!pspstudio::ge::parse_lists(bytes, file, error)) {
    std::cerr << "gelists: " << error << "\n";
    return kExitFailure;
  }

  std::uint64_t words_total = 0;
  std::uint64_t commands_total = 0;
  std::map<int, std::uint64_t> totals;

  std::cout << "lists " << file.lists.size() << "  malformed " << file.malformed << "\n";
  for (const auto& list : file.lists) {
    const auto histogram = pspstudio::ge::walk(list.words);
    words_total += list.words.size();
    commands_total += histogram.commands;
    std::cout << "list index=" << list.index << " elapsed_us=" << list.elapsed_us
              << " words=" << list.words.size() << " commands=" << histogram.commands << "\n";
    for (const auto& [opcode, count] : histogram.counts) {
      totals[opcode] += count;
    }
  }

  std::cout << "opcodes (one command per word):\n";
  for (const auto& [opcode, count] : totals) {
    std::cout << "  0x" << std::hex << std::setw(2) << std::setfill('0') << opcode << std::dec
              << std::setfill(' ') << "  " << count;
    if (draw_opcode >= 0 && opcode == draw_opcode) {
      std::cout << "  (draw)";
    }
    std::cout << "\n";
  }
  std::cout << "words_total=" << words_total << " commands_total=" << commands_total << "\n";
  return 0;
}

int frames(const std::string& path) {
  std::string error;
  auto reader = pspstudio::trace::Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "frames: " << error << "\n";
    return kExitFailure;
  }

  std::vector<std::uint32_t> elapsed;
  std::uint64_t total_draws = 0;
  std::size_t malformed = 0;
  std::size_t uninstrumented = 0;
  std::uint32_t slowest_index = 0;
  std::uint32_t slowest_us = 0;

  for (std::size_t i = 0; i < reader->chunks().size(); ++i) {
    std::vector<pspstudio::trace::Record> records;
    if (!reader->read_chunk(i, records, error)) {
      continue;
    }
    for (const auto& record : records) {
      if (record.type != pspstudio::trace::RecordType::event || record.payload.size() < 1 ||
          static_cast<std::uint8_t>(record.payload[0]) != 3) {
        continue;
      }
      if (record.payload.size() != 21) {
        ++malformed;
        continue;
      }
      const std::uint32_t index = payload_u32(record.payload, 1);
      const std::uint32_t duration = payload_u32(record.payload, 5);
      const std::uint32_t draws = payload_u32(record.payload, 9);
      elapsed.push_back(duration);
      if (duration > slowest_us) {
        slowest_us = duration;
        slowest_index = index;
      }
      if (pspstudio::trace::is_uninstrumented(draws)) {
        ++uninstrumented;
      } else {
        total_draws += draws;
      }
    }
  }

  if (elapsed.empty() && malformed == 0) {
    std::cerr << "frames: no iteration records in " << path << "\n";
    return kExitFailure;
  }

  auto sorted = elapsed;
  std::sort(sorted.begin(), sorted.end());
  std::cout << "iterations " << elapsed.size() << "  malformed " << malformed
            << "  uninstrumented " << uninstrumented << "\n";
  std::cout << "p50_us=" << pspstudio::trace::percentile(sorted, 50)
            << " p99_us=" << pspstudio::trace::percentile(sorted, 99)
            << " total_draws=" << total_draws << " slowest_index=" << slowest_index
            << " slowest_us=" << slowest_us << "\n";
  return 0;
}

int counts(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    std::cerr << "counts: cannot open " << path << "\n";
    return kExitFailure;
  }
  std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  const auto table = pspstudio::counters::parse(text);
  if (table.entries.empty()) {
    std::cerr << "counts: no functions in " << path << "\n";
    return kExitFailure;
  }
  std::cout << pspstudio::counters::format(table, pspstudio::counters::rank(table));
  return 0;
}

int summary(const std::string& path) {
  std::string error;
  auto reader = pspstudio::trace::Reader::open(path, error);
  if (reader == nullptr) {
    std::cerr << "summary: " << error << "\n";
    return kExitFailure;
  }
  pspstudio::trace::Summary result;
  if (!pspstudio::trace::summarize(*reader, result, error)) {
    std::cerr << "summary: " << error << "\n";
    return kExitFailure;
  }
  std::cout << pspstudio::trace::format_summary(path, result);
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string> args(argv + 1, argv + argc);
  if (args.empty() || args[0] == "--help" || args[0] == "-h") {
    print_help();
    return args.empty() ? 2 : 0;
  }
  if (args[0] == "--version") {
    std::cout << "trace-analyzer 0.1.0 (host)\n";
    return 0;
  }
  if (args.size() < 2) {
    std::cerr << "trace-analyzer: " << args[0] << " needs a file\n";
    return 2;
  }
  if (args[0] == "verify") {
    return verify(args[1]);
  }
  if (args[0] == "summary") {
    return summary(args[1]);
  }
  if (args[0] == "hotpaths") {
    return hotpaths(args[1], argc, argv);
  }
  if (args[0] == "counts") {
    return counts(args[1]);
  }
  if (args[0] == "frames") {
    return frames(args[1]);
  }
  if (args[0] == "bench") {
    return bench(args[1], argc, argv);
  }
  if (args[0] == "memory") {
    return memory(args[1], argc, argv);
  }
  if (args[0] == "timeline") {
    return timeline(args[1]);
  }
  if (args[0] == "gelists") {
    return gelists(args[1], argc, argv);
  }
  if (args[0] == "resolve") {
    return resolve(args[1], argc, argv);
  }
  if (args[0] == "symbols") {
    return symbols(args[1], argc, argv);
  }
  if (args[0] == "streams") {
    return streams(args[1]);
  }
  if (args[0] == "prune") {
    return prune(args[1], argc, argv);
  }
  std::cerr << "unknown command: " << args[0] << "\n";
  print_help();
  return 2;
}
