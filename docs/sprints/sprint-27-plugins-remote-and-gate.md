# Sprint 27 — Plugin API, Remote Screen, installer and the Phase 7 gate

> **Status:** In progress — S27-01..S27-04 done · **Phase:** 7 · **Dates:** after Sprint 26
> **Previous:** [Sprint 26 — Stable C ABI](sprint-26-c-abi.md) · **Next:** Phase 8 — optimisation and ecosystem evolution (or Sprint 25 when a Windows machine exists)

## Goal

Open the core to third-party analyses through a versioned plugin boundary, give
the UI a screen pane fed by a recorded frame source, produce a reproducible
release archive, and close Phase 7 with a gate that states exactly what is
verified and what is blocked.

## Readiness, and one correction

- The C ABI (Sprint 26) is the base a plugin host needs: no C++ types cross the
  boundary.
- **Remote Screen**: `remotejoy.prx` exists on the device side, but this machine
  has **no RemoteJoy host tool** — only `usbhostfs_pc`. Writing a host reader for
  an undocumented USB frame protocol is not a sprint task. The screen pane is
  therefore built against a **frame-source interface** fed by a recorded
  sequence; live RemoteJoy streaming is recorded as blocked, not faked.
- `cpack` is available; the install rules from Sprint 26 work.
- The Win32 shell is still blocked (no Windows environment), so the Phase 7
  gate cannot be a full pass; it will say so.

## How it will work

| Concern | Decision |
|---|---|
| Plugin boundary | `core/include/pspstudio/plugin/plugin.h`: `PSP_PLUGIN_ABI_VERSION 1`, size/version-tagged context and result, `psp_plugin_run(context, result)`; no callbacks |
| Plugin header shape | `psp_plugin_context {size, version, input_path, output_dir}`; `psp_plugin_result {size, version, status, message[200]}`; the plugin exports `psp_plugin_abi_version()` and `psp_plugin_run()` |
| Plugin build | the sample plugin is a `.so` that links `pspstudio_capi`; it may embed its own copy of the wrappers, which is harmless under `RTLD_LOCAL`. **This requires `POSITION_INDEPENDENT_CODE ON` on `pspstudio_capi` and `pspstudio_core`** — without it the linker refuses the shared object |
| Loading | `plugin::load(path)` uses `dlopen`/`dlsym` on POSIX, requires `psp_plugin_abi_version()` to match exactly, and refuses a mismatch with a message |
| Isolation | documented limit: a plugin runs in-process; a crash takes the host with it. No auto-discovery: the user names the plugin path |
| Sample plugin | `plugins/csv-export/` builds a `.so` that reads a counts file through the C ABI and writes CSV; used as the test |
| Screen pane | `ScreenSource` interface plus `RecordedScreenSource` reading a directory: `meta.txt` (`width`, `height`, `fps`, `frames`) and `frame-NNNN.raw` in 480×272 RGB565 little-endian; the UI converts to `QImage::Format_RGB16` |
| Screen labels | the pane always shows `source=recorded`; without `--screen <dir>` the destination is disabled with the reason, and the page renders `unavailable` |
| Navigation | a new `Remote Screen` destination and page: rail 14, pages 11; self-test expectations follow |
| RemoteJoy | **blocked**: device PRX present, host protocol reader absent; recorded in the gate, reusable once a host tool exists |
| Installer | `CPACK_GENERATOR=TGZ`, package name/version from the project; the archive contains the header tree, both libraries, CLI tools and the UI when built; `sha256sum` beside it. The gate says *content*-reproducible: CPack timestamps vary |
| CI | a CTest `plugin-host` runs the sample plugin using `$<TARGET_FILE:csv-export>`; a `cpack` step lists the archive and verifies the checksum |
| Gate | lists each Phase 7 criterion as met, met-with-deviation, or blocked, with the evidence |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S27-01 | Plugin ABI and host | host | M | S26-04 | **Done** | Header and `plugin::load` (`dlopen` RTLD_NOW, exact ABI check); a wrong-ABI plugin returns an error and is not run; a library missing `psp_plugin_run` returns a different error naming the symbol |
| S27-02 | Sample CSV exporter plugin | host | M | S27-01 | **Done** | CTest `plugin-host` loads `csv-export.so`, passes the counts fixture, and compares the produced CSV against 2 rows: `hot_loop,10,1000` then `light_loop,40,200`; a failure leaves no silent empty file |
| S27-03 | Screen pane with a recorded source | host | M | S27-02 | **Done** | With a temp sequence of 2 frames, starts at index 0, advances to 1, shows `source=recorded`; without `--screen` the destination is disabled with the reason and the page shows `unavailable` |
| S27-04 | Installer and release archive | host | S | S27-03 | **Done** | `cpack` produces a TGZ whose listing contains `include/pspstudio/capi/pspstudio.h`, `lib/libpspstudio_capi.a`, `lib/libpspstudio_core.a` and `bin/psp-studio-ui`; a `.sha256` file matches; `cmake --install` unchanged |
| S27-05 | Phase 7 gate | all | M | S27-04 | Ready | Gate document labels every criterion met / deviation / blocked; RemoteJoy streaming and the Win32 shell are recorded blocked with reasons; no criterion is claimed without evidence |

## Out of scope

- Writing a RemoteJoy host protocol reader.
- Plugin sandboxing or out-of-process execution.
- Win32 packaging and signing.
- A production macOS front end.

## Verification

- CTest: plugin load success, ABI mismatch refusal, missing-symbol error, CSV
  content equals the parsed counts fixture.
- UI self-test: recorded source advances and reaches the last frame; absent
  source renders `unavailable`.
- `cpack` run in CI; archive listed; checksum verified.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| An in-process plugin crash takes the host down | Lost session | Documented; explicit path only; a process boundary is future work | Known |
| Non-PIC static libraries cannot enter a shared plugin | Link failure mid-sprint | `POSITION_INDEPENDENT_CODE ON` on `pspstudio_capi`/`pspstudio_core` | Resolved |
| Recorded screen frames are not live RemoteJoy | The pane could be mistaken for live | Source name and `recorded` label always shown; live is `unavailable` | Resolved |
| CPack archives differ between runs | "Reproducible" claimed wrongly | Checksum recorded; gate says archives are reproducible in *content*, timestamps vary | Known |
| Gate drifts into a full pass despite Win32 being blocked | An untrue gate | Criteria table with explicit blocked rows | Known |

## Definition of Done

- [ ] Plugin header, host, sample plugin and tests.
- [ ] Screen pane with recorded source and unavailable state.
- [ ] CPack archive and checksum.
- [ ] Phase 7 gate with blocked rows stated.
- [ ] `scripts/ci-local.sh` green.

## Links

- Phase: [`phase-7.md`](phase-7.md)
- Previous: [`sprint-26-c-abi.md`](sprint-26-c-abi.md)
- C ABI policy: [`../specs/c-abi.md`](../specs/c-abi.md)
- Plugin ABI policy: [`../specs/plugin-abi.md`](../specs/plugin-abi.md)
- Recorded screen source: [`../specs/screen-source.md`](../specs/screen-source.md)
- Packaging: [`../specs/packaging.md`](../specs/packaging.md)
