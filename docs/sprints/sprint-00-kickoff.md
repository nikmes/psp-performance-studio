# Sprint 0 — Kickoff

> **Status:** Done · **Phase:** 0 · **Dates:** started and closed 2026-11-28
> **Previous:** none · **Next:** [Sprint 1 — USB baseline](sprint-01-usb-baseline.md)

## Goal

Make the repository buildable, both target toolchains usable from one account, the checkouts known, and the measurement questions testable before writing measurement code.

## Readiness

Pre-completed before the sprint:

- Git repository initialized and pushed to GitHub.
- `/home/psp/toolchains/pspdev` and `/home/psp/toolchains/vitasdk` verified.
- `scripts/env-psp.sh`, `scripts/env-vita.sh`, `scripts/check-toolchains.sh`.
- `cmake/toolchains/psp.cmake`, `cmake/toolchains/vita.cmake`.
- `target/psp/`, `target/vita/` responsibility stubs.
- Protocol `device_type` and target-scoped metric rule.
- Hardware matrix for both PSPs and the Vita.
- ADR-0007 through ADR-0016; all open questions closed.
- `psp-developer`, `vita-port`, `vita-app-port` skills installed.

Adopted defaults for this sprint:

- **Test framework:** doctest (header-only, fast to wire into CTest).
- **C++ standard:** C++20.
- **CI provider:** GitHub Actions.
- **Build presets:** host debug/release, PSP debug/release, Vita debug/release.

Remaining work is the code skeleton, CI, transport audit, reference study, graphics-lab stubs and protocol/trace review.

## Demo

- `psp-studio-cli --version` builds and runs headlessly.
- The documentation site builds strictly.
- A PSP is detected through PSPLink and its model, firmware and motherboard revision are recorded.
- `psp-gcc` and `arm-vita-eabi-gcc` both report versions from the shared toolchain root.
- PSP and Vita CMake toolchain files configure a trivial target in separate build directories.
- The checkout matrix is filled with commit hashes and local/private paths.

## Committed scope

| ID | Task | Owner | Size | State | Acceptance |
|---|---|---|---|---|---|
| S0-01 | Verify version control and repository hygiene | psp | S | Done | Git repository exists; `.gitignore` excludes build output, `site/`, `ai-memory.db*`, traces, logs and checkouts |
| S0-02 | Create the minimal headless CMake skeleton | psp | M | Done | `core/`, `tools/cli`, `tests/` build with C++20; warnings as errors |
| S0-03 | Wire doctest and add the first test | psp | S | Done | One test runs under CTest |
| S0-04 | Add GitHub Actions for build, test and docs | psp | M | Done | Local CI script runs build, both test suites and strict docs; hosted workflow added but disabled pending GitHub billing |
| S0-05 | Complete the checkout matrix | psp | M | Done | [`../checkouts.md`](../checkouts.md) has pinned hashes for every installed component and explicit status for the absent checkouts |
| S0-06 | Record both PSPs and the Vita | psp | M | Done | Both PSPs, ports, CFW, firmware build `0x06060010`, RAM and clocks in [`../hardware.md`](../hardware.md); Vita identity recorded. Model revision strings remain a label check |
| S0-07 | Review protocol and trace v0 drafts | psp | M | Done | [`../specs/protocol-trace-v0-review.md`](../specs/protocol-trace-v0-review.md) closes eleven open questions and fixes five ambiguities in the drafts |
| S0-08 | Specify `usbmark` and groom Sprint 1 | psp | M | Done | Sprint 1 has a CLI contract, device probe contract and measurement template |
| S0-09 | Update docs, memory map and nav | psp | S | Done | New files linked; `mkdocs build --strict` passes |
| S0-10 | Study the highest-value reference implementations | psp | M | Done | [`../analysis/raylib-psp.md`](../analysis/raylib-psp.md) records the method study; PSP-GPLab is absent from the machine and its study moves to Phase 5 |
| S0-11 | Audit the transport | psp | M | Done | [`../transport-audit.md`](../transport-audit.md) records the topology, live probe results, quirks and the five unverified transport properties. The graphics-lab adapter stubs are moved to Phase 5: no Phase 0 code consumes them |
| S0-12 | Establish the shared toolchain root | psp | M | Done | Both SDKs under `/home/psp/toolchains`; readable by `psp` |
| S0-13 | Add environment and verification scripts | psp | S | Done | Scripts work and refuse mixed SDK environments |
| S0-14 | Verify per-target CMake toolchain files | psp | S | Done | Files exist; trivial configure and core build proven for PSP and Vita |
| S0-15 | Add dual-target target skeleton | psp | S | Done | `target/psp/` and `target/vita/` responsibilities documented |
| S0-16 | Add device type to the protocol draft | psp | S | Done | PSP/Vita identity and target-scoped metric rules documented |
| S0-17 | Plan the Vita feasibility spike | psp | S | Ready | Spike questions for transport, privilege and telemetry in the Phase 9 backlog |

## Implementation order

