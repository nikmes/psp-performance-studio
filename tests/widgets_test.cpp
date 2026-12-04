#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "pspstudio/ui/widgets.hpp"

using namespace pspstudio::ui;

TEST_CASE("LED meter quantises and always prints the exact value") {
  const auto full = render_led({10, 1.0, "%", Provenance::measured});
  CHECK(full.lit == 10);
  const auto zero = render_led({10, 0.0, "%", Provenance::measured});
  CHECK(zero.lit == 0);
  const auto half = render_led({10, 0.57, "%", Provenance::measured});
  CHECK(half.lit == 6);
  CHECK(half.text == "57 % [measured]");
  const auto clamped = render_led({10, 1.5, "%", Provenance::measured});
  CHECK(clamped.lit == 10);
  const auto synthetic = render_led({10, 0.5, "%", Provenance::synthetic});
  CHECK(synthetic.text.find("[synthetic]") != std::string::npos);
}

TEST_CASE("dot matrix renders glyphs, blanks and a visible frame for unknown chars") {
  const auto a = render_dotmatrix_svg({"A", Provenance::measured}, 0, 0, 2);
  CHECK(a.find("<rect") != std::string::npos);
  const auto space = render_dotmatrix_svg({" ", Provenance::measured}, 0, 0, 2);
  CHECK(space.find("<rect") == std::string::npos);
  const auto unsupported = render_dotmatrix_svg({"x", Provenance::measured}, 0, 0, 2);
  CHECK(unsupported.find("<rect") != std::string::npos);
  CHECK(render_dotmatrix_svg({"A", Provenance::measured}, 0, 0, 2) == a);
}

TEST_CASE("decimation keeps each column's min and max and preserves gaps") {
  Oscilloscope scope;
  scope.width = 10;
  scope.samples.resize(1000);
  for (int i = 0; i < 1000; ++i) {
    scope.samples[static_cast<std::size_t>(i)].value = static_cast<double>(i);
  }
  scope.samples[500].value = 1000.0;
  for (int i = 500; i < 600; ++i) {
    scope.samples[static_cast<std::size_t>(i)].gap = true;
  }
  const auto render = decimate(scope);
  REQUIRE(render.minmax.size() == 10);
  CHECK(render.minmax[0].first == 0.0);
  CHECK(render.minmax[0].second == 99.0);
  CHECK(render.gap[5]);
  CHECK_FALSE(render.gap[4]);
  CHECK_FALSE(render.gap[6]);
}

TEST_CASE("oscilloscope output is deterministic and splits at a gap") {
  Oscilloscope scope;
  scope.width = 20;
  for (int i = 0; i < 200; ++i) {
    Sample sample;
    sample.value = (i < 100) ? 1.0 : 2.0;
    sample.gap = (i >= 100 && i < 110);
    scope.samples.push_back(sample);
  }
  const auto first = render_oscilloscope_svg(scope, 0, 0, 20, 10);
  const auto second = render_oscilloscope_svg(scope, 0, 0, 20, 10);
  CHECK(first == second);
  // Two polyline runs, one on each side of the single-sample gap column.
  CHECK(first.find("<polyline") != first.rfind("<polyline"));

  scope.samples[0].value = 99.0;
  CHECK(render_oscilloscope_svg(scope, 0, 0, 20, 10) != first);
}

TEST_CASE("memory map keeps kinds distinct by pattern and label") {
  MemoryMap map;
  map.total = 1000;
  map.regions = {{"main", 0, 600, RegionKind::main_ram},
                 {"ge", 600, 300, RegionKind::ge_edram},
                 {"me", 900, 50, RegionKind::me_memory},
                 {"hole", 950, 50, RegionKind::unknown}};
  const auto svg = render_memory_map_svg(map, 0, 0, 100, 10);
  CHECK(svg.find("data-pattern=\"diagonal\"") != std::string::npos);
  CHECK(svg.find("data-pattern=\"hatch\"") != std::string::npos);
  CHECK(svg.find("unknown") != std::string::npos);
  const auto text = render_memory_map_text(map);
  CHECK(text.find("GE eDRAM") != std::string::npos);
  CHECK(text.find("ME memory") != std::string::npos);
}

TEST_CASE("timeline keeps input order when spans overlap") {
  Timeline timeline;
  timeline.total = 100;
  timeline.lanes = {{{0, 60, "first", 0}, {20, 80, "second", 1}}};
  const auto svg = render_timeline_svg(timeline, 0, 0, 100, 10);
  const auto first = svg.find("first");
  const auto second = svg.find("second");
  CHECK(first != std::string::npos);
  CHECK(second != std::string::npos);
  CHECK(first < second);
  CHECK(render_timeline_svg(timeline, 0, 0, 100, 10) == svg);
}
