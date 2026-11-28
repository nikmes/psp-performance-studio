# Repository Checkout Matrix

> **Status:** Living · **Last updated:** 2026-11-28

The original memo names six ecosystem projects but contains **no GitHub URLs**. This page records what is public, what is local or private, and what must be confirmed before a sprint depends on it.

Nothing here is a dependency of the documentation site. Checkouts stay outside this repository.

## 1. Verified upstreams

| Project | Role | Location | Status |
|---|---|---|---|
| **PSPSDK** | SDK and hardware access | [`pspdev/pspsdk`](https://github.com/pspdev/pspsdk) | Public; verified 2026-11-24 |
| **PSPLink Next / USBHostFS Next** | USB transport and remote loader | Closest public upstream: [`pspdev/psplinkusb`](https://github.com/pspdev/psplinkusb) | Public upstream verified; no public "PSPLink Next" repository found — confirm the local fork before Sprint 1 |
| **raylib-psp** | Graphics and game development | Local checkout `/home/psp/raylib-psp` (sibling `../raylib-psp`); upstream lineage [`raylib4Consoles/raylib4Psp`](https://github.com/raylib4Consoles/raylib4Psp) | Local checkout exists; upstream public |
| **VitaSDK** | PS Vita toolchain | Target `/home/psp/toolchains/vitasdk`; currently under `/home/psvita`; upstream [`vitasdk/vdpm`](https://github.com/vitasdk/vdpm) | Installed under another user; `psp` cannot read `/home/psvita` — relocate in Sprint 0 |
| **PSPProfiler** | On-device performance instrumentation | No public repository found | Confirm the local/private location and owner |
| **PSP-GPLab** | Graphics and hardware benchmarks | No public repository found | Confirm the local/private location and owner |
| **PPSSPP** | Emulator and practical reference | [`hrydgard/ppsspp`](https://github.com/hrydgard/ppsspp) | Public; reference only |
| **uOFW** | PSP firmware reverse engineering | [`uofw/uofw`](https://github.com/uofw/uofw) | Public; reference only |
| **PSP Ghidra scripts** | Reversing tooling | [`pspdev/psp-ghidra-scripts`](https://github.com/pspdev/psp-ghidra-scripts) | Public; reference only |

The absence of a public repository is not a blocker. It means the project is local or private and its exact path must be recorded during Sprint 0.

### Graphics research checkouts

The first graphics comparison set is native GU/GUM, `raylib-psp` at `/home/psp/raylib-psp`, PSPGL, OSLib MODv2 and openTRI. The full library matrix, benchmark suite B01–B30 and experiments EXP001–EXP020 are in [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md). The product promise and acceptance criteria are in [`raylib-psp.md`](raylib-psp.md). URLs from the discussion must be verified before pinning.

## 2. Suggested sibling layout

The consolidated structure at all four levels is in [`repository-structure.md`](repository-structure.md). Keep checkouts next to this repository, never inside it:

```text
~/
├── psp-performance-studio/     # this repository
├── pspdev/ -> toolchains/pspdev
├── toolchains/
│   ├── pspdev/                 # PSPDEV
│   └── vitasdk/                # VitaSDK
├── pspsdk/                     # optional source checkout
├── psplinkusb/                 # public upstream for the link
├── raylib-psp/                 # local raylib-psp checkout
├── psp-profiler/               # local/private, path to confirm
├── psp-gplab/                  # local/private, path to confirm
├── ppsspp/                     # optional reference
└── uofw/                       # optional reference
```

One developer account (`psp`) owns the workspace. Select one SDK per shell with `scripts/env-psp.sh` or `scripts/env-vita.sh`; never source both.

Inspect existing checkouts before cloning. The current environment already contains the PSPDEV toolchain, the project checkout `/home/psp/raylib-psp`, and an upstream `~/raylib4Psp` reference. Use `/home/psp/raylib-psp` for project work.

## 3. Clone commands

Only run these if the checkout is not already present:

```bash
git clone https://github.com/pspdev/pspsdk.git            ../pspsdk
git clone https://github.com/pspdev/psplinkusb.git        ../psplinkusb
git clone https://github.com/raylib4Consoles/raylib4Psp.git ../raylib4Psp  # upstream reference; project work uses /home/psp/raylib-psp
git clone https://github.com/hrydgard/ppsspp.git          ../ppsspp
git clone https://github.com/uofw/uofw.git                ../uofw
git clone https://github.com/pspdev/psp-ghidra-scripts.git ../psp-ghidra-scripts
```

Do not clone directly into `psp-performance-studio/`. A checkout inside the project tree contaminates search, indexing and packaging.

## 4. What to study

Use [`analysis/README.md`](analysis/README.md) as the study plan. It maps each checkout to the techniques to examine: GE submission and batching in raylib-psp and PSPSDK, VFPU and scratchpad use, memory pools, instrumentation overhead in PSPProfiler, benchmark scenes in PSP-GPLab, GE semantics in PPSSPP, kernel behaviour in uOFW, and symbolization in the Ghidra scripts.

Record findings as `analysis/<repository>.md`; do not leave them in chat.

## 5. Reproducibility rules

- Record repository URL and **commit hash** for every checkout used in a measurement.
- Pin the PSPDEV and VitaSDK versions; record the selected toolchain in every build.
- Record the `raylib-psp` revision in benchmark manifests.
- Never commit third-party checkouts, build outputs or SDK binaries.
- Keep SDKs under `/home/psp/toolchains`, never inside the repository.
- Source one SDK environment per shell; never source `env-psp.sh` and `env-vita.sh` together.
- Treat the local/private PSPProfiler and PSP-GPLab locations as part of the build environment, not as public dependencies.

## 6. Sprint 0 verification checklist

- [ ] `psp-gcc --version` and `psp-config --version` work.
- [ ] `/home/psp/toolchains/pspdev` exists and is selected by `scripts/env-psp.sh`.
- [ ] VitaSDK is readable by `psp` and lives at `/home/psp/toolchains/vitasdk`.
- [ ] `arm-vita-eabi-gcc --version` works when `scripts/env-vita.sh` is active.
- [ ] `scripts/check-toolchains.sh` reports both targets.
- [ ] PSPSDK source path is known, or the toolchain installation is sufficient.
- [ ] PSPLink Next / USBHostFS Next path is confirmed.
- [ ] `../raylib-psp` exists and its build status is known.
- [ ] PSPProfiler location and owner are confirmed.
- [ ] PSP-GPLab location and owner are confirmed.
- [ ] Optional reference checkouts are located or explicitly skipped.
- [ ] Commit hashes are recorded for Sprint 1 measurements.

## 7. Related documents

- [`sprints/sprint-00-kickoff.md`](sprints/sprint-00-kickoff.md) — the sprint that performs this verification.
- [ADR-0006](decisions/0006-dual-target-and-toolchains.md) — dual-target strategy and shared toolchain root.
- [`analysis/README.md`](analysis/README.md) — what to study in each checkout and where findings go.
- [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md) — graphics library matrix, benchmarks and experiments.
- [`measurements/README.md`](measurements/README.md) — where measured baselines and environment manifests live.
- [`specs/benchmarking.md`](specs/benchmarking.md) — the environment contract.
- [`references.md`](references.md) — documentation sources, as distinct from code checkouts.
