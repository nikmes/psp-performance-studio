# Sprint 0 — Kickoff

> **Status:** Planned · **Phase:** 0 · **Dates:** TBD
> **Previous:** none · **Next:** [Sprint 1 — USB baseline](sprint-01-usb-baseline.md)

## Goal

Make the repository buildable, the toolchain and checkouts known, and the measurement questions testable before writing measurement code.

## Demo

- `psp-studio-cli --version` builds and runs headlessly.
- The documentation site builds strictly.
- A PSP is detected through PSPLink and its model, firmware and motherboard revision are recorded.
- The checkout matrix is filled with commit hashes and local/private paths.

## Committed scope

| ID | Task | Owner | Size | Acceptance |
|---|---|---|---|---|
| S0-01 | Initialize version control and repository hygiene | TBD | S | Git repository exists; `.gitignore` excludes build output, `site/`, `ai-memory.db*`, traces, logs and checkouts |
| S0-02 | Create the minimal headless CMake skeleton | TBD | M | `core/`, `tools/cli`, `tests/` build with C++20; warnings as errors |
| S0-03 | Choose the test framework and add the first test | TBD | S | One test runs under CTest; choice recorded in the sprint file |
| S0-04 | Add CI for build, test and docs | TBD | M | CI runs `cmake --build`, `ctest` and `mkdocs build --strict` |
| S0-05 | Verify the checkout matrix | TBD | M | [`../checkouts.md`](../checkouts.md) is complete; commit hashes recorded |
| S0-06 | Confirm hardware, firmware and PSPLink connectivity | TBD | M | At least one PSP model, CFW/HEN and motherboard revision recorded; PSPLink connects |
| S0-07 | Review protocol and trace v0 drafts | TBD | M | Decisions and open questions listed; no code written around unresolved framing |
| S0-08 | Design `usbmark` and groom Sprint 1 | TBD | M | Sprint 1 backlog is Ready with acceptance criteria |
| S0-09 | Update docs, memory map and nav | TBD | S | New files linked; `mkdocs build --strict` passes |
| S0-10 | Study the highest-value reference implementations | TBD | M | Initial technique notes for PSPSDK, raylib-psp and PSP-GPLab recorded in [`../analysis/`](../analysis/README.md) |
| S0-11 | Audit the transport and stub the first graphics-lab adapters | TBD | M | PSPLink/USBHostFS limits documented; native GU and raylib-psp adapter stubs exist |

## Repository structure to create

The consolidated multi-level layout is in [`../repository-structure.md`](../repository-structure.md). This section is the minimal Sprint 0 subset; do not scaffold every future module yet.

```text
psp-performance-studio/
├── .github/workflows/       # build.yml, docs.yml
├── .gitignore
├── CMakeLists.txt           # headless root
├── CMakePresets.json        # debug/release presets
├── cmake/                   # shared CMake helpers, if needed
├── core/
│   ├── CMakeLists.txt
│   ├── include/pspstudio/   # public core headers
│   └── src/                 # version.cpp and the first skeleton
├── tools/
│   └── cli/                 # psp-studio-cli
│       ├── CMakeLists.txt
│       └── main.cpp
├── tests/
│   └── CMakeLists.txt       # CTest registration
├── scripts/                 # existing serve-docs.sh and future utilities
└── docs/                    # existing documentation site
```

Add `core/telemetry`, `core/protocol`, `tools/usbmark` and similar directories only when a sprint commits work in them.

### Bootstrap commands (run during the sprint, not now)

```bash
git init
mkdir -p core/include/pspstudio core/src tools/cli tests .github/workflows
```

Do not commit third-party checkouts or SDK binaries.

## Stretch

- Add a `CMakePresets.json` sanitizer preset.
- Add a `psp-studio-cli doctor` command that reports toolchain and checkout status.

## Out of scope

- Any measurement implementation.
- The target agent.
- GUI work.
- Protocol or trace implementation.

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| PSPLink Next path or fork unknown | Blocks Sprint 1 | Confirm during S0-05/S0-06 | Open |
| Hardware unavailable or CFW unsupported | Blocks baseline | Confirm early; do not defer to Sprint 1 | Open |
| Test framework choice stalls | Blocks skeleton | Choose a small framework and record the decision | Open |
| Git hosting not chosen | Blocks CI | Start local Git; choose remote before CI | Open |
| Scope creep into telemetry | Delays Phase 0 | Keep Sprint 0 strictly to bootstrap and evidence | Open |

## Decisions needed

| Decision | Options | Needed by | ADR |
|---|---|---|---|
| Test framework | Catch2, doctest, GoogleTest | S0-03 | Record in sprint; ADR only if it constrains more than tests |
| C++ standard | C++20 or C++23 | S0-02 | Prefer C++20 until toolchain support is proven |
| Build presets | Debug, Release, sanitizers | S0-02 | Record in `CMakePresets.json` |
| Target agent privilege | User-mode, kernel, hybrid | Sprint 1 | ADR required |
| Git remote and CI provider | Local only, GitHub, other | S0-04 | Record in sprint |

## Evidence and artifacts

- CI run URL or local CI log:
- Checkout commit hashes:
- Device identity: model, motherboard revision, firmware/CFW, clock configuration.
- Protocol/trace review notes:
- Transport audit notes:
- Graphics-lab adapter stubs:
- Reference study notes:
- `mkdocs build --strict` output:

## Definition of Done

- [ ] Git repository exists and `.gitignore` is in place.
- [ ] Headless build and first test pass.
- [ ] CI runs build, test and strict docs build.
- [ ] [`../checkouts.md`](../checkouts.md) is complete.
- [ ] One PSP connects through PSPLink and its identity is recorded.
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
- [Phase 0](../phases.md)
- [Protocol spec](../specs/protocol.md)
- [Trace format](../specs/trace-format.md)
- [Measurement policy](../measurements/README.md)
