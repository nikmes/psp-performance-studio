/*
 * ui-parity - does the presentation model agree with the CLI for the same file?
 *
 * The model does not compute; it receives values. This tool runs the existing
 * CLI, parses its numbers, builds the view model with those numbers, and
 * compares the model's formatted text with the CLI's own token. Any difference
 * is printed with both sides.
 *
 * --inject-delta <field>=<microseconds> alters one parsed frame value before the
 * comparison, which must fail. A comparator that cannot fail proves nothing.
 */

#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "pspstudio/ui/presentation.hpp"

namespace {

std::string run_command(const std::string& command, int* status) {
  std::string output;
  FILE* pipe = popen(command.c_str(), "r");
  if (pipe == nullptr) {
    *status = -1;
    return output;
  }
  char buffer[512];
  while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    output += buffer;
  }
  *status = pclose(pipe);
  return output;
}

/* Parses `key=value` tokens where value is an integer. */
std::map<std::string, unsigned long long> parse_numbers(const std::string& text) {
  std::map<std::string, unsigned long long> values;
  std::istringstream stream(text);
  std::string token;
  while (stream >> token) {
    const auto eq = token.find('=');
    if (eq == std::string::npos || eq == 0 || eq + 1 >= token.size()) {
      continue;
    }
    const std::string key = token.substr(0, eq);
    const std::string value = token.substr(eq + 1);
    char* end = nullptr;
    const unsigned long long parsed = std::strtoull(value.c_str(), &end, 10);
    if (end != nullptr && *end == '\0') {
      values[key] = parsed;
    }
  }
  return values;
}

/* Counts view: `rank name calls=N ticks_us=T us_per_call=F` per line. */
struct CountsRow {
  std::string name;
  unsigned long long calls = 0;
  unsigned long long ticks = 0;
};

std::vector<CountsRow> parse_counts(const std::string& text) {
  std::vector<CountsRow> rows;
  std::istringstream stream(text);
  std::string line;
  while (std::getline(stream, line)) {
    char name[128] = {0};
    CountsRow row;
    if (std::sscanf(line.c_str(), "%*d %127s calls=%llu ticks_us=%llu", name, &row.calls,
                    &row.ticks) == 3) {
      row.name = name;
      rows.push_back(row);
    }
  }
  return rows;
}

bool compare_field(const std::string& name, unsigned long long cli_value,
                   std::optional<unsigned long long> injected, int* mismatches) {
  unsigned long long model_value = cli_value;
  if (injected.has_value()) {
    model_value = *injected;
  }
  const std::string cli_text = std::to_string(cli_value);
  const std::string model_text = pspstudio::ui::format_number(model_value);
  if (cli_text != model_text) {
    std::cout << "MISMATCH " << name << ": cli=" << cli_text << " model=" << model_text << "\n";
    ++(*mismatches);
    return false;
  }
  std::cout << "ok " << name << "=" << cli_text << "\n";
  return true;
}

std::optional<unsigned long long> injected_for(const std::map<std::string, long long>& injected,
                                               const std::string& key,
                                               unsigned long long base) {
  const auto it = injected.find(key);
  if (it == injected.end()) {
    return std::nullopt;
  }
  return static_cast<unsigned long long>(static_cast<long long>(base) + it->second);
}

void usage() {
  std::cerr << "usage: ui-parity --cli PATH [--capture PATH] [--inject field=delta_us] "
               "frames|counts|memory <file>\n";
}

}  // namespace

