# Vita session handshake, 2026-12-06

> **Target:** PS Vita, model `0x00010000`, firmware 3.70, VitaCompanion 1.11 ·
> **Agent:** `PSPS00001`, backend `0x00010000` · **Sprint:** 34 (S34-01)

## Question

Does the Vita agent answer a file-based `HELLO` with a valid `HELLO_ACK` and
`CAPS` that the host can decode, and does it refuse to invent an identity when
the request is missing?

## Method

1. Build the agent with the shared protocol sources:
   `cmake -S target/vita/agent -B build/vita-agent && cmake --build build/vita-agent -j8`.
2. Write a `HELLO` payload (`01 01 00 00 00 00`: version 1.1, nonce 0) and upload
   it to `ux0:/data/pspstudio/session/hello.bin` over FTP (port 1337).
3. Extract the VPK to `ux0:/data/pspstudio-agent/`, `promote`, then `launch PSPS00001`
   on the command channel (port 1338).
4. Read back `hello-ack.bin`, `caps.bin`, `identity.txt` and the directory listing.
5. Negative test: delete `hello.bin`, relaunch, and read `session-error.txt`.

## Result — positive path

```text
-rw-r--r-- 1 vita vita 6  Dec 6 16:09 hello.bin
-rw-r--r-- 1 vita vita 27 Dec 6 16:09 hello-ack.bin
-rw-r--r-- 1 vita vita 24 Dec 6 16:09 caps.bin
-rw-r--r-- 1 vita vita 208 Dec 6 16:09 identity.txt
```

`hello-ack.bin` (27 bytes):

```text
01 01 00 00 00 00  02 00  00 00 01 00  07 00 "PS Vita"  04 00 "3.70"
```

Decoded: version 1.1, nonce 0, `device_type = 2` (Vita), backend `0x00010000`,
model `PS Vita`, firmware `3.70`.

`caps.bin` (24 bytes):

```text
13 00 00 00 00 00 00 00  00 00 00 00  00 10 00 00  00 00 01 00  00 00 00 00
```

Decoded: features `0x13` = streaming telemetry + events + crash flush (kernel
bit clear, per ADR-0021); metric registry 0 (unversioned); control payload 4096;
telemetry payload 65536; ring 0.

`identity.txt`:

```text
device_type=2
model=PS Vita
model_code=0x00010000
firmware=3.70
firmware_rc=0x00000000
backend_version=0x00010000
caps_features=0x0000000000000013
metric_registry_version=0
handshake_version=1.1
host_nonce=0
```

The earlier liveness file `ux0:/data/pspstudio/hello.txt` is still written, so a
deploy check does not depend on the session.

## Result — negative path

With `hello.bin` deleted, the same launch left only `session-error.txt`; the
previous `hello-ack.bin`, `caps.bin` and `identity.txt` were removed.

```text
code=hello-missing
detail=no hello.bin in ux0:data/pspstudio/session; the host must write it before launch
```

## Host read-back (S34-02)

With nonce 7:

```text
$ scripts/vita-session-request.sh --dir /tmp/vita-session --nonce 7
wrote /tmp/vita-session/hello.bin: version 1.1, nonce 7
uploaded hello.bin to ftp://192.168.0.109:1337/ux0:/data/pspstudio/session/
$ printf 'launch PSPS00001\n' | nc 192.168.0.109 1338
$ scripts/vita-fetch-session.sh --dir /tmp/vita-session
fetched hello-ack.bin (27 bytes)
fetched caps.bin (24 bytes)
fetched identity.txt (208 bytes)
missing session-error.txt
$ psp-studio-cli identity --dir /tmp/vita-session --device vita
dir=/tmp/vita-session
device_type=vita (2)
model=PS Vita
firmware=3.70
backend_version=0x00010000
handshake_version=1.1
host_nonce=7
metric_registry_version=0
caps_features=0x0000000000000013
caps=streaming-telemetry,events,crash-flush
```

Refusals:

```text
$ psp-studio-cli identity --dir /tmp/vita-session --device psp
identity: device-mismatch: session reports vita (2), --device psp requested (1)
exit=1

$ psp-studio-cli identity --dir /tmp/vita-empty
identity: hello-ack-missing: no hello-ack.bin in /tmp/vita-empty; the agent did not answer
exit=1
```

The nonce is echoed, so the answer belongs to the request that was just made.

## `SESS` in a trace (S34-03)

```text
$ psp-studio-cli capture --frame-times tests/fixtures/ui/frames.txt \
    --identity /tmp/vita-session --output /tmp/vita-trace.psptrace
$ psp-studio-cli replay /tmp/vita-trace.psptrace
  content_hash: 97771d9e2dfca15b
  device_type: vita
  model: PS Vita
  firmware: 3.70
```

The same capture without `--identity` prints no target lines and yields the same
`content_hash`: the record lives in the opaque metadata block, so measured
content is unchanged and a trace without it still loads. An invalid identity
directory (`/tmp/vita-bad`) fails with `capture: identity: hello-ack-missing: …`
before a trace is written.

`scripts/bench.sh` writes `device_type` (default 1) and, with
`BENCH_IDENTITY_DIR`, the identity's `device_type`, `model` and `firmware`.

## Conclusion

The file handshake works on hardware in both directions and fails closed, and
the identity reaches traces and manifests. The comparison guard is S34-04.

## Host commands used

```bash
curl --ftp-create-dirs -T hello.bin "ftp://192.168.0.109:1337/ux0:/data/pspstudio/session/hello.bin"
printf 'promote ux0:data/pspstudio-agent\n' | nc 192.168.0.109 1338
printf 'launch PSPS00001\n' | nc 192.168.0.109 1338
curl "ftp://192.168.0.109:1337/ux0:/data/pspstudio/session/identity.txt"
```
