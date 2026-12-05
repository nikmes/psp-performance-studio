# Plugin ABI policy

> **Status:** Adopted · **Version 1** · **Header:** `core/include/pspstudio/plugin/plugin.h`

A plugin is a shared library that adds an analysis to the host without linking
against studio internals. The boundary is C, versioned, and loaded by explicit
path.

## Boundary

```c
uint32_t psp_plugin_abi_version(void);
int32_t  psp_plugin_run(const psp_plugin_context *context, psp_plugin_result *result);
```

`psp_plugin_context` carries `size`, `version`, `input_path` and `output_dir`.
`psp_plugin_result` carries `size`, `version`, `status` and a 200-byte
`message`. The host sets `size` and `version` before the call; the plugin
writes only inside `size`.

Status values are `PSP_PLUGIN_OK` (0) and negative error codes
(`CONTEXT`, `IO`, `FORMAT`, `INTERNAL`).

## Versioning

- `PSP_PLUGIN_ABI_VERSION` is 1. The host requires an **exact** match from
  `psp_plugin_abi_version()`; it does not accept older or newer versions.
- Structs are append-only. Fields are never removed or reordered; a new field
  is added only with a size check on the caller side.
- A breaking change increments the version and leaves version 1 documented.

## Loading

- `pspstudio::plugin::Plugin::open` calls `dlopen` with `RTLD_NOW | RTLD_LOCAL`,
  then resolves and checks the two symbols in this order: ABI version, run.
- Failures are distinct: `open_failed`, `missing_abi_symbol`,
  `missing_run_symbol`, `abi_mismatch`. A plugin that fails any check is closed
  and never executed.
- There is no auto-discovery and no plugin directory scan; the user names the
  path.

## Build requirements

- A plugin links `pspstudio_capi` (which links `pspstudio_core`). Both static
  libraries are built with `POSITION_INDEPENDENT_CODE ON`; a non-PIC static
  library cannot enter a shared object.
- The plugin defines `PSP_PLUGIN_BUILD` so the export macro applies on
  platforms that need it.
- Bundling the wrappers inside the plugin is expected and harmless under
  `RTLD_LOCAL`.

## Isolation

A plugin runs in the host process. A crash, hang or memory corruption inside a
plugin takes the host with it. There is no sandbox and no out-of-process
execution in version 1. This limit is stated in the UI and the phase gate.

Windows loading is not implemented yet; the loader returns an explicit error
there until the Win32 shell work lands.
