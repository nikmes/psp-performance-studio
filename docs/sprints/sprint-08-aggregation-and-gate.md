# Sprint 8 — Aggregation, code size and the Phase 2 gate

> **Status:** Ready · **Phase:** 2 · **Dates:** after Sprint 7
> **Previous:** [Sprint 7 — Instrumented hotpaths](sprint-07-sampling-hotpaths.md) · **Next:** Phase 3 — GE and frame timeline

## Goal

Answer where Allegrex time goes *between* functions, size the code the console
actually runs, and close Phase 2 on evidence rather than on activity.

## Demo

On lane B: `counters.txt` from one run showing edge counts equal to the chain's
call counts; `modinfo @Spin` TextSize next to the ELF `.text` size within 2 %;
`trace-analyzer resolve spin.elf` naming `hot_loop` from a real base address and
returning `unknown` for an address outside every symbol; then the gate document
with all six items linked.

## Readiness

- Counters are exact and ranked by cost ([Sprint 7](sprint-07-sampling-hotpaths.md)): 7 172 / 28 688 calls, +0.85 % overhead.
- `core/symbols` resolves ELF32 symbols against a module base and returns an
  explicit `unknown`; `hot_loop` is at `0x380` (52 bytes), `light_loop` at
  `0x3b4` (44 bytes) in `spin-plain.elf`.
- `pspsh modinfo @<name>` prints `TextAddr`, `TextSize` and the segment range,
  so text size needs no new device code.
- GU counters reproduce a known draw/vertex picture at +7.6 % cost.
- The profiler block is dead and sampling is deferred ([ADR-0018](../decisions/0018-sampling-requires-kernel.md), [ADR-0019](../decisions/0019-sampling-deferred.md)).

## How it will work

| Concern | Decision |
|---|---|
| Call chain | `outer_loop` calls `mid_loop` calls `inner_loop`, once each per round, added beside `hot_loop`/`light_loop` rather than inside them, so Sprint 7's numbers stay comparable |
| Edge record | one row per edge named `caller>callee` in the same `counts.txt`; `counts` already accepts any token without spaces, so no format change |
| Edge meaning | invocations of that callee from that caller; edges are never summed into a function's totals |
| Text size, in memory | `TextSize` from `pspsh modinfo @Spin`, recorded with the address |
| Text size, at rest | `.text` section size from the ELF, which needs a section-header accessor in `core/symbols` (the parser reads `.symtab` today) |
| Tolerance | 2 % for `.text` against `TextSize`; both numbers appear in the gate document either way |
| Hot-set footprint | sum of the instrumented functions' symbol sizes from the ELF symtab |
| Cache verdict | the hot set's summed bytes compared with the documented 16 KB ([`../project-overview.md`](../project-overview.md)); the module's whole text also compared, because 115 KB of text does not fit and that is the interesting fact |
| Symbolization check | `trace-analyzer resolve <elf> --base <hex> <addr>...`, resolving against a base captured from the console and printing `unknown` for misses |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S8-01 | Caller/callee edges | psp | M | S7-05 | Ready | Counters contain `outer_loop>mid_loop` and `mid_loop>inner_loop`; all three functions and both edges report exactly `rounds` in three runs; `hot_loop` is still rank 1 |
| S8-02 | Code size and I-cache footprint | psp+host | M | S8-01 | Ready | `ElfSymbols` exposes `.text` size; `.text` and `modinfo` `TextSize` agree within 2 %; hot set is the sum of the instrumented functions' symbol sizes (96 bytes today, before the chain), compared with the documented 16 KB; module text 115 084 bytes also compared; both verdicts stated with the numbers |
| S8-03 | Phase 2 gate evidence | all | S | S8-02 | Ready | `trace-analyzer resolve` exists and is tested; one document carries the six gate items below, each linked to its measurement file |
| S8-04 | Groom Phase 3 | psp | S | S8-03 | Ready | `sprint-09-*.md` exists, is Ready, and names GE draw calls, list inspection and the frame timeline |

## Gate items

The Phase 2 gate closes on exactly these six, each already measured or measured
in this sprint:

1. SDK counters reproduce a known draw/vertex picture (Sprint 6).
2. Cost-ranked hotpaths are stable across runs (Sprint 7).
3. Overhead is stated with its spread and its context (Sprint 6, Sprint 7).
4. Symbols resolve against a module base, with `unknown` explicit — from the
   real module range and the ELF, because sampling is deferred and there are no
   real user-space sample addresses to resolve.
5. The profiler block verdict is recorded (ADR-0018).
6. The sampling deferral and its four-source evidence are recorded (ADR-0019).

## Out of scope

- PC sampling. It is deferred and would need a new mechanism, not a new sprint.
- The Studio UI. It starts in Phase 6.
- Memory, VFPU, Media Engine and cache counters. They belong to Phase 4.
- An actual I-cache miss count. No PSP counter for it is available; the gate
  reports footprint against capacity and says so.

## Measurement plan

| Question | How |
|---|---|
| Do edge counts match the chain? | Compare each row with `rounds`; three runs |
| Do the two text sizes agree? | `modinfo @Spin` TextSize versus ELF `.text`; report both and the delta |
| Does the hot set fit the I-cache? | Sum instrumented symbol sizes; compare with 16 KB |
| Does the module fit? | Segment size from `modinfo`; compare with 16 KB |
| Does resolution name a function and refuse a non-function? | `resolve` inside `hot_loop`, on its last byte, and on an offset that falls in a gap between two sized symbols |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| Edge counters multiply the per-call cost | Overhead grows faster than the function count | Count only the three-chain edges; report cost beside Sprint 7's | Open |
| Text size in memory includes padding and stubs | A 2 % tolerance could fail for a real reason | Report both numbers and the delta; if they differ, name the cause instead of widening the tolerance quietly | Open |
| 16 KB is a documented figure, not a measured one | Verdict rests on a spec number | Say "documented 16 KB" and keep the byte counts beside it | Known |
| Phase 2 gate drifts into Phase 3 evidence | Gate never closes | Gate document lists only the six items above | Known |
| Counters distort the ranking they produce | Wrong hotpath | Plain control arm and median of three runs, as in S7-04 | Known |

## Verification

- `scripts/spin-counts.sh` extended to fetch `modinfo @Spin` and keep it beside
  each run's `result.txt`.
- `scripts/ci-local.sh` passes; new `core/symbols` section accessor and `resolve`
  have doctest cases.
- `mkdocs build --strict` passes.

## Definition of Done

- [ ] Counters and edge counts measured on lane B, three runs, medians and spreads.
- [ ] Text sizes from both sources recorded, with the delta.
- [ ] Gate document under `docs/measurements/` with provenance and six links.
- [ ] `scripts/ci-local.sh` passes; docs build strict.
- [ ] Sprint 8 retro notes written.
- [ ] Sprint 9 file ready.

## Links

- Phase: [`phase-2.md`](phase-2.md)
- Previous sprint: [`sprint-07-sampling-hotpaths.md`](sprint-07-sampling-hotpaths.md)
- Next phase: [`phase-3.md`](phase-3.md)
- Decisions: [`../decisions/README.md`](../decisions/README.md)
