# Sprint 0 — Kickoff

> **Status:** Planned · **Phase:** 0 · **Dates:** TBD
> **Previous:** none · **Next:** [Sprint 1 — USB baseline](sprint-01-usb-baseline.md)

## Goal

Make the repository buildable, both target toolchains usable from one account, the checkouts known, and the measurement questions testable before writing measurement code.

## Demo

- `psp-studio-cli --version` builds and runs headlessly.
- The documentation site builds strictly.
- A PSP is detected through PSPLink and its model, firmware and motherboard revision are recorded.
- `psp-gcc` and `arm-vita-eabi-gcc` both report their versions from the shared toolchain root.
- PSP and Vita CMake toolchain files configure a trivial target in separate build directories.
- The checkout matrix is filled with commit hashes and local/private paths.

## Committed scope

| ID | Task | Owner | Size | Acceptance |
|---|---|---|---|---|
| S0-01 | Verify version control and repository hygiene | TBD | S | Git repository exists; `.gitignore` excludes build output, `site/`, `ai-memory.db*`, traces, logs and checkouts |
| S0-02 | Create the minimal headless CMake skeleton | TBD | M | `core/`, `tools/cli`, `tests/` build with C++20; warnings as errors |
| S0-03 | Choose the test framework and add the first test | TBD | S | One test runs under CTest; choice recorded in the sprint file |
| S0-04 | Add CI for build, test and docs | TBD | M | CI runs `cmake --build`, `ctest` and `mkdocs build --strict` |
| S0-05 | Verify the checkout matrix | TBD | M | [`../checkouts.md`](../checkouts.md) is complete; commit hashes recorded |
| S0-06 | Confirm hardware, firmware and PSPLink connectivity | TBD | M | Both PSPs recorded (model, CFW, RAM, clocks, PSPLink port) and Vita identity recorded; low-memory profile noted in [`../hardware.md`](../hardware.md) |
| S0-07 | Review protocol and trace v0 drafts | TBD | M | Decisions and open questions listed; no code written around unresolved framing |
| S0-08 | Design `usbmark` and groom Sprint 1 | TBD | M | Sprint 1 backlog is Ready with acceptance criteria |
| S0-09 | Update docs, memory map and nav | TBD | S | New files linked; `mkdocs build --strict` passes |
| S0-10 | Study the highest-value reference implementations | TBD | M | Initial technique notes for PSPSDK, raylib-psp and PSP-GPLab recorded in [`../analysis/`](../analysis/README.md) |
| S0-11 | Audit the transport and stub the first graphics-lab adapters | TBD | M | PSPLink/USBHostFS limits documented; native GU and raylib-psp adapter stubs exist |
| S0-12 | Establish the shared toolchain root | TBD | M | `/home/psp/toolchains/pspdev` and `/home/psp/toolchains/vitasdk` are readable by `psp`; existing PSPDEV linked or moved |
| S0-13 | Add environment and verification scripts | TBD | S | `scripts/env-psp.sh`, `scripts/env-vita.sh` and `scripts/check-toolchains.sh` work and refuse mixed SDK environments |
| S0-14 | Add per-target CMake toolchain files | TBD | S | `cmake/toolchains/psp.cmake` and `vita.cmake` configure a trivial target in separate build dirs |
| S0-15 | Add dual-target target skeleton | TBD | S | `target/psp/` and `target/vita/` exist with responsibilities documented; no Vita implementation yet |
| S0-16 | Add device type to the protocol draft | TBD | S | PSP/Vita identity and target-scoped metric rules are documented in the protocol spec |
| S0-17 | Plan the Vita feasibility spike | TBD | S | Spike questions for transport, privilege and telemetry are in the Sprint 1/Phase 9 backlog |

## Repository structure to create

The consolidated multi-level layout is in [`../repository-structure.md`](../repository-structure.md). This section is the minimal Sprint 0 subset; do not scaffold every future module yet.

