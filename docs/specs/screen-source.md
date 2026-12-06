# Recorded screen source

> **Status:** Adopted · **Version 1** · **Header:** `core/include/pspstudio/ui/screen_source.hpp`

The Remote Screen pane is fed by a recorded sequence, not by live RemoteJoy.
The live USB frame protocol has no host reader in this repository; a recording
is the honest source until one exists.

## Directory layout

```text
<script-dir>/
├── meta.txt
├── frame-0000.raw
├── frame-0001.raw
└── ...
```

`meta.txt` is `key=value`, one per line. `#` starts a comment, blank lines are
ignored, and unknown keys are ignored for forward compatibility. All four keys
are required:

| Key | Type | Rule |
|---|---|---|
| `width` | integer | positive |
| `height` | integer | positive |
| `fps` | number | positive |
| `frames` | integer | positive, number of `frame-NNNN.raw` files |

A line without `=`, a non-numeric value, or a missing key is an error; the
source never fills a missing field with a default. A malformed recording must
not look like a valid one.

## Frame format

- File name: `frame-` plus the index zero-padded to four digits, `.raw`.
- Content: `width * height` pixels, 16-bit RGB565, little-endian, no header.
- Any file whose size is not exactly `width * height * 2` bytes is rejected
  with the expected and actual sizes in the error. A short read is not treated
  as a black frame.

## Consumer behaviour

- The Qt reference front end builds the page only when `--screen <dir>` is
  given; otherwise the destination is disabled and the page renders
  `unavailable` with the reason.
- The pane always displays `source=recorded`, the geometry and fps, and
  `frame n/N`. It never claims to be live.
- Frames are decoded through the core; the front end only converts the buffer
  to `QImage::Format_RGB16`.

## Boundary

Writing frames, decoding a USB stream, scaling and timed playback are out of
scope. Live RemoteJoy streaming stays blocked until a host protocol reader
exists; see the Phase 7 gate.
