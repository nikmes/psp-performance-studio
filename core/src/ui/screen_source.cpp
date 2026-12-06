#include "pspstudio/ui/screen_source.hpp"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>

namespace pspstudio::ui {
namespace {

std::string trim(std::string text) {
  const auto not_space = [](unsigned char ch) { return ch != ' ' && ch != '\t'; };
  text.erase(text.begin(), std::find_if(text.begin(), text.end(), not_space));
  text.erase(std::find_if(text.rbegin(), text.rend(), not_space).base(), text.end());
  return text;
}

bool parse_meta(const std::string& text, ScreenMeta& meta, std::string& error) {
  bool have_width = false;
  bool have_height = false;
  bool have_fps = false;
  bool have_frames = false;

  std::istringstream lines(text);
  std::string line;
  std::size_t number = 0;
  while (std::getline(lines, line)) {
    const auto hash = line.find('#');
    if (hash != std::string::npos) {
      line.erase(hash);
    }
    line = trim(line);
    if (line.empty()) {
      continue;
    }
    ++number;
    const auto eq = line.find('=');
    if (eq == std::string::npos) {
      error = "meta.txt line " + std::to_string(number) + ": expected key=value";
      return false;
    }
    const std::string key = trim(line.substr(0, eq));
    const std::string value = trim(line.substr(eq + 1));
    try {
      if (key == "width") {
        meta.width = std::stoi(value);
        have_width = true;
      } else if (key == "height") {
        meta.height = std::stoi(value);
        have_height = true;
      } else if (key == "fps") {
        meta.fps = std::stod(value);
        have_fps = true;
      } else if (key == "frames") {
        meta.frames = std::stoul(value);
        have_frames = true;
      }
    } catch (const std::exception&) {
      error = "meta.txt: invalid value for " + key;
      return false;
    }
  }

  if (!have_width) {
    error = "meta.txt: missing width";
    return false;
  }
  if (!have_height) {
    error = "meta.txt: missing height";
    return false;
  }
  if (!have_fps) {
    error = "meta.txt: missing fps";
    return false;
  }
  if (!have_frames) {
    error = "meta.txt: missing frames";
    return false;
  }
  if (meta.width <= 0 || meta.height <= 0) {
    error = "meta.txt: width and height must be positive";
    return false;
  }
  if (meta.fps <= 0.0) {
    error = "meta.txt: fps must be positive";
    return false;
  }
  if (meta.frames == 0) {
    error = "meta.txt: frames must be positive";
    return false;
  }
  return true;
}

}  // namespace

bool RecordedScreenSource::open(const std::string& directory, std::string& error) {
  directory_ = directory;
  meta_ = ScreenMeta{};
  open_ = false;

  std::ifstream in(directory_ + "/meta.txt", std::ios::binary);
  if (!in) {
    error = "cannot read " + directory_ + "/meta.txt";
    return false;
  }
  const std::string text((std::istreambuf_iterator<char>(in)),
                         std::istreambuf_iterator<char>());
  if (!parse_meta(text, meta_, error)) {
    return false;
  }
  open_ = true;
  return true;
}

bool RecordedScreenSource::read_frame(std::size_t index, ScreenFrame& frame,
                                      std::string& error) const {
  if (!open_) {
    error = "screen source is not open";
    return false;
  }
  if (index >= meta_.frames) {
    error = "frame index " + std::to_string(index) + " is beyond " +
            std::to_string(meta_.frames) + " frames";
    return false;
  }

  std::ostringstream name;
  name << directory_ << "/frame-" << std::setw(4) << std::setfill('0') << index << ".raw";
  const std::string path = name.str();

  std::ifstream in(path, std::ios::binary);
  if (!in) {
    error = "cannot read " + path;
    return false;
  }
  std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(in)),
                                 std::istreambuf_iterator<char>());
  const std::size_t expected =
      static_cast<std::size_t>(meta_.width) * static_cast<std::size_t>(meta_.height) * 2u;
  if (data.size() != expected) {
    error = path + ": expected " + std::to_string(expected) + " bytes, got " +
            std::to_string(data.size());
    return false;
  }

  frame.width = meta_.width;
  frame.height = meta_.height;
  frame.rgb565 = std::move(data);
  return true;
}

}  // namespace pspstudio::ui
