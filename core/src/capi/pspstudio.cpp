#include "pspstudio/capi/pspstudio.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <new>
#include <string>
#include <vector>

#include "pspstudio/analysis/bench_results.hpp"
#include "pspstudio/analysis/frames.hpp"
#include "pspstudio/counters/counters.hpp"
#include "pspstudio/mem/report.hpp"
#include "pspstudio/trace/frame_times.hpp"
#include "pspstudio/transport/live_session.hpp"

struct psp_frames_view {
  pspstudio::analysis::FramesSummary summary;
};

struct psp_counts_view {
  std::vector<pspstudio::counters::Entry> ranked;
};

struct psp_memory_view {
  pspstudio::mem::Report report;
};

struct psp_bench_view {
  pspstudio::analysis::BenchComparison comparison;
};

struct psp_live_session {
  pspstudio::transport::LiveSession session;
};

namespace {

using pspstudio::analysis::BenchVerdict;

void set_error(char *err, uint32_t err_size, const std::string &text) {
  if (err == nullptr || err_size == 0) {
    return;
  }
  std::snprintf(err, err_size, "%s", text.c_str());
}

std::string read_file(const char *path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return {};
  }
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

bool check_out_tag(const void *out, uint32_t expected, char *err, uint32_t err_size) {
  if (out == nullptr) {
    set_error(err, err_size, "out pointer is null");
    return false;
  }
  const auto *tag = static_cast<const uint32_t *>(out);
  if (tag[0] < expected) {
    set_error(err, err_size, "struct size too small");
    return false;
  }
  if (tag[1] != PSPSTUDIO_CAPI_VERSION) {
    set_error(err, err_size, "struct version mismatch");
    return false;
  }
  return true;
}

void copy_name(char *out, std::size_t capacity, const std::string &name, uint32_t *truncated) {
  if (capacity == 0) {
    return;
  }
  const std::size_t copy = name.size() < capacity - 1 ? name.size() : capacity - 1;
  std::memcpy(out, name.data(), copy);
  out[copy] = '\0';
  if (copy != name.size() && truncated != nullptr) {
    ++(*truncated);
  }
}

uint32_t live_state(pspstudio::transport::LiveSession::State state) {
  switch (state) {
    case pspstudio::transport::LiveSession::State::stopped: return PSP_LIVE_STOPPED;
    case pspstudio::transport::LiveSession::State::live: return PSP_LIVE_LIVE;
    case pspstudio::transport::LiveSession::State::stale: return PSP_LIVE_STALE;
  }
  return PSP_LIVE_STOPPED;
}

}  // namespace

