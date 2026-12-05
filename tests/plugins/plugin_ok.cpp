#include <cstdio>

#include "pspstudio/plugin/plugin.h"

extern "C" PSP_PLUGIN_EXPORT uint32_t psp_plugin_abi_version(void) {
  return PSP_PLUGIN_ABI_VERSION;
}

extern "C" PSP_PLUGIN_EXPORT int32_t psp_plugin_run(const psp_plugin_context* context,
                                                    psp_plugin_result* result) {
  if (context == nullptr || result == nullptr ||
      context->size < sizeof(psp_plugin_context) ||
      result->size < sizeof(psp_plugin_result)) {
    return PSP_PLUGIN_ERR_CONTEXT;
  }
  std::snprintf(result->message, sizeof(result->message), "ok");
  result->status = PSP_PLUGIN_OK;
  return PSP_PLUGIN_OK;
}
