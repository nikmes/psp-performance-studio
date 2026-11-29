# PSP Target Backend

Device-specific code for the PSP belongs here:

- the PSPProfiler target agent;
- PSPLink Next / USBHostFS extensions;
- PSP-specific collection, transport and capability handling.

Nothing in this directory belongs in `core/`. The core must stay device-agnostic so a second target can reuse it.

## Modules in this tree

| Directory | Kind | Purpose |
|---|---|---|
| `telemetry/` | user | The measurement agent: system health to `host0:/telemetry/` |
| `usbmark/` | user | USB throughput and latency point measurement |
| `channelprobe/` | user | File-channel behaviour under flow control |
| `gu-scene/` | user | GU workload; plain and `--wrap` instrumented builds |
| `memprobe/` | user | Allocation-block and free-memory probe |
| `profprobe/` | user | User-privilege read of the reported profiler block |
| `kernelprobe/` | kernel | Kernel load proof and the profiler block at kernel privilege |
| `sampler/` | kernel | `sceKernelSetAlarm` sampler; superseded, kept as evidence |
| `intprobe/` | kernel | Interrupt-context probe: systimer, VBlank, preempt, stack dump |
| `spin/` | user | Known-answer workload; `spin-main` thread, `hot_loop` |
| `raylib-smoke/` | user | raylib-psp link and boot check |

Two habits that cost time when forgotten:

- A PRX loaded with `pspsh -e` runs `main` inside the loader's thread. Long work
  must create its own thread, or the module loads and never runs (`spin`).
- Reset the console before every device run. A leaked module occupies
  partition 1 and the next load fails with `0x800200D9`, which looks like a
  size problem.
