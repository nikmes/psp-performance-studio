#include "pspstudio/ui/widgets.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace pspstudio::ui {
namespace {

std::string fixed(double value, int decimals = 2) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
  return buffer;
}

std::string escape(const std::string& text) {
  std::string out;
  for (const char c : text) {
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else out += c;
  }
  return out;
}

/* 5x7 glyphs; '/' separates rows, '#' lights a cell. */
struct Glyph {
  char c;
  const char* rows;
};

const Glyph kGlyphs[] = {
    {'0', "01110/10001/10011/10101/11001/10001/01110"},
    {'1', "00100/01100/00100/00100/00100/00100/01110"},
    {'2', "01110/10001/00001/00010/00100/01000/11111"},
    {'3', "11110/00001/00001/01110/00001/00001/11110"},
    {'4', "00010/00110/01010/10010/11111/00010/00010"},
    {'5', "11111/10000/11110/00001/00001/10001/01110"},
    {'6', "00110/01000/10000/11110/10001/10001/01110"},
    {'7', "11111/00001/00010/00100/01000/01000/01000"},
    {'8', "01110/10001/10001/01110/10001/10001/01110"},
    {'9', "01110/10001/10001/01111/00001/00010/01100"},
    {'.', "00000/00000/00000/00000/00000/00110/00110"},
    {'-', "00000/00000/00000/11111/00000/00000/00000"},
    {'%', "11001/11010/00010/00100/01000/01011/10011"},
    {' ', "00000/00000/00000/00000/00000/00000/00000"},
    {'E', "11111/10000/10000/11110/10000/10000/11111"},
    {'S', "01111/10000/10000/01110/00001/00001/11110"},
    {'T', "11111/00100/00100/00100/00100/00100/00100"},
    {'A', "01110/10001/10001/11111/10001/10001/10001"},
    {'U', "10001/10001/10001/10001/10001/10001/01110"},
    {'N', "10001/11001/10101/10011/10001/10001/10001"},
    {'M', "10001/11011/10101/10101/10001/10001/10001"},
    {'I', "11111/00100/00100/00100/00100/00100/11111"},
    {'L', "10000/10000/10000/10000/10000/10000/11111"},
    {'V', "10001/10001/10001/10001/10001/01010/00100"},
    {'?', "01110/10001/00001/00010/00100/00000/00100"},
};

std::vector<std::string> glyph_rows(char c) {
  for (const auto& glyph : kGlyphs) {
    if (glyph.c == c) {
      std::vector<std::string> rows;
      std::string row;
      for (const char* p = glyph.rows; *p != '\0'; ++p) {
        if (*p == '/') {
          rows.push_back(row);
          row.clear();
        } else {
          row += *p;
        }
      }
      rows.push_back(row);
      return rows;
    }
  }
  /* Unsupported character: a visible frame, never a blank. */
  return {"#####", "#   #", "#   #", "#   #", "#   #", "#   #", "#####"};
}

std::string dotmatrix_cell(char c, int x0, int y0, int scale) {
  std::string svg;
  const auto rows = glyph_rows(c);
  for (int r = 0; r < 7; ++r) {
    for (int col = 0; col < 5; ++col) {
      const char cell = rows[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)];
      if (cell != '#' && cell != '1') {
        continue;
      }
      svg += "<rect x=\"" + std::to_string(x0 + col * scale) + "\" y=\"" +
             std::to_string(y0 + r * scale) + "\" width=\"" + std::to_string(scale) +
             "\" height=\"" + std::to_string(scale) + "\"/>";
    }
  }
  return svg;
}

const char* kind_pattern(RegionKind kind) {
  switch (kind) {
    case RegionKind::main_ram:
      return "solid";
    case RegionKind::ge_edram:
      return "diagonal";
    case RegionKind::me_memory:
      return "dots";
    case RegionKind::unknown:
      return "hatch";
  }
  return "unknown";
}