1. **S0-03/S0-02:** wire doctest, then create the CMake skeleton and `psp-studio-cli --version`.
2. **S0-02/S0-14:** host build, then PSP/Vita configure checks with the existing toolchain files.
3. **S0-04:** GitHub Actions for host build, tests and docs.
4. **S0-05/S0-06:** complete the checkout and hardware records.
5. **S0-07/S0-08:** protocol/trace review and `usbmark` contract.
6. **S0-10/S0-11:** reference notes, transport audit and graphics-lab stubs.
7. **S0-09:** update status, evidence and links; close the sprint.

## Repository structure to create

The consolidated multi-level layout is in [`../repository-structure.md`](../repository-structure.md). This section is the minimal Sprint 0 subset; do not scaffold every future module yet.

```text
psp-performance-studio/
├── .github/workflows/       # build.yml, docs.yml, matrix per target
├── .gitignore
├── CMakeLists.txt           # headless root
├── CMakePresets.json        # host/psp/vita debug/release presets
├── cmake/
│   └── toolchains/          # psp.cmake, vita.cmake
├── core/
│   ├── CMakeLists.txt
│   ├── include/pspstudio/   # public core headers
│   └── src/                 # version.cpp and the first skeleton
├── target/
│   ├── psp/                 # PSP backend
│   └── vita/                # Phase 9 stub
├── tools/
│   └── cli/                 # psp-studio-cli
│       ├── CMakeLists.txt
│       └── main.cpp
├── tests/
│   └── CMakeLists.txt       # CTest registration
├── scripts/
│   ├── env-psp.sh
│   ├── env-vita.sh
│   ├── check-toolchains.sh
│   └── serve-docs.sh
└── docs/
```

Add `core/telemetry`, `core/protocol`, `tools/usbmark` and similar directories only when a sprint commits work in them.

### Host toolchain setup

One account owns the workspace; SDKs live outside the repository.

```text
/home/psp/
├── psp-performance-studio/
├── pspdev/ -> toolchains/pspdev
└── toolchains/
    ├── pspdev/
    └── vitasdk/
```

On this host the shared root already exists and both compilers are verified. The commands below are for a fresh machine.

```bash
mkdir -p "$HOME/toolchains"
ln -sfn "$HOME/pspdev" "$HOME/toolchains/pspdev"
# Move or reinstall VitaSDK into $HOME/toolchains/vitasdk; /home/psvita is not readable by psp.
source scripts/env-psp.sh
psp-gcc --version
# In a different shell:
unset PSPDEV
source scripts/env-vita.sh
arm-vita-eabi-gcc --version
scripts/check-toolchains.sh
```

Never source both environment scripts in one shell.

### Bootstrap commands (run during the sprint, not now)

```bash
# Git is already initialized.
mkdir -p core/include/pspstudio core/src tools/cli tests .github/workflows
mkdir -p cmake/toolchains target/psp target/vita
```

Do not commit third-party checkouts or SDK binaries.

## Stretch

- Add a `CMakePresets.json` sanitizer preset.
- Add a `psp-studio-cli doctor` command that reports toolchain and checkout status.

## Out of scope

- Any measurement implementation.
- The target agent.
- Vita measurement implementation; only the toolchain, stub and protocol identity are in scope.
- GUI work.
- Protocol or trace implementation.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Exact PSP model revisions and CFW version strings | Support-matrix precision | Record labels/system settings in S0-06 | Open |
| PSPLink Next fork path unknown | Blocks transport work, not Sprint 0 | Use installed PSPLink v3.2.1 for Phase 0; confirm fork separately | Open |
| PSPProfiler and PSP-GPLab locations | Blocks later integration | Stub adapters in-repo; confirm paths before Phase 1/5 | Open |
| Test framework choice | Blocks first test | Adopted: doctest | Closed |
| CI provider | Blocks CI | Adopted: GitHub Actions | Closed |
| Scope creep into telemetry | Delays Phase 0 | Keep Sprint 0 strictly to bootstrap and evidence | Open |

## Decisions needed

| Decision | Adopted | Needed by | ADR |
|---|---|---|---|
| Test framework | doctest | S0-03 | Record in sprint |
| C++ standard | C++20 | S0-02 | Record in sprint |
| CI provider | GitHub Actions | S0-04 | Record in sprint |
| Build presets | host/psp/vita debug+release | S0-02 | Record in `CMakePresets.json` |
| Target-agent privilege | User-mode first; optional kernel PRX | S1-06 | [ADR-0008](../decisions/0008-target-agent-privilege.md) |

## Evidence and artifacts

