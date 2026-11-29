# Sprint 6 — Profiler block and instrumentation foundation

> **Status:** Ready · **Phase:** 2 · **Dates:** TBD (one week)
> **Previous:** [Sprint 5 — Replay, real workload, gate](sprint-05-replay-and-gate.md) · **Next:** Sprint 7 — Sampling and hotpaths

## Goal

Settle whether Allegrex time can be sampled at all on these consoles, and put the instrumentation that does not depend on the answer behind a compile flag.

## Why this comes first

Phase 2's exit criteria are hotpath rankings, GE counters and symbolization. Two
of those depend on one unknown the Phase 1 gate deferred: **can we capture a PC
at all?** A user-mode module cannot install the exception handler a timer-based
sampler needs, so the answer decides whether Phase 2 needs a kernel PRX — which
[ADR-0008](../decisions/0008-target-agent-privilege.md) permits only on
evidence.

The reported profiler block at `0xBC400000` may make sampling unnecessary, or may
be unreadable. Nobody has looked.

## Readiness

- Agent, recorder and live capture work on lane B; 30-minute capture reconciled.
- Workloads that fit the 298 KiB block exist: `ge_probe` (210 K), `gu_window` (174 K).
- ADR-0010 already chooses PC sampling as the default method; ADR-0008 sets the
  user-mode-first rule.
- Lane discipline: lock, work, unlock; a faulted module poisons the next load,
  so every harness resets first.

## Decisions this sprint must make

| Decision | Options | Recommendation | Needed by |
|---|---|---|---|
| Sampling implementation | User-mode sampler; kernel PRX timer/exception; no sampling | Decide from S6-01 evidence, not preference. If the profiler block is readable, prefer it | S6-02 |
| Kernel privilege | Stay user-mode; introduce a kernel PRX | Only with evidence. A kernel PRX must be justified in an ADR amendment, and the consoles run ARK-5/ARK-4, so a kernel PRX is plausible but not assumed | S6-02 |
| Instrumentation scope | Full GU/GUM; counters only | Counters first: draws, vertices, commands, texture switches. Full command capture is Phase 3 | S6-03 |
| Symbolization input | ELF only; ELF + DWARF | ELF symbols first; DWARF only if line-level attribution is needed | S6-04 |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S6-01 | Probe the reported profiler block | psp | S | — | Ready | `0xBC400000` read at user privilege: readable or fault, recorded with the exact access width and the exception if any; result written to the measurement file, even if the answer is "unavailable" |
| S6-02 | Decide the sampling implementation | psp | M | S6-01 | Ready | ADR recording the method with the probe's evidence; if a kernel PRX is required, an ADR-0008 amendment says why and what it collects; if sampling is impossible, say so and fall back to instrumentation-only |
| S6-03 | GU/GUM counters behind a compile flag | psp | L | — | Ready | A build flag enables counters for draws, vertices, submitted commands and texture switches; a `gu_window` run with the flag reports them; with the flag off the binary is unchanged in behaviour |
| S6-04 | Symbolization skeleton | psp | M | — | Ready | An ELF's symbols load with load address and module base; a known function address resolves to its name; an unknown address resolves to an explicit "unknown" bucket |
| S6-05 | Measure instrumentation overhead | psp | M | S6-03 | Ready | The same scene run with counters on and off, three runs each, spread reported; the cost stated as a percentage |
| S6-06 | Groom Sprint 7 | psp | S | S6-05 | Ready | Sprint 7 Ready: sampling and hotpaths, with the method chosen and the evidence it must produce |

## Implementation order

1. **S6-01 first.** It is minutes of console time and decides two later tasks.
2. **S6-02** immediately after, while the evidence is fresh.
3. **S6-03 and S6-04 run in parallel**, both host-heavy, one device verification each.
4. **S6-05** uses the S6-03 build.
5. **S6-06** closes.

## Measurement plan

| Question | How |
|---|---|
| Is the profiler block readable? | Load a probe that reads one word at user privilege; record value or exception |
| What does instrumentation cost? | Same scene, flag on/off, 3 runs each, median and spread |
| Do symbols resolve? | Resolve a known function and a deliberately unknown address |

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Profiler block is unreadable at user privilege | Sampling needs a kernel PRX | S6-02 records the consequence; kernel work gets its own ADR | Open |
| Kernel PRX cannot load on ARK-5/ARK-4 | Sampling unavailable | Probe first; do not assume | Open |
| Instrumentation distorts the scene | Counters change what they measure | S6-05 quantifies it; a high-cost mode is labelled, not hidden | Open |
| Symbol/build mismatch | Wrong function names in rankings | Record build hash with symbols; unknown bucket rather than a guess | Open |
| A failed module poisons the next load | False size failures | Reset before every run, as the Phase 1 harnesses do | Known |

## Definition of Done

- [ ] Profiler-block verdict recorded, including the failure mode if unreadable.
- [ ] Sampling ADR accepted, with the kernel question answered.
- [ ] GU counters behind a flag, demonstrated on a real scene.
- [ ] Symbols resolve a known address and bucket an unknown one.
- [ ] Instrumentation overhead measured with spread.
- [ ] `./scripts/ci-local.sh` and `mkdocs build --strict` pass.
- [ ] Sprint 7 Ready.

## Links

- [Phase 2 overview](phase-2.md)
- [Phase 1 gate](phase-1-gate.md)
- [ADR-0008 target agent privilege](../decisions/0008-target-agent-privilege.md)
- [ADR-0010 CPU profiling method](../decisions/0010-cpu-profiling-method.md)
- [Measurements](../measurements/README.md)
- [Sprint process](README.md)