const char* kind_label(RegionKind kind) {
  switch (kind) {
    case RegionKind::main_ram:
      return "main RAM";
    case RegionKind::ge_edram:
      return "GE eDRAM";
    case RegionKind::me_memory:
      return "ME memory";
    case RegionKind::unknown:
      return "unknown";
  }
  return "unknown";
}

}  // namespace

LedRender render_led(const LedMeter& meter) {
  LedRender result;
  const int segments = meter.segments > 0 ? meter.segments : 0;
  double value = meter.value;
  value = std::clamp(value, 0.0, 1.0);
  result.lit = static_cast<int>(std::lround(value * static_cast<double>(segments)));
  if (result.lit > segments) result.lit = segments;
  const bool percent = meter.unit == "%";
  const std::string number = fixed(percent ? value * 100.0 : value, percent ? 0 : 2);
  result.text = number + " " + meter.unit + " " + provenance_label(meter.provenance);
  return result;
}

std::string render_dotmatrix_svg(const DotMatrix& matrix, int x, int y, int scale) {
  std::string svg = "<g fill=\"" + std::string(palette::cyan) + "\">";
  int cursor = x;
  for (const char c : matrix.text) {
    svg += dotmatrix_cell(c, cursor, y, scale);
    cursor += 6 * scale;
  }
  svg += "</g>";
  return svg;
}

OscRender decimate(const Oscilloscope& scope) {
  OscRender render;
  if (scope.width <= 0 || scope.samples.empty()) {
    return render;
  }
  const std::size_t n = scope.samples.size();
  render.minmax.resize(static_cast<std::size_t>(scope.width));
  render.gap.assign(static_cast<std::size_t>(scope.width), false);
  for (int column = 0; column < scope.width; ++column) {
    const std::size_t begin = static_cast<std::size_t>(column) * n / static_cast<std::size_t>(scope.width);
    std::size_t end = static_cast<std::size_t>(column + 1) * n / static_cast<std::size_t>(scope.width);
    if (end <= begin) {
      end = begin + 1;
    }
    if (end > n) {
      end = n;
    }
    bool gap = true;
    double low = 0.0;
    double high = 0.0;
    for (std::size_t i = begin; i < end; ++i) {
      if (scope.samples[i].gap) {
        continue;
      }
      if (gap) {
        low = high = scope.samples[i].value;
        gap = false;
      } else {
        low = std::min(low, scope.samples[i].value);
        high = std::max(high, scope.samples[i].value);
      }
    }
    render.gap[static_cast<std::size_t>(column)] = gap;
    render.minmax[static_cast<std::size_t>(column)] = {low, high};
  }
  return render;
}

std::string render_oscilloscope_svg(const Oscilloscope& scope, int x, int y, int w, int h) {
  const auto render = decimate(scope);
  if (render.minmax.empty()) {
    return "<g/>";
  }
  double low = render.minmax.front().first;
  double high = render.minmax.front().second;
  for (std::size_t i = 0; i < render.minmax.size(); ++i) {
    if (render.gap[i]) continue;
    low = std::min(low, render.minmax[i].first);
    high = std::max(high, render.minmax[i].second);
  }
  if (high == low) {
    high = low + 1.0;
  }
  auto y_of = [&](double value) {
    return static_cast<double>(y + h) - (value - low) / (high - low) * static_cast<double>(h);
  };

  std::string svg = "<g>";
  std::string polyline;
  double last_x = 0.0;
  double last_y = 0.0;
  bool have_last = false;
  for (std::size_t i = 0; i < render.minmax.size(); ++i) {
    if (render.gap[i]) {
      if (!polyline.empty()) {
        svg += "<polyline fill=\"none\" stroke=\"" + std::string(palette::phosphor) +
               "\" points=\"" + polyline + "\"/>";
        polyline.clear();
      }
      have_last = false;
      continue;
    }
    const double cx = static_cast<double>(x) +
                      (static_cast<double>(i) + 0.5) * static_cast<double>(w) /
                          static_cast<double>(render.minmax.size());
    const double top = y_of(render.minmax[i].second);
    const double bottom = y_of(render.minmax[i].first);
    svg += "<line x1=\"" + fixed(cx) + "\" y1=\"" + fixed(top) + "\" x2=\"" + fixed(cx) +
           "\" y2=\"" + fixed(bottom) + "\" stroke=\"" + palette::phosphor + "\"/>";
    const double mid = (top + bottom) / 2.0;
    if (have_last) {
      polyline += fixed(last_x) + "," + fixed(last_y) + " " + fixed(cx) + "," + fixed(mid) + " ";
    } else {
      polyline += fixed(cx) + "," + fixed(mid) + " ";
    }
    last_x = cx;
    last_y = mid;
    have_last = true;
  }
  if (!polyline.empty()) {
    svg += "<polyline fill=\"none\" stroke=\"" + std::string(palette::phosphor) +
           "\" points=\"" + polyline + "\"/>";
  }
  svg += "</g>";
  return svg;
}

