# Repository Checkout Matrix

> **Status:** Living · **Last updated:** 2026-11-28

The original memo names six ecosystem projects but contains **no GitHub URLs**. This page records what is public, what is local or private, and what must be confirmed before a sprint depends on it.

Nothing here is a dependency of the documentation site. Checkouts stay outside this repository.

## 1. Verified upstreams

| Project | Role | Location | Status |
|---|---|---|---|
| **PSPSDK** | SDK and hardware access | [`pspdev/pspsdk`](https://github.com/pspdev/pspsdk) | Public; verified 2026-11-24 |
| **PSPLink Next / USBHostFS Next** | USB transport and remote loader | Closest public upstream: [`pspdev/psplinkusb`](https://github.com/pspdev/psplinkusb); installed from PSPDEV at `bae0ac40` | Public upstream verified; **no "PSPLink Next" fork exists on this machine**, and the installed PSPLink v3.2.1 is the PSPDEV `psplinkusb` build. Phase 0 uses it as-is |
| **raylib-psp** | Graphics and game development | Local checkout `/home/psp/raylib-psp` at `57192548` (6.5-dev, final); lineage [`raysan5/raylib`](https://github.com/raysan5/raylib) via [`raylib4Consoles/raylib4Psp`](https://github.com/raylib4Consoles/raylib4Psp) | Local checkout exists, builds, and is installed into the PSPDEV prefix; active development finished 2026-12-06 |
| **VitaSDK** | PS Vita toolchain | `/home/psp/toolchains/vitasdk`; upstream [`vitasdk/vdpm`](https://github.com/vitasdk/vdpm) | Installed and readable by `psp`; verified 2026-11-28. The original `/home/psvita` copy remains for that account |
| **PSPProfiler** | On-device performance instrumentation | No checkout on this machine; no public repository found | Treated as local/private with an unconfirmed path; nothing in Phase 0 depends on it |
| **PSP-GPLab** | Graphics and hardware benchmarks | No checkout on this machine; no public repository found | Treated as local/private with an unconfirmed path; the Sprint 0 graphics-lab stubs are in-repo |
| **PPSSPP** | Emulator and practical reference | [`hrydgard/ppsspp`](https://github.com/hrydgard/ppsspp) | Public; reference only |
| **uOFW** | PSP firmware reverse engineering | [`uofw/uofw`](https://github.com/uofw/uofw) | Public; reference only |
| **PSP Ghidra scripts** | Reversing tooling | [`pspdev/psp-ghidra-scripts`](https://github.com/pspdev/psp-ghidra-scripts) | Public; reference only |

The absence of a public repository is not a blocker. It means the project is local or private and its exact path must be recorded during Sprint 0.

### Graphics research checkouts

The first graphics comparison set is native GU/GUM, `raylib-psp` at `/home/psp/raylib-psp`, PSPGL, OSLib MODv2 and openTRI. The full library matrix, benchmark suite B01–B30 and experiments EXP001–EXP020 are in [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md). The product promise and acceptance criteria are in [`raylib-psp.md`](raylib-psp.md). URLs from the discussion must be verified before pinning.

## 2. Pinned revisions on this workstation

Verified 2026-11-28. A measurement is only reproducible if these exact revisions are recorded with it.

| Component | Revision | Where it is recorded |
|---|---|---|
| `raylib-psp` | `57192548` (branch `master`, `6.5-dev`, final; 2026-12-06) | `/home/psp/raylib-psp`; origin `nikmes/raylib.git`, upstream `raysan5/raylib.git`; verified in Sprint 30 |
| `raylib4Psp` upstream reference | `4fb1edb8fcabf82b5706245d6b9e2ba69af76f84` | `/home/psp/raylib4Psp` (read-only reference) |
| PSPSDK | `c3da4314d783ac26323e5cdaf8163ac369c2089d` (2026-10-29) | `/home/psp/pspdev/build.txt` |
| psplinkusb | `bae0ac40b2b52eb5762ecb52df4e7bb8e6c7ad5f` (2026-10-28) | `/home/psp/pspdev/build.txt`; installed as PSPLink v3.2.1 |
| binutils (Allegrex 2.44) | `a8b53fe2b5825fa86337623c743d21a19aeb0daf` | `/home/psp/pspdev/build.txt` |
| gcc | `1a33997924916ff5a6f61b64179ff9c8921f46c6` (reports 15.2.0) | `/home/psp/pspdev/build.txt` |
| newlib | `09d1adaf18bdac953fc401deb3c04e41ae9ee510` | `/home/psp/pspdev/build.txt` |
| VitaSDK | version `0.1.3`, source `b9f96d43e9a67f5b8a8b5543b858d05d6bb6b5e6` | `/home/psp/toolchains/vitasdk/share/vdpm/release-info.txt` |

`/home/psp/pspdev/build.txt` is the authoritative record of the installed PSPDEV; quote its lines rather than remembering versions. Neither SDK is a git checkout, so the recorded revision is the only provenance available.

### Known gaps

- `PSPLink Next / USBHostFS Next`: no local fork or repository exists on this machine. The running PSPLink is the pspdev-shipped `psplinkusb` revision above, version 3.2.1 on both consoles. A future fork must be recorded here before a sprint depends on it.
- `PSPProfiler`: no checkout found anywhere under `/home/psp`. Status: local/private, path unconfirmed.
- `PSP-GPLab`: no checkout found anywhere under `/home/psp`. Status: local/private, path unconfirmed.
- `/home/psp/psplink-pkg` is an installed package directory, not a git checkout; it is not provenance.
- `/home/psp/psp_sdk_660` is a Sony SDK installer tree and is **not** used as a build input; the open PSPDEV toolchain is the only SDK this project builds against.

## 3. Suggested sibling layout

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

## 4. Clone commands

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

## 5. What to study

Use [`analysis/README.md`](analysis/README.md) as the study plan. It maps each checkout to the techniques to examine: GE submission and batching in raylib-psp and PSPSDK, VFPU and scratchpad use, memory pools, instrumentation overhead in PSPProfiler, benchmark scenes in PSP-GPLab, GE semantics in PPSSPP, kernel behaviour in uOFW, and symbolization in the Ghidra scripts.

Record findings as `analysis/<repository>.md`; do not leave them in chat.

## 6. Reproducibility rules

- Record repository URL and **commit hash** for every checkout used in a measurement.
- Pin the PSPDEV and VitaSDK versions; record the selected toolchain in every build.
- Record the `raylib-psp` revision in benchmark manifests.
- Never commit third-party checkouts, build outputs or SDK binaries.
- Keep SDKs under `/home/psp/toolchains`, never inside the repository.
- Source one SDK environment per shell; never source `env-psp.sh` and `env-vita.sh` together.
- Treat the local/private PSPProfiler and PSP-GPLab locations as part of the build environment, not as public dependencies.

## 7. Sprint 0 verification checklist

Verified 2026-11-28 unless noted.

- [x] `psp-gcc --version` works (`15.2.0`) and `psp-config --psp-prefix` reports `/home/psp/pspdev/psp`. Note: `psp-config` has no `--version` option; use `--psp-prefix` to prove it runs.
- [x] `/home/psp/toolchains/pspdev` exists and is selected by `scripts/env-psp.sh` (`PSPDEV=/home/psp/pspdev`).
- [x] VitaSDK is readable by `psp` and lives at `/home/psp/toolchains/vitasdk`.
- [x] `arm-vita-eabi-gcc --version` works when `scripts/env-vita.sh` is active (`15.2.0`).
- [x] `scripts/check-toolchains.sh` reports both targets (all checks PASS).
- [x] PSPSDK source path is known: the installed SDK at `/home/psp/toolchains/pspdev/psp/sdk` is sufficient; no separate source checkout is required.
- [x] PSPLink Next / USBHostFS Next path is resolved for Phase 0: no fork exists on this machine, the installed PSPLink is pspdev `psplinkusb` `bae0ac40`, version 3.2.1 on both consoles. A fork, if ever created, must be recorded here first.
- [x] `../raylib-psp` exists and its build status is known: built and installed into the PSPDEV prefix as `libraylib.a` (1.9 MB, 2026-11-28) with headers at `include/raylib.h`.
- [x] PSPProfiler location confirmed as **absent** from this machine; treated as local/private with an unconfirmed path.
- [x] PSP-GPLab location confirmed as **absent** from this machine; treated as local/private with an unconfirmed path.
- [x] Optional reference checkouts: `../raylib4Psp` present at `4fb1edb8`; PPSSPP, uOFW and the Ghidra scripts are explicitly not checked out and are not required for Phase 0.
- [x] Commit hashes are recorded for Sprint 1 measurements (see §2).

## 8. Related documents

- [`sprints/sprint-00-kickoff.md`](sprints/sprint-00-kickoff.md) — the sprint that performs this verification.
- [ADR-0006](decisions/0006-dual-target-and-toolchains.md) — dual-target strategy and shared toolchain root.
- [`analysis/README.md`](analysis/README.md) — what to study in each checkout and where findings go.
- [`analysis/graphics-libraries.md`](analysis/graphics-libraries.md) — graphics library matrix, benchmarks and experiments.
- [`measurements/README.md`](measurements/README.md) — where measured baselines and environment manifests live.
- [`specs/benchmarking.md`](specs/benchmarking.md) — the environment contract.
- [`references.md`](references.md) — documentation sources, as distinct from code checkouts.