```text
psp-performance-studio/
├── .github/workflows/       # build.yml, docs.yml, matrix per target
├── .gitignore
├── CMakeLists.txt           # headless root
├── CMakePresets.json        # psp/vita debug/release presets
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
| PSPLink Next path or fork unknown | Blocks Sprint 1 | Confirm during S0-05/S0-06 | Open |
| Hardware unavailable or CFW unsupported | Blocks baseline | Confirm early; do not defer to Sprint 1 | Open |
| Test framework choice stalls | Blocks skeleton | Choose a small framework and record the decision | Open |
| Git hosting not chosen | Blocks CI | Repository is initialized and pushed; confirm CI provider | Open |
| VitaSDK is under `/home/psvita` and unreadable by `psp` | Blocks Vita toolchain verification | Move or reinstall into `/home/psp/toolchains/vitasdk`; set ownership | Open |
| Dual-target scope creep | Delays PSP v1 | Keep Vita to toolchain, stub and protocol identity in Sprint 0 | Open |
| Scope creep into telemetry | Delays Phase 0 | Keep Sprint 0 strictly to bootstrap and evidence | Open |

## Decisions needed

| Decision | Options | Needed by | ADR |
|---|---|---|---|
| Test framework | Catch2, doctest, GoogleTest | S0-03 | Record in sprint; ADR only if it constrains more than tests |
| C++ standard | C++20 or C++23 | S0-02 | Prefer C++20 until toolchain support is proven |
| Build presets | Debug, Release, sanitizers | S0-02 | Record in `CMakePresets.json` |
| Target agent privilege | User-mode, kernel, hybrid | Sprint 1 | ADR required |
| Dual-target strategy | PSP-only, PSP-first with Vita backend, simultaneous | S0-12 | Accepted in [ADR-0006](../decisions/0006-dual-target-and-toolchains.md) |
| Toolchain layout | Shared `/home/psp/toolchains`, separate users, SDKs in repo | S0-12 | Accepted in [ADR-0006](../decisions/0006-dual-target-and-toolchains.md) |
| Vita feasibility timing | Sprint 1 parallel, after Phase 1, after v1 | S0-17 | Plan the spike; full support is Phase 9 |
| Git remote and CI provider | Local only, GitHub, other | S0-04 | Record in sprint |

## Evidence and artifacts

- CI run URL or local CI log:
- Checkout commit hashes:
- Toolchain versions and paths: `psp-gcc`, `arm-vita-eabi-gcc`, CMake, Ninja.
- `scripts/check-toolchains.sh` output:
- Device identity: both PSPs and Vita in [`../hardware.md`](../hardware.md), including model, firmware/CFW, RAM, clocks and PSPLink port.
- Protocol/trace review notes:
- Transport audit notes:
- Graphics-lab adapter stubs:
- Reference study notes:
- `mkdocs build --strict` output:

## Definition of Done

- [ ] Git repository exists and `.gitignore` is in place.
- [ ] Headless build and first test pass.
- [ ] CI runs build, test and strict docs build.
- [ ] `/home/psp/toolchains/pspdev` and `/home/psp/toolchains/vitasdk` are readable by `psp`.
- [ ] `scripts/check-toolchains.sh` reports both compilers.
- [ ] PSP and Vita CMake toolchain files configure a trivial target.
- [ ] `target/psp/` and `target/vita/` stubs exist.
- [ ] The protocol draft carries a device type and target-scoped metric rule.
- [ ] [`../checkouts.md`](../checkouts.md) is complete.
- [ ] Both PSPs connect through PSPLink (ports 10000/11000) and are recorded in `hardware.md`; Vita identity is recorded for Phase 9.
- [ ] Protocol/trace v0 review is complete.
- [ ] Sprint 1 backlog is Ready.
- [ ] Initial reference study notes are recorded in `analysis/`.
- [ ] PSPLink transport audit and graphics-lab adapter stubs are recorded.
- [ ] Documentation nav, memory map and links are updated.

## Retrospective

### Worked

-

### Did not work

-

### Actions

-

## Links

- [Sprint process](README.md)
- [Checkout matrix](../checkouts.md)
- [Reference analysis](../analysis/README.md)
- [Dual-target decision](../decisions/0006-dual-target-and-toolchains.md)
- [Repository structure](../repository-structure.md)
- [Phase 0](../phases.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
- [Measurement policy](../measurements/README.md)
