# Sprint 7 — Sampling and hotpaths

> **Status:** Ready · **Phase:** 2 · **Dates:** TBD (one week)
> **Previous:** [Sprint 6 — Profiler block and instrumentation](sprint-06-profiler-block.md) · **Next:** Sprint 8 — Aggregation, code size, gate

## Goal

Produce PC samples on real hardware, turn them into a hotpath ranking, and prove the ranking is stable and attributable.

## Readiness

- [ADR-0018](../decisions/0018-sampling-requires-kernel.md): sampling is a kernel module; a kernel module loads and runs on lane B.
- The profiler block is dead (sixteen zero reads); nothing depends on it.
- `core/symbols` resolves ELF32 symbols with an explicit `unknown` bucket.
- Trace has an `event` record type; the recorder streams and replays.
- Instrumentation costs 7.6 % on a draw-heavy scene — the labelled alternative.
- Available kernel APIs: `sceKernelSetAlarm` (pspthreadman.h), `sceKernelGetModuleIdList` and `sceKernelQueryModuleInfo` (pspmodulemgr.h).

## How sampling will work

The details that decide whether this is implementable, settled here rather
than in the middle of S7-01:

| Concern | Decision |
|---|---|
| Interrupt source | `sceKernelSetAlarm(1000/rate µs, handler, arg)` — **rejected by measurement**: it calls a kernel callback, so EPC is kernel, not the user PC |
| EPC capture | read COP0 `EPC` (`$14`) in the handler; no library call |
| Privilege of the sample | From the EPC address range (`< 0x88000000` = user); `Status.KSU` reads kernel inside the handler and is useless |
| I/O in the handler | **None.** The handler pushes into a preallocated ring; a kernel thread drains it to `host0:/sampler/samples.bin` |
| Ring full | drop the sample and increment a drop counter in the file header; the count is reported, never hidden |
| Module attribution | the sampler writes a module table into the file header from `sceKernelGetModuleIdList` + `sceKernelQueryModuleInfo`, so names and bases do not depend on `modlist` |
| Sample record | 8 bytes: `u32 epc`, `u8 mode` (1 user, 2 kernel), `u8 flags`, `u16 reserved` |
| File header | magic `PSPSAMP1`, `rate_hz`, `start_ts_us`, `sample_count`, `dropped`, module count, then per module `char name[32]`, `u32 base`, `u32 size` |
| Disabling sampling | `rate_hz = 0` means the module loads but arms no alarm — the control arm for the overhead measurement |

## Decisions

| Decision | Adopted | Why |
|---|---|---|
| Sampling rate | 1 kHz default, configurable | Catches a 1 ms frame's hot loop; cheap enough for an alarm |
| Where samples go | one file per run under `host0:/sampler/` | Same file channel as telemetry; no new transport |
| Trace representation | `event` records, payload `u32 epc + u8 mode` | `event` exists; no format change |
| Attribution | module table in the file header, not `modlist` | The shell's output is not a reliable session record and drifts |
| Validation workload | a new `target/psp/spin/` with a known `hot_loop` symbol | A known answer is the only way to prove a ranking |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S7-01 | Kernel sampler skeleton | psp | L | S6-02 | **In progress — mechanism wrong** | Rate and plumbing work: 4 898 samples in 5 s (2 % low), zero drops, module table of 50 entries, import and ranking functional. **But every sample is kernel-context**: `sceKernelSetAlarm` invokes a kernel callback, so there is no user PC to capture. See [`../measurements/2026-11-29-sampling-mechanism.md`](../measurements/2026-11-29-sampling-mechanism.md) |
| S7-02 | Import samples into a trace | psp | M | S7-01 | Ready | `capture --samples <file>` validates the header, writes one `event` record per sample (epc, mode), reports dropped samples, and the trace hash is stable across replays |
| S7-03 | Hotpath aggregation | psp | M | S7-02 | Ready | Samples ranked by symbol using the header's module table and `core/symbols`; user and kernel counts separated; unresolved addresses in an explicit `unknown` row with their count |
| S7-04 | Skid and overhead | psp | M | S7-01 | Ready | The same spin workload with `rate_hz=0` and `rate_hz=1000`, three runs each, medians and spreads; alarm cost as a percentage and skid stated |
| S7-05 | Validate against a known profile | psp | M | S7-03 | Ready | `hot_loop` is the top user symbol in three runs; its share is reported; any other top symbol is investigated and explained before the sprint closes |
| S7-06 | Groom Sprint 8 | psp | S | S7-05 | Ready | Sprint 8 Ready: aggregation, code size/I-cache, Phase 2 gate |

## Implementation order

1. **S7-01 first** — the only task with a real unknown (alarm in a kernel module beside a live application).
2. **S7-02** as soon as samples exist; host-only.
3. **S7-03** turns samples into names.
4. **S7-04 and S7-05** share one device session.
5. **S7-06** closes.

## Measurement plan

| Question | How |
|---|---|
| Does the alarm fire at the configured rate? | `sample_count / duration` against the requested rate |
| Is the ranking stable? | Three runs; same top user symbol; share reported |
| What does sampling cost? | Spin workload, `rate_hz=0` vs `1000`, three runs each |
| How wrong is attribution? | A known `hot_loop`; any other top symbol is a finding |

## Blocker

The alarm mechanism cannot sample user code. S7-01 needs a real interrupt
handler on a timer source before S7-02..S7-05 can mean anything. Choosing that
source is the open question: the system timer is already owned by the kernel's
delay/alarm machinery, and VBlank is 60 Hz.

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Alarm handler doing I/O or allocating | Crash or missed samples | Handler only writes to a ring; the drain thread does I/O | Open |
| Ring overrun at 1 kHz | Silent loss | Drop counter in the header, reported by the importer | Open |
| Kernel-mode samples dominate | Ranking describes the kernel, not the app | Tag mode; rank user-mode by default | Open |
| Module table stale after a reload | Wrong names | Sampler refreshes the table at start; sessions are one run each | Open |
| Skid understates short functions | Misleading hot loop | Quantify on the spin workload; state the number | Open |
| Kernel module and agent both use `host0:` | Interleaved writes | Separate directories (`sampler/`, `telemetry/`) | Known |

## Definition of Done

- [ ] Samples produced at the configured rate within ±5 %, drops reported.
- [ ] Samples imported into a trace with a stable hash.
- [ ] Ranking with symbol names, user/kernel split, and an `unknown` row.
- [ ] Sampling cost and skid measured and stated.
- [ ] `hot_loop` is the top user symbol in three runs.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.
- [ ] Sprint 8 Ready.

## Links

- [Phase 2 overview](phase-2.md)
- [ADR-0018 sampling requires kernel](../decisions/0018-sampling-requires-kernel.md)
- [Measurement: profiler block](../measurements/2026-11-29-profiler-block.md)
- [Measurement: GU counters](../measurements/2026-11-29-gu-counters.md)
- [Sprint process](README.md)
