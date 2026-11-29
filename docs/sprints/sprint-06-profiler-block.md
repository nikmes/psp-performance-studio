# Sprint 6 — Profiler block and instrumentation foundation

> **Status:** Ready · **Phase:** 2 · **Dates:** TBD (one week)
> **Previous:** [Sprint 5 — Replay, real workload, gate](sprint-05-replay-and-gate.md) · **Next:** Sprint 7 — Sampling and hotpaths

## Goal

Settle whether Allegrex time can be sampled at all on these consoles, and put the instrumentation that does not depend on the answer behind a compile flag.

## Why this comes first

Phase 2's exit criteria are hotpath rankings, GE counters and symbolization. Two
depend on one unknown the Phase 1 gate deferred: **can we capture a PC at all?**
A user-mode module cannot install the exception handler a timer-based sampler
needs, so the answer decides whether Phase 2 needs a kernel PRX — which
[ADR-0008](../decisions/0008-target-agent-privilege.md) permits only on
evidence.

The reported profiler block at `0xBC400000` may make sampling unnecessary, or may
be unreadable. Nobody has looked.

## Where the data comes from

Two different collectors, and conflating them is how profiling tools lie:

| Data | Collector | Where it runs |
|---|---|---|
| PC samples (Sprint 7) | sampler | beside the application, in whatever privilege S6-02 establishes |
| GU counters (draws, vertices, commands) | link-time wrappers | **inside the application**, because the counters must see the application's own calls |
| Symbols | host | `core/symbols`, no device involvement |

So S6-03 produces an instrumented **application**, not an instrumented agent.

## Readiness

- Agent, recorder, live capture, 30-minute capture reconciled.
- Lane B discipline proven; a faulted module poisons the next load, so harnesses reset first.
- Workloads that fit the 298 KiB block: `ge_probe` (210 K), `gu_window` (174 K).
- ADR-0010 already chooses PC sampling as the default and treats the profiler block as optional.

## Decisions this sprint must make

| Decision | Options | Recommendation | Needed by |
|---|---|---|---|
| Sampling implementation | User-mode sampler; kernel PRX; no sampling | From S6-01 evidence. If the profiler block is readable, prefer it | S6-02 |
| Kernel privilege | Stay user-mode; introduce a kernel PRX | Only with evidence, plus proof it loads on ARK-5. [ADR-0008](../decisions/0008-target-agent-privilege.md) amendment if used | S6-02 |
| Instrumentation mechanism | Patch `libpspgu`; link-time `--wrap`; source edit of an app | **Link-time `--wrap`** in our own scene: no SDK modification, no third-party tree touched, flag-on/flag-off from the same source | S6-03 |
| Instrumented application | Rebuild `gu_window`; build our own scene | **Our own scene** under `target/psp/gu-scene/`; `gu_window` belongs to another project | S6-03 |
| Symbolization input | ELF `.symtab`; ELF + DWARF | **`.symtab`/`.strtab` only**; DWARF only if line-level attribution is needed later | S6-04 |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S6-01 | Probe the reported profiler block | psp | S | — | Done | User read **faults** (`BadVAddr 0xBC400000`); at kernel privilege sixteen words read **zero twice**, 200 ms apart. Verdict: readable at kernel, dead as a counter source. Evidence: [`../measurements/2026-11-29-profiler-block.md`](../measurements/2026-11-29-profiler-block.md) |
| S6-02 | Decide the sampling implementation | psp | M | S6-01 | Done | [ADR-0018](../decisions/0018-sampling-requires-kernel.md) accepted: sampling is a kernel module, opt-in, beside the application. A 2 122-byte kernel module loaded and ran on ARK-5, so the privilege is proven, not assumed |
| S6-03 | GU counters with link-time wrapping | psp | L | — | Ready | `target/psp/gu-scene/` draws a fixed scene; with `INSTRUMENT=1` it links `--wrap` for `sceGuDrawArray`, `sceGuDrawArrayN`, `sceGuTexImage`, `sceGuSendCommandList` and reports draws, vertices, texture switches and command lists at exit; with `INSTRUMENT=0` it draws identically and reports nothing |
| S6-04 | Symbolization skeleton | psp | M | — | Ready | `core/symbols` parses ELF32 `.symtab`/`.strtab`; `resolve(module_base, address)` returns a function name or an explicit `unknown` bucket; a host test resolves a known symbol from a fixture ELF and rejects a malformed one |
| S6-05 | Measure instrumentation overhead | psp | M | S6-03 | Ready | The same scene, flag on and off, 3 runs each; median and spread reported; cost as a percentage, or the mode labelled high-cost if the spread makes it unusable |
| S6-06 | Groom Sprint 7 | psp | S | S6-05 | Ready | Sprint 7 Ready: sampling and hotpaths, method chosen, with the evidence it must produce and the privilege it needs |

## Implementation order

1. **S6-01 first.** Minutes of console time, and it decides two later tasks.
2. **S6-02** while the evidence is fresh; if it needs a kernel PRX load test, that is the same session.
3. **S6-04 runs in parallel** — pure host code, no device.
4. **S6-03**, then **S6-05** on its build.
5. **S6-06** closes.

## Measurement plan

| Question | How |
|---|---|
| Is the profiler block readable? | One 32-bit read at user privilege; value or exception captured |
| Can a kernel PRX load? | Only if S6-02 chooses kernel: minimal PRX, load, report UID or error |
| What does instrumentation cost? | Same scene, flag on/off, 3 runs each, median and spread |
| Do symbols resolve? | Known address → name; unknown address → `unknown` |

## Risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| The profiler read kills the module | Next load fails with `0x800200D9` and looks like a size problem | Reset after the probe; the harness does it first | Known |
| `--wrap` misses calls made inside `libpspgu` | Counters undercount | Wrap the public entry points only and say so; internal calls are out of scope | Open |
| The scene is unrepresentative | Overhead number does not generalise | Report the scene's draw count and state the limitation | Open |
| Kernel PRX cannot load on ARK-5 | Sampling unavailable | Prove it in S6-02 before accepting the ADR | Open |
| Symbol/build mismatch | Wrong function names | Record build hash with symbols; `unknown` bucket rather than a guess | Open |
| Instrumentation distorts timing | A cost that hides itself | S6-05 quantifies it; high-cost mode labelled, not hidden | Open |

## Definition of Done

- [x] Profiler-block verdict recorded: user fault, kernel zeros.
- [x] Sampling ADR accepted ([0018](../decisions/0018-sampling-requires-kernel.md)); kernel load proven.
- [ ] Our own GU scene instruments with a flag and draws identically without it.
- [ ] `core/symbols` resolves a known address and buckets an unknown one.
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
