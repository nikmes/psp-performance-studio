# Sprint 12 — Memory map, pools and fragmentation

> **Status:** Done · **Phase:** 4 · **Dates:** 2026-12-04
> **Previous:** [Sprint 11 — Timeline and gate](sprint-11-timeline-and-gate.md) · **Next:** Sprint 13 — VFPU, Media Engine, cache and gate

## Goal

Say what memory exists, what the application is using, and whether what is left
is fragmented — with a number for each, or an explicit "not exposed".

## Readiness

- `target/psp/memprobe/` measures what a PSPLink-loaded module can allocate:
  **768 KiB free, largest block 512 KiB in its own module context**.
- The GE exposes a 2 MB eDRAM pool through `sceGeEdramGetSize` (`libpspge.a`
  exports it and `sceGeEdramGetAddr`).
- The project documents a second, Media Engine eDRAM pool; that is
  **unverified here**. The report does not assert it.
- Newlib's `malloc`, `calloc`, `realloc` and `free` are present in `libc.a`, so
  `--wrap` can intercept them at link time.
- `--wrap` is proven on this toolchain (GU counters, exact counts, +7.6 %).

## How it will work

Three pieces, each with one job:

| Piece | Runs | Writes |
|---|---|---|
| `target/psp/memmap/` | PSP, linked with `-lpspge` | `host0:/memmap/memory.txt` |
| `target/psp/allocprobe/` | PSP, `--wrap` allocator symbols, `ALLOC_INSTRUMENT=1` | `host0:/allocprobe/allocations.txt` |
| `trace-analyzer memory` | host | — |

### memmap

| Concern | Decision |
|---|---|
| Heap inventory | `sceKernelTotalFreeMemSize()` and `sceKernelMaxFreeMemSize()` take no partition argument; they report the calling module's context. The file names it `context=module` and claims no per-partition map |
| Block ladder | `sceKernelAllocPartitionMemory(PSP_MEMORY_PARTITION_USER, …)` at 4 KiB, 8 KiB … up to 2 MiB; allocate and free each; `largest_ok` is the largest success |
| Ladder record | `ladder=4096:ok,8192:ok,…,65536:fail:80020190` — one token per size, so a partial ladder is still readable |
| GE eDRAM | `sceGeEdramGetSize()` and `sceGeEdramGetAddr()`, printed as `edram_ge_size` and `edram_ge_base` |
| Media Engine memory | `edram_me=not_exposed`; nothing else is printed for it |
| Fragmentation | `largest_ok / max_block_before` is **not** printed. The report prints `free_before`, `max_block_before`, `free_after`, `max_block_after`; the host tool derives the ratio and prints both inputs beside it |
| Resident modules | module count from `sceKernelGetModuleIdList`, so a session's context is recorded |
| File shape | `key=value` lines, one per fact, ending with `done=1`; unknown keys are counted by the host tool, not ignored silently |

### allocprobe

| Concern | Decision |
|---|---|
| Pattern | allocate 1 000 blocks of 64 B, then free 500 of them, then write the counters and exit |
| Per-symbol counts | `malloc_calls`, `calloc_calls`, `realloc_calls`, `free_calls` — separate numbers, so "1 000 calls" is never ambiguous |
| Byte accounting | `free` carries no size, so a **static pointer→size table** (8 192 slots, linear probing) records each pointer's requested bytes. No allocation happens inside a wrapper, so there is no recursion |
| Table overflow | every allocation that finds no slot is counted in `table_overflow` and stops byte accounting for that pointer; the report fails its acceptance if the number is non-zero |
| Peak | `live_bytes` after each change, `peak_live_bytes` as the maximum seen |
| Histogram | power-of-two buckets: `bucket_64`, `bucket_128`, … one line each with `calls=` and `live=` |
| No I/O in wrappers | wrappers touch the table and counters only; the file is written once after the pattern |
| Plain build | `ALLOC_INSTRUMENT=0` links no wrapper object and writes no `allocations.txt` |
| What is counted | `malloc`/`calloc`/`realloc`/`free` from this module; libc startup allocates before `main`, so the counters are reset at pattern start and the file says `scope=pattern` |
| Startup allocations | measured 1 002 mallocs and 3 callocs before the reset; they belong to the module's startup, not the pattern, and are excluded deliberately |

### Host tool

`trace-analyzer memory <memory.txt> [--allocations <allocations.txt>]`

- Parses `key=value` lines. Unknown keys and lines that are not `key=value` are
  counted and reported (`unknown=N malformed=M`), never dropped.
- Prints: context, free/max before and after, ladder with `largest_ok`, the
  fragmentation ratio **with both inputs**, GE eDRAM size/base, ME status.
