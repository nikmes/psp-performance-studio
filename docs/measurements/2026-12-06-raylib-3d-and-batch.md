# 2026-12-06 — 3D showcase and the 2D batcher

> **Status:** Measured · **Sprint:** 32b (S32b-02, S32b-03)
> **Device:** Street (lane B) and PSP-1000 (lane A) · **Library:** raylib-psp `57192548`

## 3D showcase

Local copy at `target/psp/bench/raylib-3d`, natural build (no double/malloc
wraps). 600 frames, VSync on; sampler at 1 kHz for 5 s.

| Symbol | Street | PSP-1000 |
|---|---|---|
| `rlpspMergeFlush` | 36.4 % | 36.0 % |
| `pspGeClassifyMesh` | 11.9 % | 12.5 % |
| `MatrixMultiply` | 8.3 % | 8.4 % |
| `pspMergeEligible` | 6.4 % | 6.5 % |
| trig (`cosf`/`rem_pio2f`/`sinf`) | ~13 % | ~13 % |
| `mat4Mul` | 3.8 % | 3.9 % |
| `memcmp` | 3.6 % | 2.7 % |

`__muldf3` / `__unpack_d` are **not in the top ten**. The double hypothesis is
not supported: the CPU is dominated by the merge/classify path, which is
library code. No change was made (out of scope; a merge optimisation would be
a library branch, not a showcase change).

## B05 and the 2D batcher

- raylib B05: 1 GE draw / 128 vertices per frame (native 128 / 384), frame
  16 006 µs, `counts=partial`, `count_source=gu_submission`.
- 2D showcase `PSP_2D_BATCH=0|1`, 600 frames, Street:

| Arm | avg ms | work ms | swap ms | fps | arrays | arrayVerts |
|---|---|---|---|---|---|---|
| batch=0 | 21.766 | 12.602 | 9.164 | 45.9 | 3600 | 2 187 852 |
| batch=1 | 19.710 | **6.808** | 12.902 | 50.7 | 3000 | **137 006** |

The batched path halves work and cuts submitted vertices by 16×; the frame is
still presentation-bound, so the frame gain is small. **Keep the batched path**;
no library change.

## Verdict

- S32b-02: closed with numbers; no justified change.
- S32b-03: B05 measured; batched path confirmed as the right default.
- No accepted optimisation in this sprint beyond the already-shipped upstream work.

## Provenance

Device runs on 2026-12-06; sampler and counters as in the other Sprint 32
measurements. The 3D run on the PSP-1000 was sampled while the app ran; its
`STAT` line was not captured in that session, so the earlier 33.417 ms frame
number stands.
