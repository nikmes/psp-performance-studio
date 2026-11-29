# Sprint 7 — Sampling and hotpaths

> **Status:** Ready · **Phase:** 2 · **Dates:** TBD (one week)
> **Previous:** [Sprint 6 — Profiler block and instrumentation](sprint-06-profiler-block.md) · **Next:** Sprint 8 — GE counters and Phase 2 gate

## Goal

Produce PC samples on real hardware, turn them into a hotpath ranking, and prove the ranking is stable and attributable.

## Readiness

- [ADR-0018](../decisions/0018-sampling-requires-kernel.md): sampling is a kernel module; a 2 122-byte kernel module loads and runs on lane B.
- The profiler block is dead (sixteen zero reads), so nothing depends on it.
- `core/symbols` resolves ELF32 symbols with an explicit `unknown` bucket.
- A workload that fits beside a kernel module exists: `ge_probe` (210 K), `gu_window` (174 K).
- Instrumentation costs 7.6 % on a draw-heavy scene — the labelled alternative.

## Decisions

| Decision | Adopted | Why |
|---|---|---|
| Sampling rate | 1 kHz default, configurable | Fast enough to catch a 1 ms frame's hot loop, cheap enough for a timer interrupt |
| Where samples go | Kernel module writes `(epc, timestamp)` records to `host0:/sampler/samples.bin` | Same file channel as telemetry; no new transport |
| Trace representation | `event` records with a typed payload | `event` already exists; no format change |
| Attribution | Per module: base from `modlist`, symbols from each ELF | A bare address is not a hotpath |
| Kernel vs user samples | Tagged; user-mode samples are the default ranking | Time in the kernel says little about application code |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S7-01 | Kernel sampler skeleton | psp | L | S6-02 | Ready | Timer fires at the configured rate; EPC captured; samples written to `host0:/sampler/samples.bin`; stops cleanly; a run with no application still produces samples |
| S7-02 | Import samples into a trace | psp | M | S7-01 | Ready | `capture --samples <file>` writes `event` records; the trace's `content_hash` is stable across replays |
| S7-03 | Hotpath aggregation | psp | M | S7-02 | Ready | Samples ranked by address, then by symbol per module; unresolved addresses in an explicit `unknown` row, never dropped silently |
| S7-04 | Skid and overhead | psp | M | S7-01 | Ready | Timer cost measured on a spin workload; skid estimated and stated; the sampling mode labelled with its cost |
| S7-05 | Validate against a known profile | psp | M | S7-03 | Ready | A workload whose hot function is known dominates the ranking; the ranking is stable across three runs; a wrong-symbol attribution is investigated, not averaged |
| S7-06 | Groom Sprint 8 | psp | S | S7-05 | Ready | Sprint 8 Ready: GE counters and the Phase 2 gate |

## Implementation order

1. **S7-01 first** — it is the only task with an unknown (timer in a kernel module beside a live application).
2. **S7-02** as soon as samples exist; host-only.
3. **S7-03** then turns samples into names.
4. **S7-04 and S7-05** share one device session.
5. **S7-06** closes.

## Measurement plan

| Question | How |
|---|---|
| Does the timer fire at the configured rate? | Sample count over a known duration |
| Is the ranking stable? | Three runs, same ranking, same top symbol |
| What does sampling cost? | Spin workload with the timer on and off |
| How wrong is attribution? | A known hot function; any other top symbol is a finding |

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Timer interrupt in a kernel module beside an app | Crash or missed samples | Prove the timer alone first, then with a workload | Open |
| EPC captured in kernel mode | Ranking dominated by kernel code | Tag samples; rank user-mode by default | Open |
| Symbol mismatch across modules | Wrong names | Per-module base from `modlist`; `unknown` bucket | Open |
| Skid understates short functions | Misleading hot loop | Quantify on a known workload; document | Open |
| Kernel module and agent both use `host0:` | Interleaved writes | Separate directories; no shared files | Known |

## Definition of Done

- [ ] Samples produced at the configured rate on lane B.
- [ ] Samples imported into a trace with a stable hash.
- [ ] Ranking with symbol names and an `unknown` row.
- [ ] Sampling cost and skid measured and stated.
- [ ] Ranking validated against a known workload and stable across three runs.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.
- [ ] Sprint 8 Ready.

## Links

- [Phase 2 overview](phase-2.md)
- [ADR-0018 sampling requires kernel](../decisions/0018-sampling-requires-kernel.md)
- [Measurement: profiler block](../measurements/2026-11-29-profiler-block.md)
- [Measurement: GU counters](../measurements/2026-11-29-gu-counters.md)
- [Sprint process](README.md)
