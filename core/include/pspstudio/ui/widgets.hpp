#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "pspstudio/ui/presentation.hpp"

namespace pspstudio::ui {

/// LED meter: whole segments lit, exact value always printed beside it.
struct LedMeter {
  int segments = 10;
  double value = 0.0;  // 0..1
  std::string unit;
  Provenance provenance = Provenance::measured;
};

struct LedRender {
  int lit = 0;
  std::string text;  // value, unit, provenance marker
};

LedRender render_led(const LedMeter& meter);

/// Dot-matrix readout on a 5x7 grid. Unsupported characters render as a frame,
/// never as a space, so a missing glyph is visible.
struct DotMatrix {
  std::string text;
  Provenance provenance = Provenance::measured;
};

std::string render_dotmatrix_svg(const DotMatrix& matrix, int x, int y, int scale);

/// Oscilloscope: min/max decimation per column; a gap stays a gap.
struct Sample {
  double value = 0.0;
  bool gap = false;
};

struct Oscilloscope {
  int width = 200;
  std::vector<Sample> samples;
};

struct OscRender {
  std::vector<std::pair<double, double>> minmax;  // one per column
  std::vector<bool> gap;                          // one per column
  std::string path;                               // SVG polyline segments
};

OscRender decimate(const Oscilloscope& scope);
std::string render_oscilloscope_svg(const Oscilloscope& scope, int x, int y, int w, int h);

/// Memory map: kinds are distinct by pattern and label, not only by colour.
enum class RegionKind { main_ram, ge_edram, me_memory, unknown };

struct Region {
  std::string name;
  std::uint64_t start = 0;
  std::uint64_t size = 0;
  RegionKind kind = RegionKind::unknown;
};

struct MemoryMap {
  std::uint64_t total = 0;
  std::vector<Region> regions;
};

std::string render_memory_map_svg(const MemoryMap& map, int x, int y, int w, int h);
std::string render_memory_map_text(const MemoryMap& map);

/// Timeline: one x-scale for every lane; overlapping spans keep input order.
struct Span {
  std::uint64_t start = 0;
  std::uint64_t end = 0;
  std::string label;
  int kind = 0;
};

struct Timeline {
  std::uint64_t total = 0;
  std::vector<std::vector<Span>> lanes;
};

std::string render_timeline_svg(const Timeline& timeline, int x, int y, int w, int h);

/// Palette from ui.md; every use pairs colour with text or shape.
namespace palette {
inline constexpr const char* cyan = "#00DDFF";
inline constexpr const char* phosphor = "#39FF65";
inline constexpr const char* amber = "#FFB000";
inline constexpr const char* white = "#EEEEEE";
inline constexpr const char* purple = "#CF62FF";
inline constexpr const char* red = "#FF4949";
}  // namespace palette

}  // namespace pspstudio::ui
