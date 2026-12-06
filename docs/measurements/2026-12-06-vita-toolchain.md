# 2026-12-06 — Vita toolchain, deploy and transport spike

> **Status:** Measured · **Sprint:** 33 (S33-01..S33-04) · **Phase:** 9 start
> **Device:** PS Vita, model `0x00010000`, firmware 3.70 · **VitaCompanion 1.11**

## What was proven

A minimal agent was built, installed, launched and read back **entirely over
VitaCompanion**, with no VitaShell interaction:

1. VPK built with VitaSDK (`target/vita/agent`, title `PSPS00001`,
   `check_vpk.py`: 0 errors / 0 warnings).
2. VPK extracted on the host and uploaded to `ux0:/data/pspstudio-agent/`
   over FTP.
3. Installed with the VitaCompanion command channel:
   `promote ux0:data/pspstudio-agent` → `Promoted.`
4. Launched with `launch PSPS00001` → `Launched.`
5. Read back over FTP:
   - `ux0:/data/pspstudio/hello.txt`:
     `hello from psp-performance-studio agent`
   - `ux0:/data/pspstudio/identity.txt`:
     ```
     model=0x00010000
     version_rc=0x00000000
     version=3.70
     sdk_version=0x03700000
     ```

The first `promote` attempt (path inside `ux0:/app`) failed with
`0x80AF5022`; VitaCompanion expects an **extracted directory** elsewhere, not a
VPK and not an `app` path. `ux0:/data/<name>` works.

## Transport table

| Candidate | Result | Notes |
|---|---|---|
| **FTP (VitaCompanion, port 1337)** | **chosen** | 1 MiB up 1.47–1.55 MB/s, down 0.71–1.18 MB/s; listing latency median 135 ms (105–187 ms); 3 runs each way |
| TCP data path (`SceNet`) | not implemented in this spike | the VitaCompanion control channel (1338) is TCP, but it is a command channel, not a frame stream; defer to Sprint 35 if FTP latency is insufficient |
| USB UDCD | unavailable | VitaCompanion exposes `UDCD UVC`; it is not a mass-storage device, so no file/data path for this purpose |

The FTP file channel matches the core's existing directory-watching
`LiveSession` shape; Sprint 34 can poll `ux0:/data/pspstudio/**` through it.

## Privilege

The agent is a **userland** app. It writes `ux0:/data/pspstudio/`,
is installed/launched via VitaCompanion, and needs no taiHEN/kernel plugin.
Kernel-level capability (system-wide hooks, raw memory, hardware counters) is
not required for the Phase 9 measurement path and is deferred; see
[ADR-0021](../decisions/0021-vita-transport-and-privilege.md).

## Commands

```bash
# build + package
export VITASDK=/home/psp/toolchains/vitasdk
cmake -S target/vita/agent -B build/vita-agent
cmake --build build/vita-agent -j8

# deploy (VitaCompanion)
unzip -q build/vita-agent/pspstudio_agent.vpk -d /tmp/vpk-extract
# upload each file to ux0:/data/pspstudio-agent/ over FTP
printf 'promote ux0:data/pspstudio-agent\n' | nc 192.168.0.109 1338
printf 'launch PSPS00001\n' | nc 192.168.0.109 1338

# read back
curl ftp://192.168.0.109:1337/ux0:/data/pspstudio/hello.txt
```

## Provenance

Device runs on 2026-12-06; identity read from the device, not assumed. The FTP
numbers are three runs each way; the latency is 20 listings. No emulator is
involved.
