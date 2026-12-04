# Sprint 12 — Memory map, pools and fragmentation

> **Status:** Ready · **Phase:** 4 · **Dates:** after Sprint 11
> **Previous:** [Sprint 11 — Timeline and gate](sprint-11-timeline-and-gate.md) · **Next:** Sprint 13 — VFPU, Media Engine, cache and gate

## Goal

Say what memory exists, what the application is using, and whether what is left
is fragmented — with a number for each, or an explicit "not exposed".

## Readiness

- `target/psp/memprobe/` already measures what a PSPLink-loaded module can
  allocate: **768 KiB free in partition 1, largest block 512 KiB**.
- The telemetry agent reports free memory per partition every tick.
- The GE exposes a 2 MB eDRAM pool through `sceGeEdramGetSize`. The project
  documents a second, Media Engine pool; that is **unverified here**, and this
  sprint reports only what an API returns.
- The link-time `--wrap` mechanism is proven (GU counters, exact counts at
  +7.6 %), so an allocator wrapper is the same technique.

## How it will work

| Concern | Decision |
|---|---|
| Heap inventory | `sceKernelTotalFreeMemSize()` and `sceKernelMaxFreeMemSize()` take no partition argument: they report the calling module's heap context. The report names it `context=module` and never claims a per-partition breakdown |
| Module | a new `target/psp/memmap/`, linked with `-lpspge`, writing `host0:/memmap/memory.txt` and leaving `memprobe`'s own file untouched |
| Block ladder | allocate in powers of two from 4 KiB up, free immediately, record the largest success — the same method as the existing probe |
| GE eDRAM | size and base from `sceGeEdramGetSize` / `sceGeEdramGetAddr` (`libpspge`); reported as **GE eDRAM**, never as "VRAM" |
| Media Engine memory | no API exposes it; reported as `not exposed`. Whether the ME owns a private eDRAM pool is **unverified in this repository**, so the report does not assert two pools or print a second one |
| Fragmentation | `largest_free_block / total_free` per partition, with both numbers beside it so the ratio cannot be quoted alone |
| Allocator counters | `--wrap` on `malloc`, `calloc`, `realloc`, `free`: calls, bytes, live bytes, peak live bytes, and a size histogram in power-of-two buckets |
| Counter limits | only allocations that go through the linker-visible symbols are counted; SDK-internal allocations are outside and the report says so |
| Device file | `host0:/memprobe/allocations.txt`: one `bucket calls bytes_peak` line per size class, plus totals and the live/peak pair |
| Host summariser | `trace-analyzer memory <file>` prints partitions, ladder, eDRAM facts, fragmentation ratio, allocation totals and an explicit `unknown` count for malformed lines |
| Model difference | every number is labelled with the console it came from; the 32 MB PSP-1000 will be reported separately if measured, never averaged |

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S12-01 | Heap and pool inventory | psp | M | S11-04 | Ready | `memory.txt` reports free, largest block and the allocation ladder with `largest_ok ≤ max_block_before`, `free_after` within 4 KiB of `free_before`, and the same `largest_ok` in a second run after reset; GE eDRAM size/base are printed; ME memory prints `not exposed`; the 768 KiB / 512 KiB Sprint 1 figure is quoted as that session's context, not asserted as today's |
| S12-02 | Allocator counters | psp | M | S12-01 | Ready | A known pattern (1 000 × 64 B, free half) reports exactly 1 000 calls, 64 000 B allocated, 32 000 B live, 64 000 B peak; a plain build reports no counters |
| S12-03 | Host summariser | host | M | S12-02 | Ready | `trace-analyzer memory` prints partitions, fractional ratio with both inputs, allocation totals, and counts malformed lines explicitly; a missing file is an error, not an empty report |
| S12-04 | Groom Sprint 13 | psp | S | S12-03 | Ready | Sprint 13 Ready: VFPU benchmark, ME availability, cache verdict, Phase 4 gate |

## Out of scope

- Media Engine eDRAM usage. No host API; reported as not exposed.
- Cache miss counting. It stays "unavailable" unless a validated method appears.
- Leak detection across sessions. It needs a long run and a defined baseline.
- VRAM residency decisions. Those belong to the graphics lab in Phase 5.

## Measurement plan

| Question | How |
|---|---|
| Is the inventory internally consistent? | `largest_ok ≤ max_block_before`; no leak across the ladder (`free_after ≈ free_before`); a second run after reset reports the same `largest_ok` |
| Are allocator counts exact? | Known allocation pattern, compare counts and peak |
| Is fragmentation a real number? | Report largest and total beside the ratio; a ratio without them is not accepted |
| What does the wrapper cost? | Plain vs instrumented allocation loop, three runs |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| `--wrap` misses SDK-internal allocations | Counts understate real usage | Report "linker-visible allocations" and say what is outside | Known |
| The free-memory calls take no partition | A "per-partition map" would be invented | Name the context `module`, quote the historical figure with its session, never present it as a map of all partitions | Resolved |
| Partition 1 is PSPLink's home | Free-memory numbers depend on the toolchain session | Record the loaded module list with the inventory | Known |
| Whether the ME owns a private eDRAM pool is unverified | The report could invent a second 2 MB pool | Print `not exposed` for ME memory; assert nothing about a pool | Resolved |
| 32 vs 64 MB models | A ratio from one console quoted for both | Label every row with the model; no averaging | Known |
| GE and ME eDRAM are distinct | "VRAM used" would be a lie | Two names, two rows, one of them `not exposed` | Known |
| Wrapping realloc/calloc incorrectly | Double counting or leaked accounting | Tests with a known pattern covering all four symbols | Open |

## Definition of Done

- [ ] Inventory and allocator counters measured on lane B, three runs.
- [ ] Host summariser tested, including malformed input.
- [ ] Measurement file under `docs/measurements/` with provenance.
- [ ] Sprint 13 ready.
- [ ] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-4.md`](phase-4.md)
- Previous sprint: [`sprint-11-timeline-and-gate.md`](sprint-11-timeline-and-gate.md)
- Hardware: [`../hardware.md`](../hardware.md)
