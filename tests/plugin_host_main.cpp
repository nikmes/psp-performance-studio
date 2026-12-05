#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "pspstudio/plugin/host.hpp"

int main(int argc, char** argv) {
  if (argc != 4) {
    std::cerr << "usage: plugin-host <plugin> <counts> <out-dir>\n";
    return 2;
  }

  const std::string out_dir = argv[3];
  std::filesystem::create_directories(out_dir);

  pspstudio::plugin::Plugin plugin;
  const auto report = plugin.open(argv[1]);
  if (!report) {
    std::cerr << "load failed: " << pspstudio::plugin::to_string(report.status) << ": "
              << report.error << "\n";
    return 1;
  }

  pspstudio::plugin::Plugin::RunOutcome outcome;
  if (!plugin.run(argv[2], out_dir, outcome)) {
    std::cerr << "run failed: status " << outcome.status << ": " << outcome.message << "\n";
    return 1;
  }

  std::ifstream in(out_dir + "/counts.csv", std::ios::binary);
  if (!in) {
    std::cerr << "no counts.csv in " << out_dir << "\n";
    return 1;
  }
  const std::string got((std::istreambuf_iterator<char>(in)),
                        std::istreambuf_iterator<char>());
  const std::string expected = "hot_loop,10,1000\nlight_loop,40,200\n";
  if (got != expected) {
    std::cerr << "counts.csv differs\n--- expected ---\n"
              << expected << "--- got ---\n"
              << got << "---\n";
    return 1;
  }

  std::cout << "plugin-host: ok (" << outcome.message << ")\n";
  return 0;
}