std::string render_memory_map_svg(const MemoryMap& map, int x, int y, int w, int h) {
  if (map.total == 0) {
    return "<g/>";
  }
  std::string svg = "<g>";
  for (const auto& region : map.regions) {
    const double rx = static_cast<double>(x) +
                      static_cast<double>(region.start) / static_cast<double>(map.total) *
                          static_cast<double>(w);
    const double rw = static_cast<double>(region.size) / static_cast<double>(map.total) *
                      static_cast<double>(w);
    const char* colour = palette::cyan;
    switch (region.kind) {
      case RegionKind::main_ram: colour = palette::phosphor; break;
      case RegionKind::ge_edram: colour = palette::purple; break;
      case RegionKind::me_memory: colour = palette::amber; break;
      case RegionKind::unknown: colour = palette::red; break;
    }
    svg += "<rect x=\"" + fixed(rx) + "\" y=\"" + std::to_string(y) + "\" width=\"" +
           fixed(std::max(1.0, rw)) + "\" height=\"" + std::to_string(h) + "\" fill=\"" +
           colour + "\" data-kind=\"" + kind_label(region.kind) + "\" data-pattern=\"" +
           kind_pattern(region.kind) + "\"/>";
    svg += "<text x=\"" + fixed(rx + 2.0) + "\" y=\"" + std::to_string(y + h / 2) +
           "\">" + escape(region.name) + " (" + kind_label(region.kind) + ")</text>";
  }
  svg += "</g>";
  return svg;
}

std::string render_memory_map_text(const MemoryMap& map) {
  std::string text;
  for (const auto& region : map.regions) {
    text += region.name + ": start=" + std::to_string(region.start) +
            " size=" + std::to_string(region.size) + " kind=" + kind_label(region.kind) + "\n";
  }
  return text;
}

std::string render_timeline_svg(const Timeline& timeline, int x, int y, int w, int h) {
  if (timeline.total == 0 || timeline.lanes.empty()) {
    return "<g/>";
  }
  const int lane_height = h / static_cast<int>(timeline.lanes.size());
  std::string svg = "<g>";
  for (std::size_t lane = 0; lane < timeline.lanes.size(); ++lane) {
    const int top = y + static_cast<int>(lane) * lane_height;
    for (const auto& span : timeline.lanes[lane]) {
      const double sx = static_cast<double>(x) +
                        static_cast<double>(span.start) / static_cast<double>(timeline.total) *
                            static_cast<double>(w);
      const double sw = static_cast<double>(span.end - span.start) /
                        static_cast<double>(timeline.total) * static_cast<double>(w);
      const char* colour = span.kind == 0 ? palette::cyan
                                          : span.kind == 1 ? palette::amber : palette::purple;
      svg += "<rect x=\"" + fixed(sx) + "\" y=\"" + std::to_string(top + 2) + "\" width=\"" +
             fixed(std::max(1.0, sw)) + "\" height=\"" + std::to_string(lane_height - 4) +
             "\" fill=\"" + colour + "\"/>";
      svg += "<text x=\"" + fixed(sx + 2.0) + "\" y=\"" + std::to_string(top + lane_height - 4) +
             "\">" + escape(span.label) + "</text>";
    }
  }
  svg += "</g>";
  return svg;
}

}  // namespace pspstudio::ui