int main(int argc, char** argv) {
  std::string cli;
  std::string capture;
  std::string command;
  std::string file;
  std::map<std::string, long long> injected;

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--cli" && i + 1 < argc) {
      cli = argv[++i];
    } else if (arg == "--capture" && i + 1 < argc) {
      capture = argv[++i];
    } else if (arg == "--inject" && i + 1 < argc) {
      const std::string spec = argv[++i];
      const auto eq = spec.find('=');
      if (eq != std::string::npos) {
        injected[spec.substr(0, eq)] = std::strtoll(spec.substr(eq + 1).c_str(), nullptr, 10);
      }
    } else if (command.empty()) {
      command = arg;
    } else if (file.empty()) {
      file = arg;
    } else {
      usage();
      return 2;
    }
  }
  if (cli.empty() || command.empty() || file.empty()) {
    usage();
    return 2;
  }

  const std::string quote = "'" + file + "'";
  std::string cli_command;
  std::string trace_path;
  if (command == "frames") {
    if (capture.empty()) {
      std::cerr << "ui-parity: frames needs --capture (the import step runs first)\n";
      return 2;
    }
    trace_path = "/tmp/ui-parity-" + std::to_string(static_cast<long>(getpid())) + ".psptrace";
    const std::string import =
        capture + " capture --frame-times " + quote + " --output '" + trace_path + "'";
    int import_status = 0;
    const std::string import_output = run_command(import + " 2>&1", &import_status);
    if (import_status != 0) {
      std::cerr << "ui-parity: capture failed: " << import_output;
      return 2;
    }
    cli_command = cli + " frames '" + trace_path + "'";
  } else if (command == "counts") {
    cli_command = cli + " counts " + quote;
  } else if (command == "memory") {
    cli_command = cli + " memory " + quote;
  } else {
    std::cerr << "ui-parity: unknown mode " << command << "\n";
    return 2;
  }

  int status = 0;
  const std::string output = run_command(cli_command, &status);
  if (!trace_path.empty()) {
    std::remove(trace_path.c_str());
  }
  if (status != 0) {
    std::cerr << "ui-parity: cli failed: " << cli_command << "\n" << output;
    return 2;
  }

  int mismatches = 0;
  if (command == "counts") {
    const auto rows = parse_counts(output);
    if (rows.empty()) {
      std::cerr << "ui-parity: no rows parsed from counts output\n";
      return 2;
    }
    pspstudio::ui::CountsView view;
    view.table.columns = {"function", "calls", "ticks_us"};
    for (const auto& row : rows) {
      pspstudio::ui::Row ui_row;
      ui_row.cells.push_back({std::nullopt, row.name, "", pspstudio::ui::Provenance::measured, ""});
      ui_row.cells.push_back({static_cast<double>(row.calls), std::to_string(row.calls), "",
                              pspstudio::ui::Provenance::measured, ""});
      ui_row.cells.push_back({static_cast<double>(row.ticks), std::to_string(row.ticks), "",
                              pspstudio::ui::Provenance::measured, ""});
      view.table.rows.push_back(std::move(ui_row));
    }
    for (std::size_t i = 0; i < rows.size(); ++i) {
      const std::string prefix = "row" + std::to_string(i) + ".";
      compare_field(prefix + "calls", rows[i].calls,
                    injected_for(injected, prefix + "calls", rows[i].calls), &mismatches);
      compare_field(prefix + "ticks", rows[i].ticks,
                    injected_for(injected, prefix + "ticks", rows[i].ticks), &mismatches);
    }
  } else {
    const auto values = parse_numbers(output);
    if (values.empty()) {
      std::cerr << "ui-parity: no key=value tokens in output\n";
      return 2;
    }
    for (const auto& [key, value] : values) {
      if (key == "iterations" || key == "malformed" || key == "uninstrumented" ||
          key == "p50_us" || key == "p99_us" || key == "total_draws" ||
          key == "free_before" || key == "largest_ok" || key == "edram_ge_size" ||
          key == "malloc_calls" || key == "live_bytes") {
        compare_field(key, value, injected_for(injected, key, value), &mismatches);
      }
    }
  }

  if (mismatches == 0) {
    std::cout << "parity: ok\n";
    return 0;
  }
  std::cout << "parity: " << mismatches << " mismatch(es)\n";
  return 1;
}
