# Packaging

> **Status:** Adopted · **Version 0.1.0** · **Script:** `scripts/package.sh`

The release archive is a CPack TGZ built from the host release tree. It ships
the C ABI headers, both static libraries, the CLI tools and the Qt reference
front end.

## Build and package

```bash
cmake --preset host-release
cmake --build --preset host-release
scripts/package.sh build/host-release
```

`scripts/package.sh` runs `cpack`, then writes
`<archive>.sha256` beside the archive. The file name is
`psp-performance-studio-<version>-<system>-<processor>.tar.gz`.

## Archive contents

Every archive contains, under one top-level directory:

| Path | Content |
|---|---|
| `include/pspstudio/capi/pspstudio.h` | stable C boundary |
| `include/pspstudio/` | the rest of the public headers, including `plugin/plugin.h` |
| `lib/libpspstudio_capi.a` | C ABI implementation |
| `lib/libpspstudio_core.a` | measurement core |
| `bin/psp-studio-ui` | Qt reference front end |
| `bin/psp-studio-cli`, `bin/trace-analyzer`, `bin/usbmark` | headless tools |

The CSV sample plugin is test-only and is not packaged.

## Verify

```bash
tar -tzf build/host-release/psp-performance-studio-*.tar.gz
(cd build/host-release && sha256sum -c psp-performance-studio-*.tar.gz.sha256)
```

`cmake --install build/host-release --prefix <dir>` produces the same layout
without an archive.

## Reproducibility

Archives are **content-reproducible**: the same build tree produces the same
file list and bytes for the installed files. The TGZ itself is not
bit-identical between runs, because CPack records timestamps. The gate records
this limit; treat the checksum as an integrity check, not as proof of a
reproducible build.

## Platform scope

Only the host (Linux, and any platform where the Qt front end builds) is
packaged. The Win32 shell is blocked on a Windows environment; PSP and Vita
cross builds produce target binaries through their own presets and are not part
of this archive.
