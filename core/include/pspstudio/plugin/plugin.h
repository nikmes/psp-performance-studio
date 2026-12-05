#ifndef PSPSTUDIO_PLUGIN_PLUGIN_H
#define PSPSTUDIO_PLUGIN_PLUGIN_H

/*
 * PSP Performance Studio - plugin boundary (ABI version 1).
 *
 * A plugin is a shared library that exports two symbols:
 *   uint32_t psp_plugin_abi_version(void);
 *   int32_t  psp_plugin_run(const psp_plugin_context *, psp_plugin_result *);
 *
 * The host refuses a plugin whose ABI version is not exactly
 * PSP_PLUGIN_ABI_VERSION. A plugin runs in-process: a crash takes the host
 * with it. There is no auto-discovery; the user names the path.
 *
 * Rules, mirroring the C ABI policy in docs/specs/c-abi.md:
 *   - the caller sets `size` and `version` on every struct;
 *   - structs are append-only; fields are never removed or reordered;
 *   - no C++ types, no exceptions, no callbacks.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PSP_PLUGIN_ABI_VERSION 1u

#if defined(_WIN32)
#if defined(PSP_PLUGIN_BUILD)
#define PSP_PLUGIN_EXPORT __declspec(dllexport)
#else
#define PSP_PLUGIN_EXPORT
#endif
#else
#define PSP_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

typedef enum psp_plugin_status {
  PSP_PLUGIN_OK = 0,
  PSP_PLUGIN_ERR_CONTEXT = -1,
  PSP_PLUGIN_ERR_IO = -2,
  PSP_PLUGIN_ERR_FORMAT = -3,
  PSP_PLUGIN_ERR_INTERNAL = -4
} psp_plugin_status;

typedef struct psp_plugin_context {
  uint32_t size;        /* caller sets sizeof(psp_plugin_context) */
  uint32_t version;     /* caller sets PSP_PLUGIN_ABI_VERSION */
  const char *input_path;
  const char *output_dir;
} psp_plugin_context;

typedef struct psp_plugin_result {
  uint32_t size;        /* caller sets sizeof(psp_plugin_result) */
  uint32_t version;     /* caller sets PSP_PLUGIN_ABI_VERSION */
  int32_t status;       /* psp_plugin_status */
  char message[200];    /* NUL-terminated unless it fills the field */
} psp_plugin_result;

PSP_PLUGIN_EXPORT uint32_t psp_plugin_abi_version(void);
PSP_PLUGIN_EXPORT int32_t psp_plugin_run(const psp_plugin_context *context,
                                         psp_plugin_result *result);

#ifdef __cplusplus
}
#endif

#endif