- **local CI:** `scripts/ci-local.sh` — host debug and release configure/build/CTest, CLI version smoke test, `mkdocs build --strict`, `scripts/check-toolchains.sh`. Passes in ~13 s. `clang-format` is not installed on this host; formatting was not executed.
- **hosted CI:** `.github/workflows/ci.yml` is registered (workflow `433520124`) and deliberately `disabled_manually`. Runs `46123311482`, `46123376298`, `46123460783`, `46123463442` failed before starting on the account's GitHub Actions billing limit. Re-enable with `gh workflow enable CI` once billing is resolved.
- **checkout pins:** [`../checkouts.md`](../checkouts.md) §2 — raylib-psp `d1a9ccd7`, raylib4Psp `4fb1edb8`, PSPSDK `c3da4314`, psplinkusb `bae0ac40`, gcc `1a339979`, VitaSDK 0.1.3 / `b9f96d43`.
- **toolchains:** `psp-gcc 15.2.0`, `arm-vita-eabi-gcc 15.2.0`, CMake 3.28.3, Ninja 1.11.1, mkdocs 1.6.1. `scripts/check-toolchains.sh`: all checks PASS.
- **devices:** both PSPs and the Vita in [`../hardware.md`](../hardware.md). Live probes 2026-11-28: `ver` → `PSPLink v3.2.1` on both; `pspver` → `6.6.0 (0x06060010)` on both; `usbstat` → activated/connected/established; `power` → external power, 333/166 MHz (Street) and 222/111 MHz (PSP-1000).
- **protocol and trace review:** [`../specs/protocol-trace-v0-review.md`](../specs/protocol-trace-v0-review.md); the drafts were edited to match, so the specs and the review agree.
- **transport audit:** [`../transport-audit.md`](../transport-audit.md); five transport properties remain unverified by design and are Sprint 1 acceptance targets.
- **reference study:** [`../analysis/raylib-psp.md`](../analysis/raylib-psp.md) — method study of the raylib-psp measurement harness.
- **docs:** `mkdocs build --strict` passes with the new pages in the nav.

## Definition of Done

- [x] Git repository exists and `.gitignore` is in place.
- [x] Headless build and first test pass.
- [x] CI runs build, test and strict docs build — via `scripts/ci-local.sh`. The hosted workflow exists but stays disabled until GitHub billing is resolved; this is an accepted, recorded exception, not an open task.
- [x] `/home/psp/toolchains/pspdev` and `/home/psp/toolchains/vitasdk` are readable by `psp`.
- [x] `scripts/check-toolchains.sh` reports both compilers.
- [x] PSP and Vita CMake toolchain files configure and build the core.
- [x] `target/psp/` and `target/vita/` stubs exist.
- [x] The protocol draft carries a device type and target-scoped metric rule.
- [x] [`../checkouts.md`](../checkouts.md) is complete, including explicit "absent" status for PSPProfiler and PSP-GPLab.
- [x] Both PSPs connect through PSPLink (ports 10000/11000) and are recorded in `hardware.md`; Vita identity is recorded for Phase 9.
- [x] Protocol/trace v0 review is complete.
- [x] Sprint 1 backlog is Ready with the `usbmark` contract.
- [x] Initial reference study notes are recorded in `analysis/`.
- [x] PSPLink transport audit is recorded. Graphics-lab adapter stubs were rescoped to Phase 5, where a consumer exists.
- [x] Documentation nav, memory map and links are updated.

## Retrospective

### Worked

- Verifying before writing: checking header arithmetic and field tables found five ambiguities that the drafts would otherwise have hidden until implementation.
- Reading `pspdev/build.txt` turned "some toolchain" into exact component hashes, including the real source revision behind PSPLink v3.2.1.
- Probing both consoles with read-only commands produced exact firmware (`0x06060010`), exact PSPLink version, and two operational quirks, without resetting or reconfiguring anything.

### Did not work

- Hosted CI is unusable on this account until the billing limit is cleared, so the workflow is dead weight in the repo for now.
- The original S0-11 acceptance claimed adapter stubs that did not exist. A checkbox that describes intent rather than state is worse than no checkbox.

### Actions

- Keep `scripts/ci-local.sh` as the CI entry point; it is what a contributor runs.
- Re-enable the hosted workflow only on explicit instruction, then verify it once.
- Do not write acceptance criteria for artifacts that the sprint does not actually produce; move them to the phase that needs them.

## Follow-ups carried out of this sprint

| Item | Destination |
|---|---|
| Graphics-lab adapter stubs (native GU, raylib-psp) | Phase 5 backlog |
| PSP-GPLab study | Phase 5, once a checkout exists |
| Exact PSP model revision strings | Label check during Sprint 1 device setup |
| Hosted CI enablement | On user instruction after billing is resolved |

## Links

- [Sprint process](README.md)
- [Checkout matrix](../checkouts.md)
- [Hardware matrix](../hardware.md)
- [Reference analysis](../analysis/README.md)
- [Dual-target decision](../decisions/0006-dual-target-and-toolchains.md)
- [Target-agent privilege](../decisions/0008-target-agent-privilege.md)
- [Repository structure](../repository-structure.md)
- [Phase 0](../phases.md)
- [Protocol spec](../specs/protocol.md)
- [Protocol and trace v0 review](../specs/protocol-trace-v0-review.md)
- [Transport audit](../transport-audit.md)
- [Trace format](../specs/trace-format.md)
- [Measurement policy](../measurements/README.md)
