#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pspstudio::ui {

/// Metadata of a recorded screen sequence: `meta.txt` beside the frames.
struct ScreenMeta {
  int width = 0;
  int height = 0;
  double fps = 0.0;
  std::size_t frames = 0;
};

/// One frame in the recorded format: 16-bit RGB565, little-endian.
struct ScreenFrame {
  std::vector<std::uint8_t> rgb565;
  int width = 0;
  int height = 0;
};

/// A directory of `meta.txt` and `frame-NNNN.raw` files. The source reads
/// files only; it never talks to the console or decodes a transport protocol.
class RecordedScreenSource {
 public:
  bool open(const std::string& directory, std::string& error);

  bool is_open() const { return open_; }
  const std::string& directory() const { return directory_; }
  const ScreenMeta& meta() const { return meta_; }
  std::size_t frame_count() const { return meta_.frames; }

  /// Reads `frame-NNNN.raw`; fails if the file is missing or its size is not
  /// `width * height * 2` bytes.
  bool read_frame(std::size_t index, ScreenFrame& frame, std::string& error) const;

 private:
  std::string directory_;
  ScreenMeta meta_{};
  bool open_ = false;
};

}  // namespace pspstudio::ui
