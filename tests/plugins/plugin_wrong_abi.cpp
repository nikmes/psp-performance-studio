#include <cstdio>
#include <string>

#include "pspstudio/plugin/plugin.h"

extern "C" PSP_PLUGIN_EXPORT uint32_t psp_plugin_abi_version(void) {
  return PSP_PLUGIN_ABI_VERSION + 1;
}

extern "C" PSP_PLUGIN_EXPORT int32_t psp_plugin_run(const psp_plugin_context* context,
                                                    psp_plugin_result* result) {
  if (context == nullptr || result == nullptr || context->output_dir == nullptr) {
    return PSP_PLUGIN_ERR_CONTEXT;
  }
  const std::string marker = std::string(context->output_dir) + "/wrong-abi-ran.txt";
  std::FILE* file = std::fopen(marker.c_str(), "wb");
  if (file != nullptr) {
    std::fputs("ran\n", file);
    std::fclose(file);
  }
  std::snprintf(result->message, sizeof(result->message), "wrong abi ran");
  result->status = PSP_PLUGIN_OK;
  return PSP_PLUGIN_OK;
}
