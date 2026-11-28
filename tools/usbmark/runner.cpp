#include "runner.hpp"

#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

#include "sha256.hpp"

namespace pspstudio::usbmark {
namespace {

namespace fs = std::filesystem;

constexpr const char* kDirName = "usbmark";
constexpr const char* kResultName = "result.txt";
constexpr const char* kRequestName = "request.txt";
constexpr const char* kDataName = "data.bin";
constexpr const char* kProbeName = "usbmark.prx";

std::string read_file(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream buffer;
  buffer << in.rdbuf();
  return buffer.str();
}

void write_text(const fs::path& path, const std::string& text) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out.write(text.data(), static_cast<std::streamsize>(text.size()));
}

std::string request_text(const Options& options) {
  std::ostringstream out;
  out << "direction=" << to_string(options.direction) << "\n";
  out << "block_bytes=" << options.block_bytes << "\n";
  out << "total_bytes=" << options.total_bytes << "\n";
  out << "duration_ms=" << options.duration.count() << "\n";
  out << "warmup_ms=" << options.warmup.count() << "\n";
  out << "verify=" << (options.verify ? 1 : 0) << "\n";
  out << "data_path=host0:/usbmark/" << kDataName << "\n";
  out << "result_path=host0:/usbmark/" << kResultName << "\n";
  return out.str();
}

}  // namespace

bool prepare_host_dir(const Options& options, std::string& error) {
  std::error_code ec;
  const fs::path dir = fs::path(options.host_root) / kDirName;
  fs::create_directories(dir, ec);
  if (ec) {
    error = "cannot create " + dir.string() + ": " + ec.message();
    return false;
  }

  const fs::path probe_src = options.probe;
  if (!fs::exists(probe_src, ec)) {
    error = "probe not found: " + probe_src.string();
    return false;
  }
  fs::copy_file(probe_src, dir / kProbeName, fs::copy_options::overwrite_existing, ec);
  if (ec) {
    error = "cannot copy the probe to " + dir.string() + ": " + ec.message();
    return false;
  }

  if (options.direction == Direction::read) {
    std::size_t size = options.total_bytes;
    if (size == 0) {
      size = 4u * 1024u * 1024u;
    }
    const fs::path data = dir / kDataName;
    if (!fs::exists(data, ec) || fs::file_size(data, ec) != size) {
      write_text(data, pattern_bytes(size));
      if (ec) {
        error = "cannot write " + data.string() + ": " + ec.message();
        return false;
      }
    }
  }
  return true;
}

bool wait_ready(const Options& options, int tries) {
  const std::string command = options.pspsh + " -p " + std::to_string(options.port) +
                              " -e \"echo ready\" 2>/dev/null";
  for (int i = 0; i < tries; ++i) {
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe != nullptr) {
      char buffer[128];
      std::string output;
      while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
      }
      pclose(pipe);
      if (output.find("ready") != std::string::npos) {
        return true;
      }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
  }
  return false;
}

RunResult run_once(const Options& options, const std::string& host_root, int index) {
  RunResult result;
  result.index = index;

  const fs::path dir = fs::path(host_root) / kDirName;
  const fs::path result_path = dir / kResultName;
  std::error_code ec;
  fs::remove(result_path, ec);
  write_text(dir / kRequestName, request_text(options));

  int pipe_fds[2] = {-1, -1};
  if (pipe(pipe_fds) != 0) {
    result.fail_reason = "pipe_failed";
    return result;
  }

  const pid_t pid = fork();
  if (pid < 0) {
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    result.fail_reason = "fork_failed";
    return result;
  }

  if (pid == 0) {
    dup2(pipe_fds[0], STDIN_FILENO);
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    const fs::path log = dir / "pspsh.log";
    const int log_fd = open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (log_fd >= 0) {
      dup2(log_fd, STDOUT_FILENO);
      dup2(log_fd, STDERR_FILENO);
      close(log_fd);
    }
    const std::string port = std::to_string(options.port);
    execlp(options.pspsh.c_str(), options.pspsh.c_str(), "-p", port.c_str(),
           static_cast<char*>(nullptr));
    _exit(127);
  }

  close(pipe_fds[0]);
  const std::string command = "./usbmark/" + std::string(kProbeName) + "\n";
  if (write(pipe_fds[1], command.data(), command.size()) < 0) {
    result.fail_reason = "write_failed";
  }

  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(options.run_timeout_s);
  std::string text;
  bool got = false;
  while (std::chrono::steady_clock::now() < deadline) {
    if (fs::exists(result_path, ec)) {
      text = read_file(result_path);
      if (text.find("done=1") != std::string::npos || text.find("result=fail") != std::string::npos) {
        got = true;
        break;
      }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }

  const std::string close_command = "close\n";
  if (write(pipe_fds[1], close_command.data(), close_command.size()) < 0) {
    // The shell may already be gone; the result is what matters.
  }
  close(pipe_fds[1]);

  int status = 0;
  for (int i = 0; i < 50; ++i) {
    const pid_t done = waitpid(pid, &status, WNOHANG);
    if (done == pid) {
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  if (waitpid(pid, &status, WNOHANG) == 0) {
    kill(pid, SIGTERM);
  }

  if (!got) {
    result.fail_reason = "no_result";
    return result;
  }

  std::string error;
  if (!parse_result(text, result, error)) {
    result.ok = false;
    result.fail_reason = error;
    return result;
  }
  result.index = index;
  return result;
}

std::string probe_hash(const std::string& probe_path) {
  const std::string bytes = read_file(probe_path);
  return bytes.empty() ? std::string() : sha256_hex(bytes);
}

}  // namespace pspstudio::usbmark
