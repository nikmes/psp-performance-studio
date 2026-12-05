# Sprint 27 — Plugin API, Remote Screen, installer and the Phase 7 gate

> **Status:** Ready · **Phase:** 7 · **Dates:** after Sprint 26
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
| Plugin boundary | `core/include/pspstudio/plugin/plugin.h`: ABI version, `psp_plugin_run(context, result)`; context carries input trace path, output directory and the C ABI version; no callbacks |
| Loading | `plugin::load(path)` uses `dlopen`/`dlsym` on POSIX, requires `psp_plugin_abi_version()` to match exactly, and refuses a mismatch with a message |
| Isolation | documented limit: a plugin runs in-process; a crash takes the host with it. No auto-discovery: the user names the plugin path |
| Sample plugin | `plugins/csv-export/` builds a `.so` that reads a counts file through the C ABI and writes CSV; used as the test |
| Screen pane | `ScreenSource` interface delivering frames (tile or full frame) plus a `RecordedScreenSource` reading a sequence of raw frames; the UI renders the latest frame and a frame counter |
| RemoteJoy | **blocked**: device PRX present, host protocol reader absent; recorded in the gate, reusable once a host tool exists |
| Installer | CPack TGZ from the existing install rules, plus a SHA-256 file; the gate notes that CPack timestamps keep the archive from being bit-identical between runs |
| Gate | lists each Phase 7 criterion as met, met-with-deviation, or blocked, with the evidence |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S27-01 | Plugin ABI and host | host | M | S26-04 | Ready | Header and `plugin::load` with exact version check; a plugin with a wrong ABI is refused with a message, not loaded; a missing symbol is an error |
| S27-02 | Sample CSV exporter plugin | host | M | S27-01 | Ready | Plugin loads, receives a counts fixture, writes a CSV whose rows equal `counts` for the same file; the test asserts content, not existence |
| S27-03 | Screen pane with a recorded source | host | M | S27-02 | Ready | UI shows a frame from a recorded sequence, advances on the timer, and shows frame index; no frame source gives `unavailable`, never a black rectangle pretending to be live |
| S27-04 | Installer and release archive | host | S | S27-03 | Ready | `cpack` produces a TGZ containing header, libraries, CLI tools and (if built) the UI; checksum file written; `cmake --install` path unchanged |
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