extern "C" {

int psp_capi_version(void) { return static_cast<int>(PSPSTUDIO_CAPI_VERSION); }

int psp_frames_view_open(const char *path, psp_frames_view **out, char *err, uint32_t err_size) {
  try {
    if (path == nullptr || out == nullptr) {
      set_error(err, err_size, "path and out are required");
      return PSP_ERR_PATH;
    }
    *out = nullptr;
    const std::string text = read_file(path);
    if (text.empty()) {
      set_error(err, err_size, "cannot read frames file");
      return PSP_ERR_PATH;
    }
    std::string parse_error;
    const auto frames = pspstudio::trace::parse_frame_times(text, parse_error);
    if (!frames.has_value()) {
      set_error(err, err_size, parse_error);
      return PSP_ERR_PARSE;
    }
    auto *view = new (std::nothrow) psp_frames_view;
    if (view == nullptr) {
      set_error(err, err_size, "out of memory");
      return PSP_ERR_MEMORY;
    }
    view->summary = pspstudio::analysis::summarize_frames(*frames);
    *out = view;
    return PSP_OK;
  } catch (...) {
    set_error(err, err_size, "unexpected failure");
    return PSP_ERR_MEMORY;
  }
}

int psp_frames_view_read(psp_frames_view *view, psp_frames_summary *out) {
  if (view == nullptr || !check_out_tag(out, sizeof(psp_frames_summary), nullptr, 0)) {
    return PSP_ERR_CAPACITY;
  }
  out->version = PSPSTUDIO_CAPI_VERSION;
  out->iterations = view->summary.iterations;
  out->malformed = view->summary.malformed;
  out->uninstrumented = view->summary.uninstrumented;
  out->p50_us = view->summary.p50_us;
  out->p99_us = view->summary.p99_us;
  out->total_draws = view->summary.total_draws;
  out->slowest_index = view->summary.slowest_index;
  out->slowest_us = view->summary.slowest_us;
  return PSP_OK;
}

void psp_frames_view_free(psp_frames_view *view) { delete view; }

int psp_counts_view_open(const char *path, psp_counts_view **out, char *err, uint32_t err_size) {
  try {
    if (path == nullptr || out == nullptr) {
      set_error(err, err_size, "path and out are required");
      return PSP_ERR_PATH;
    }
    *out = nullptr;
    const std::string text = read_file(path);
    if (text.empty()) {
      set_error(err, err_size, "cannot read counts file");
      return PSP_ERR_PATH;
    }
    auto table = pspstudio::counters::parse(text);
    if (table.entries.empty()) {
      set_error(err, err_size, "no counts in file");
      return PSP_ERR_PARSE;
    }
    auto *view = new (std::nothrow) psp_counts_view;
    if (view == nullptr) {
      set_error(err, err_size, "out of memory");
      return PSP_ERR_MEMORY;
    }
    view->ranked = pspstudio::counters::rank(table);
    *out = view;
    return PSP_OK;
  } catch (...) {
    set_error(err, err_size, "unexpected failure");
    return PSP_ERR_MEMORY;
  }
}

int psp_counts_view_read(psp_counts_view *view, psp_counts_row *rows, uint32_t capacity,
                         uint32_t *total, uint32_t *written, uint32_t *name_truncated) {
  if (view == nullptr || rows == nullptr || total == nullptr || written == nullptr) {
    return PSP_ERR_STATE;
  }
  *total = static_cast<uint32_t>(view->ranked.size());
  *written = 0;
  if (name_truncated != nullptr) {
    *name_truncated = 0;
  }
  const uint32_t count =
      capacity < *total ? capacity : *total;
  for (uint32_t i = 0; i < count; ++i) {
    psp_counts_row *row = &rows[i];
    if (!check_out_tag(row, sizeof(psp_counts_row), nullptr, 0)) {
      *written = i;
      return PSP_ERR_CAPACITY;
    }
    row->version = PSPSTUDIO_CAPI_VERSION;
    copy_name(row->name, sizeof(row->name), view->ranked[i].name, name_truncated);
    row->calls = view->ranked[i].calls;
    row->ticks_us = view->ranked[i].ticks_us;
    *written = i + 1;
  }
  return count < *total ? PSP_ERR_CAPACITY : PSP_OK;
}

void psp_counts_view_free(psp_counts_view *view) { delete view; }

int psp_memory_view_open(const char *path, psp_memory_view **out, char *err, uint32_t err_size) {
  try {
    if (path == nullptr || out == nullptr) {
      set_error(err, err_size, "path and out are required");
      return PSP_ERR_PATH;
    }
    *out = nullptr;
    const std::string text = read_file(path);
    if (text.empty()) {
      set_error(err, err_size, "cannot read memory report");
      return PSP_ERR_PATH;
    }
    auto *view = new (std::nothrow) psp_memory_view;
    if (view == nullptr) {
      set_error(err, err_size, "out of memory");
      return PSP_ERR_MEMORY;
    }
    view->report = pspstudio::mem::parse_report(text);
    if (view->report.values.empty()) {
      delete view;
      set_error(err, err_size, "empty memory report");
      return PSP_ERR_PARSE;
    }
    *out = view;
    return PSP_OK;
  } catch (...) {
    set_error(err, err_size, "unexpected failure");
    return PSP_ERR_MEMORY;
  }
}

int psp_memory_view_read(psp_memory_view *view, psp_memory_summary *out) {
  if (view == nullptr || !check_out_tag(out, sizeof(psp_memory_summary), nullptr, 0)) {
    return PSP_ERR_CAPACITY;
  }
  out->version = PSPSTUDIO_CAPI_VERSION;
  out->free_before = pspstudio::mem::number_or(view->report, "free_before", 0);
  out->free_after = pspstudio::mem::number_or(view->report, "free_after", 0);
  out->max_block_before = pspstudio::mem::number_or(view->report, "max_block_before", 0);
  out->largest_ok = pspstudio::mem::number_or(view->report, "largest_ok", 0);
  out->edram_ge_size = pspstudio::mem::number_or(view->report, "edram_ge_size", 0);
  const auto *me = pspstudio::mem::find(view->report, "edram_me");
  std::snprintf(out->edram_me, sizeof(out->edram_me), "%s",
                me != nullptr ? me->c_str() : "not_exposed");
  return PSP_OK;
}

void psp_memory_view_free(psp_memory_view *view) { delete view; }

int psp_bench_view_open(const char *results_dir, const char *baseline_dir,
                        psp_bench_view **out, char *err, uint32_t err_size) {
  try {
    if (results_dir == nullptr || baseline_dir == nullptr || out == nullptr) {
      set_error(err, err_size, "results, baseline and out are required");
      return PSP_ERR_PATH;
    }
    *out = nullptr;
    auto *view = new (std::nothrow) psp_bench_view;
    if (view == nullptr) {
      set_error(err, err_size, "out of memory");
      return PSP_ERR_MEMORY;
    }
    std::string compare_error;
    if (!pspstudio::analysis::compare_benchmarks(results_dir, baseline_dir, view->comparison,
                                                 compare_error)) {
      delete view;
      set_error(err, err_size, compare_error);
      return PSP_ERR_PATH;
    }
    *out = view;
    return PSP_OK;
  } catch (...) {
    set_error(err, err_size, "unexpected failure");
    return PSP_ERR_MEMORY;
  }
}

int psp_bench_view_read(psp_bench_view *view, psp_bench_row *rows, uint32_t capacity,
                        uint32_t *total, uint32_t *written) {
  if (view == nullptr || rows == nullptr || total == nullptr || written == nullptr) {
    return PSP_ERR_STATE;
  }
  *total = static_cast<uint32_t>(view->comparison.rows.size());
  *written = 0;
  const uint32_t count = capacity < *total ? capacity : *total;
  for (uint32_t i = 0; i < count; ++i) {
    psp_bench_row *row = &rows[i];
    if (!check_out_tag(row, sizeof(psp_bench_row), nullptr, 0)) {
      *written = i;
      return PSP_ERR_CAPACITY;
    }
    const auto &source = view->comparison.rows[i];
    row->version = PSPSTUDIO_CAPI_VERSION;
    std::snprintf(row->bench, sizeof(row->bench), "%s", source.row.bench.c_str());
    std::snprintf(row->adapter, sizeof(row->adapter), "%s", source.row.adapter.c_str());
    std::snprintf(row->window, sizeof(row->window), "%s", source.row.window.c_str());
    row->preswap_us = source.row.preswap_us;
    row->frame_us = source.row.frame_us;
    row->delta_percent = static_cast<int32_t>(source.delta_percent);
    switch (source.kind) {
      case BenchVerdict::Kind::pass: row->verdict = PSP_BENCH_PASS; break;
      case BenchVerdict::Kind::warn: row->verdict = PSP_BENCH_WARN; break;
      case BenchVerdict::Kind::fail: row->verdict = PSP_BENCH_FAIL; break;
      case BenchVerdict::Kind::missing: row->verdict = PSP_BENCH_MISSING; break;
      case BenchVerdict::Kind::incomparable: row->verdict = PSP_BENCH_INCOMPARABLE; break;
    }
    *written = i + 1;
  }
  return count < *total ? PSP_ERR_CAPACITY : PSP_OK;
}

void psp_bench_view_free(psp_bench_view *view) { delete view; }

int psp_live_create(const char *dir, const char *trace, psp_live_session **out, char *err,
                    uint32_t err_size) {
  try {
    if (dir == nullptr || trace == nullptr || out == nullptr) {
      set_error(err, err_size, "dir, trace and out are required");
      return PSP_ERR_PATH;
    }
    *out = nullptr;
    auto *session = new (std::nothrow) psp_live_session;
    if (session == nullptr) {
      set_error(err, err_size, "out of memory");
      return PSP_ERR_MEMORY;
    }
    std::string start_error;
    if (!session->session.start(dir, trace, start_error)) {
      delete session;
      set_error(err, err_size, start_error);
      return PSP_ERR_PATH;
    }
    *out = session;
    return PSP_OK;
  } catch (...) {
    set_error(err, err_size, "unexpected failure");
    return PSP_ERR_MEMORY;
  }
}

int psp_live_poll(psp_live_session *session, uint64_t now_ms, psp_live_status *out) {
  if (session == nullptr || out == nullptr ||
      !check_out_tag(out, sizeof(psp_live_status), nullptr, 0)) {
    return PSP_ERR_CAPACITY;
  }
  const auto status = session->session.poll(now_ms);
  out->version = PSPSTUDIO_CAPI_VERSION;
  out->state = live_state(status.state);
  out->frames = status.frames;
  out->records = status.records;
  out->quarantined = status.quarantined;
  out->age_ms = status.age_ms;
  return status.error.empty() ? PSP_OK : PSP_ERR_STATE;
}

int psp_live_stop(psp_live_session *session, char *err, uint32_t err_size) {
  if (session == nullptr) {
    set_error(err, err_size, "session is null");
    return PSP_ERR_STATE;
  }
  std::string stop_error;
  if (!session->session.stop(stop_error)) {
    set_error(err, err_size, stop_error);
    return PSP_ERR_STATE;
  }
  return PSP_OK;
}

void psp_live_free(psp_live_session *session) { delete session; }

}  // extern "C"
