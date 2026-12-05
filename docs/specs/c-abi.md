# C ABI policy

> **Status:** Living · **ABI version:** 1 · **Header:** [`core/include/pspstudio/capi/pspstudio.h`](../../core/include/pspstudio/capi/pspstudio.h)

The C boundary exists so a front end that is not C++ — the Win32 shell, a Swift
or C consumer, a test harness — can read the same values as the CLI without
linking C++ types. It is a vertical slice: frames, counts, memory, benchmarks and
the live session.

## Rules

1. **Every struct starts with `uint32_t size, version`.** The caller sets
   `size = sizeof(struct)` and `version = PSPSTUDIO_CAPI_VERSION` before a call.
   The library writes only inside `size`; a smaller struct returns
   `PSP_ERR_CAPACITY`, a different version returns the same code with a message.
2. **Structs are append-only.** Fields are never removed or reordered. A field
   may be added at the end with a version bump; readers of the previous version
   simply see a larger `size`.
3. **No C++ types cross the boundary.** No classes, references, `std::string`,
   templates or exceptions. Handles are opaque pointers created and freed by the
   API.
4. **No callbacks and no threads are promised.** Poll-based only, matching the
   transport. Handles are not thread-safe.
5. **Errors are codes plus a message buffer.** Every entry point that can fail
   takes `char *err, uint32_t err_size` and writes a NUL-terminated message,
   truncating rather than overrunning.
6. **Ownership is explicit.** Each `*_open`/`*_create` has a `*_free`. The caller
   frees exactly once; no pointer returned by the API points into core memory.
7. **Capacity is reported, never hidden.** Array reads return `total`, `written`
   and, where names are copied, a truncation count.
8. **Symbols are prefixed `psp_`** and versioned by the header macro. A breaking
   change increments `PSPSTUDIO_CAPI_VERSION` and the header documents it; old
   functions are not repurposed.
9. **Windows export macro.** `PSPSTUDIO_API` is empty on ELF and expands to
   `__declspec(dllexport/dllimport)` under `_WIN32` with/without
   `PSPSTUDIO_CAPI_BUILD`. It has not been compiled with MSVC yet; Sprint 25
   verifies it on a Windows machine.

## What the header deliberately does not expose

- Telemetry protocol encoding, transport internals or the recorder writer.
- The presentation model's C++ types; a front end reads values, not objects.
- Statistics: the C API returns values the core computed, exactly like the UI.

## Verification

- `tests/capi_consumer.c` is compiled as **C11**, links the C++ implementation
  through the C ABI, and asserts the fixture values, truncation behaviour, error
  paths and the live state machine. It is a CTest, so it runs in
  `scripts/ci-local.sh` for debug and release.
- `cmake --install --prefix` ships `pspstudio.h`, `libpspstudio_capi.a` and, when
  Qt is present, the reference front end.
