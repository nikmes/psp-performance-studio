# 2026-11-29 — Interrupt context: no user PC is reachable, and the workload never ran

> **Status:** Measured (negative result, corrected evidence) · **Sprint:** 7 · **Phase:** 2
> **Related:** [ADR-0019](../decisions/0019-sampling-deferred.md), [ADR-0018](../decisions/0018-sampling-requires-kernel.md), [`../sprints/sprint-07-sampling-hotpaths.md`](../sprints/sprint-07-sampling-hotpaths.md), [`2026-11-29-sampling-mechanism.md`](2026-11-29-sampling-mechanism.md)

## Environment

| Field | Value |
|---|---|
| Lane B | PSP Street, port 10000, `/home/psp/psp-lanes/street`, `pspdev-street` |
| Device | PSP Street (64 MB), CFW ARK-5 |
| Probe | `target/psp/intprobe/` — kernel module, sources `systimer`, `vblank`, `preempt`, `stack` |
| Workload | `target/psp/spin/`, user thread `spin-main`, `hot_loop` |
| Method | four sampling mechanisms, each with `diag.txt`; `thlist`/`thctx` cross-checks |
| Provenance | **Measured** |

## Correction: the earlier workload never executed

Sprint 7's first attempt sampled "beside `spin`" and concluded that every sample
was kernel. That conclusion was drawn against an **idle console**:

- `modlist` showed `Spin` loaded, attribute `0000`;
- `thlist` showed no thread for it — only PSPLINK's `user_main`;
- no `result.txt` was produced.

A PRX loaded with `pspsh -e` runs `main` inside the loader's thread, so a
20-second loop in `main` never became a thread of its own. The fix is
`target/psp/spin/main.c`: `main` creates `spin-main` with
`PSP_THREAD_ATTR_USER`, writes `uid.txt`, and returns.

Verified after the fix: `thlist` lists `spin-main` (UID `0x04392133`),
`started.txt` appears immediately, and `result.txt` reports `rounds=8240` in
5 s.

**The sampler was then rerun against the verified workload:**

| Run | Samples | User | Kernel | Dropped |
|---|---|---|---|---|
| Alarm 1 kHz, `spin` running | 3 916 | 0 | **3 916** | 0 |

So the original structural conclusion survives the correction: the alarm sees
no user PC. What changes is that it is now supported by valid evidence.

## Three sources, one answer

| Source | Fires at | EPC | SR | Verdict |
|---|---|---|---|---|
| `sceKernelSetAlarm` 1 kHz | 1 kHz | kernel | — | kernel callback |
| `sceSTimerAlloc` + `sceSTimerSetHandler` | 15 Hz at `cycle=3 000 000` | `0x8802e870` | `0x00088601` | thread dispatch |
| `sceKernelRegisterSubIntrHandler(PSP_VBLANK_INT, 0, …)` | 60 Hz (181/3.007 s) | `0x8802e870` | `0x00088601` | thread dispatch |

`SR=0x00088601` has `IE=1` and `EXL=0`: an interrupt service routine would show
the opposite. The EPC is *frozen* at one kernel address across 181 samples,
which is what a value written by the last exception (a `syscall`) looks like,
not what an interrupted user thread looks like.

The system timer itself is usable: `sceSTimerAlloc` returns an owned timer
(opaque id, not a channel index), and `cycle=3 000 000` measures 15 Hz, i.e.
about **45 MHz** per cycle unit — consistent with the header's note that
`4 194 303 ≈ 0.1 s`. Only the *context* is wrong.

## Fourth attempt: preemption plus the debug status

`sceKernelReferThreadDebugStatus` returns `SceKernelThreadKInfo` with a
`thContext` pointer. Sampling the target at ~832 Hz returned:

```
d0 epc=0x7f800001 sr=0x7f800001 count=0x00000000 mode=1
```

`0x7F800001` is a sentinel, not an address. `thContext->kstack` and
`kstackSize` read zero, so the kernel stack cannot be scanned either. PSPLink's
own `thctx` prints the same pair:

```
Context EPC 0x7F800001, Real EPC 0x00000000
```

A running thread has no saved context to read; the registers are on the CPU
until the thread is switched out, and the kernel does not publish them.

**Trap recorded:** `0x7F800001` is below `0x88000000`, so address-range mode
tagging labelled all 2 927 sentinel samples as *user*. Any sampler must reject
`0` and sentinel values before classifying.

## Conclusion

On ARK-5, through PSPSDK, no handler runs in the exception path and no API
exposes a running thread's PC. PC sampling as ADR-0010 described it is not
implementable; instrumentation is.

## Artifacts

`/home/psp/evidence/intprobe/2026-11-29/`: `slow/`, `slow-spin/`,
`vblank-spin/`, `vblank-spin2/`, `preempt1/`, `stack1/`,
`sampler-vs-spin/` — each with `diag.txt`, `samples.bin` where produced, and
the probe binary.

## Provenance

**Measured.** The workload defect is measured by `thlist` and `result.txt`; the
context verdict is derived from SR/EPC across 181 VBlank samples, 48 systimer
samples, 2 927 debug-status reads and PSPLink's `thctx`.
