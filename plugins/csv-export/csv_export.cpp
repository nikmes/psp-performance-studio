#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "pspstudio/capi/pspstudio.h"
#include "pspstudio/plugin/plugin.h"

namespace {

void set_message(psp_plugin_result* result, const char* text) {
  std::snprintf(result->message, sizeof(result->message), "%s", text);
}

bool fail(psp_plugin_result* result, int32_t status, const char* text) {
  result->status = status;
  set_message(result, text);
  return false;
}

bool write_csv(const std::string& path, const std::vector<psp_counts_row>& rows) {
  std::FILE* out = std::fopen(path.c_str(), "wb");
  if (out == nullptr) {
    return false;
  }
  bool ok = true;
  for (const psp_counts_row& row : rows) {
    if (std::fprintf(out, "%s,%llu,%llu\n", row.name,
                     static_cast<unsigned long long>(row.calls),
                     static_cast<unsigned long long>(row.ticks_us)) < 0) {
      ok = false;
      break;
    }
  }
  if (std::fclose(out) != 0) {
    ok = false;
  }
  if (!ok) {
    std::remove(path.c_str());
  }
  return ok;
}

}  // namespace

extern "C" PSP_PLUGIN_EXPORT uint32_t psp_plugin_abi_version(void) {
  return PSP_PLUGIN_ABI_VERSION;
}

extern "C" PSP_PLUGIN_EXPORT int32_t psp_plugin_run(const psp_plugin_context* context,
                                                    psp_plugin_result* result) {
  if (context == nullptr || result == nullptr ||
      context->size < sizeof(psp_plugin_context) ||
      result->size < sizeof(psp_plugin_result) ||
      context->version != PSP_PLUGIN_ABI_VERSION ||
      result->version != PSP_PLUGIN_ABI_VERSION ||
      context->input_path == nullptr || context->output_dir == nullptr) {
    if (result != nullptr && result->size >= sizeof(psp_plugin_result)) {
      fail(result, PSP_PLUGIN_ERR_CONTEXT, "invalid plugin context");
    }
    return PSP_PLUGIN_ERR_CONTEXT;
  }

  char err[200] = {0};
  psp_counts_view* view = nullptr;
  if (psp_counts_view_open(context->input_path, &view, err, sizeof(err)) != PSP_OK) {
    fail(result, PSP_PLUGIN_ERR_IO, err[0] != '\0' ? err : "cannot open counts");
    return result->status;
  }

  psp_counts_row probe{};
  probe.size = sizeof(probe);
  probe.version = PSPSTUDIO_CAPI_VERSION;
  uint32_t total = 0;
  uint32_t written = 0;
  uint32_t name_truncated = 0;
  const int probe_rc =
      psp_counts_view_read(view, &probe, 0, &total, &written, &name_truncated);
  if (probe_rc != PSP_ERR_CAPACITY && probe_rc != PSP_OK) {
    psp_counts_view_free(view);
    fail(result, PSP_PLUGIN_ERR_FORMAT, "cannot read counts");
    return result->status;
  }

  std::vector<psp_counts_row> rows(total);
  for (psp_counts_row& row : rows) {
    row.size = sizeof(row);
    row.version = PSPSTUDIO_CAPI_VERSION;
  }
  uint32_t total_again = 0;
  uint32_t written_again = 0;
  if (psp_counts_view_read(view, rows.empty() ? &probe : rows.data(), total, &total_again,
                           &written_again, &name_truncated) != PSP_OK) {
    psp_counts_view_free(view);
    fail(result, PSP_PLUGIN_ERR_FORMAT, "counts changed while reading");
    return result->status;
  }
  psp_counts_view_free(view);

  if (name_truncated != 0) {
    fail(result, PSP_PLUGIN_ERR_FORMAT, "a counter name was truncated");
    return result->status;
  }

  const std::string path = std::string(context->output_dir) + "/counts.csv";
  if (!write_csv(path, rows)) {
    fail(result, PSP_PLUGIN_ERR_IO, "cannot write counts.csv");
    return result->status;
  }

  result->status = PSP_PLUGIN_OK;
  char message[200];
  std::snprintf(message, sizeof(message), "wrote %u rows", written_again);
  set_message(result, message);
  return PSP_PLUGIN_OK;
}