- With `--allocations`: per-symbol counts, requested/live/peak bytes, buckets,
  table overflow, scope.
- A missing primary file is an error; a missing allocations file when the flag
  is given is also an error; omitting the flag prints `allocations=not provided`.

## Committed scope

| ID | Task | Owner | Size | Depends on | State | Acceptance |
|---|---|---|---|---|---|---|
| S12-01 | Heap and pool inventory | psp | M | S11-04 | Ready | `memory.txt` reports free, largest block and the ladder with `largest_ok ≤ max_block_before`, `free_after` within 4 KiB of `free_before`, the same `largest_ok` in a second run after reset, GE eDRAM size/base, and `edram_me=not_exposed`; the 768/512 KiB figure is quoted as that session's context, not asserted as today's |
| S12-02 | Allocator counters | psp | M | S12-01 | Ready | The pattern reports `malloc_calls=1000`, `free_calls=500`, `requested_bytes=64000`, `live_bytes=32000`, `peak_live_bytes=64000`, `table_overflow=0`; the plain build writes no file |
| S12-03 | Host summariser | host | M | S12-02 | **Done** | Prints the ratio with both inputs; counts unknown and malformed lines; `--allocations` adds the allocation section; a missing file is an error; a file without `done=1` is reported as truncated |
| S12-04 | Groom Sprint 13 | psp | S | S12-03 | **Done** | Sprint 13 Ready: VFPU benchmark, ME availability, cache verdict, Phase 4 gate |

## Out of scope

- Media Engine memory usage. No host API; reported as not exposed.
- Cache miss counting. It stays "unavailable" unless a validated method appears.
- Leak detection across sessions. It needs a long run and a defined baseline.
- VRAM residency decisions. They belong to the graphics lab in Phase 5.

## Results

Measured 2026-12-04 — [`../measurements/2026-12-04-memory.md`](../measurements/2026-12-04-memory.md):

| Result | Value |
|---|---|
| Heap | 768 KiB free, 512 KiB largest; ladder reaches 512 KiB and fails at 1 MiB; no leak across the ladder |
| GE eDRAM | 2 097 152 B at `0x04000000`; Media Engine memory `not_exposed` |
| Allocator counters | 1 000 malloc, 500 free, 64 000 requested, 32 000 live, 64 000 peak, overflow 0 — three runs |
| Startup finding | 1 002 malloc / 3 calloc before reset; `scope=pattern` after |
| Plain control | wrote no `allocations.txt`, proven by a run that expected the file |
| Wrapper cost | +128 % on an allocation-only pattern (1 401 → 3 198 µs) |

## Measurement plan

| Question | How |
|---|---|
| Is the inventory internally consistent? | `largest_ok ≤ max_block_before`; no leak across the ladder; same `largest_ok` after reset |
| Are allocator counts exact? | The pattern's arithmetic versus the file, per symbol |
| Is fragmentation a real number? | Ratio printed only beside `largest` and `total`, never alone |
| What does the wrapper cost? | Plain versus instrumented pattern, three runs each |

## Dependencies and risks

| Item | Impact | Mitigation | Status |
|---|---|---|---|
| `free` has no size argument | Byte accounting would be wrong | Static pointer→size table; overflow counted and fails acceptance | Resolved |
| A wrapper allocating or printing | Recursion or a hang inside malloc | Wrappers touch memory and counters only; file written after the pattern | Resolved |
| `--wrap` misses libc-internal allocations | Counts understate real usage | `scope=linker_visible` in the file; the gate says what is outside | Known |
| The free-memory calls take no partition | A per-partition map would be invented | `context=module`; historical figure quoted with its session | Resolved |
| Whether the ME owns a private eDRAM pool is unverified | The report could invent a second pool | `edram_me=not_exposed`; assert nothing about a pool | Resolved |
| 32 vs 64 MB models | One console's ratio quoted for both | Label every run with the model; no averaging | Known |
| Table exhaustion on large patterns | Silent gap in accounting | 8 192 slots, `table_overflow` reported and checked | Open |

## Definition of Done

- [x] Inventory and allocator counters measured on lane B, three runs; inventory twice.
- [x] Host summariser tested, including malformed and truncated input.
- [x] Measurement file under `docs/measurements/` with provenance.
- [x] Sprint 13 ready.
- [x] `scripts/ci-local.sh` passes; docs build strict.

## Links

- Phase: [`phase-4.md`](phase-4.md)
- Previous sprint: [`sprint-11-timeline-and-gate.md`](sprint-11-timeline-and-gate.md)
- Hardware: [`../hardware.md`](../hardware.md)
