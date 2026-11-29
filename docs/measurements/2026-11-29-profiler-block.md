# 2026-11-29 — Profiler block and kernel privilege

> **Status:** Measured · **Sprint:** 6 · **Phase:** 2
> **Related:** [ADR-0010](../decisions/0010-cpu-profiling-method.md), [ADR-0018](../decisions/0018-sampling-requires-kernel.md), [`../sprints/sprint-06-profiler-block.md`](../sprints/sprint-06-profiler-block.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, port 10000, `/home/psp/psp-lanes/street`, `pspdev-street` |
| Probes | `target/psp/profprobe/` (user), `target/psp/kernelprobe/` (kernel) |
| Firmware | 6.60 `0x06060010`, ARK-5 |
| Provenance | **Measured** |

## 1. `0xBC400000` at user privilege: unreadable

`profprobe` wrote a start marker, then read the first word:

```
Exception - Address load/inst fetch
EPC       - 0x0880447C
BadVAddr  - 0xBC400000
```

The module died on the read, leaving `started.txt` and a header but no value.
ADR-0010's assumption that the block is optional is confirmed the hard way: a
user-mode agent cannot even look at it.

## 2. The same block at kernel privilege: readable, and dead

`kernelprobe` is a real kernel module (`USE_KERNEL_LIBS`, `module_start`). Two
builds were used: the marker-only one (2 122 bytes) to prove loading, then the
block-reading one (2 994 bytes) for the measurement below. Both loaded on ARK-5
and wrote their files, which settles a second question: the privilege is
available on this console.

Sixteen words were read twice, 200 ms apart:

```
block 0xBC400000, 16 words, 200 ms apart
+0x00=0x00000000 -> 00000000
+0x01=0x00000000 -> 00000000
...
+0x0F=0x00000000 -> 00000000
```

Every word zero, both times. A working counter block would change between
samples. **Verdict: the reported profiler block is not a usable source on this
hardware.** No metric may depend on it, and none does.

## 3. Kernel privilege is available

| Check | Result |
|---|---|
| Kernel PRX loads via PSPLink | **Yes** — UID assigned, `module_start` ran |
| Kernel module can do file I/O | **Yes** — wrote `ok.txt` and `block.txt` |
| Size | 2 122 bytes (marker build), 2 994 bytes (block build) |
| Privilege required for the read | **Kernel**; user mode faults |

## Interpretation

- Sampling cannot be user-mode: capturing a PC needs an exception handler or a
  timer interrupt, both privileged, and the block that might have substituted
  for it is dead.
- The kernel path is open, proven by a 2 KiB module rather than assumed.
- This is exactly the evidence ADR-0008 requires before adding kernel
  privilege; it is recorded in ADR-0018.

### What this does not support

- That a *sampler* works; only that a kernel module loads and runs. Timer
  setup, EPC capture and skid are Sprint 7.
- That the block is dead on other firmware or models; one console, one CFW.
- Reading the block on PSP-1000 (lane A).

## Raw artifacts

`/home/psp/evidence/profiler-block/2026-11-29/`: both probes, `started.txt`,
`block.txt`, and the shell logs showing the fault.

## Provenance

**Measured.** The "dead block" verdict is **Derived** from sixteen stable zero
reads and is stated as such.
