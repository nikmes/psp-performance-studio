# ADR-0009: Core deployment model

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

The core can run in-process with the front end, as a separate service, or both. A service improves crash isolation and allows multiple front ends, but adds IPC and lifecycle complexity. The project has no product code yet and should not pay that cost before the core API is proven.

## Decision

- V1 runs the **core as an in-process library** in the CLI and Windows front end.
- No IPC service in v1.
- The service boundary is reserved for later crash isolation and multi-front-end use; revisit after Phase 6.
- The recorder writer is crash-safe independently of the UI: a UI crash must not corrupt an in-progress trace.
- The core API is designed so a future service boundary can wrap it without changing metric semantics.

## Consequences

Easier: simplest deployment, fastest iteration, one process to debug.

Harder: a UI crash could take down live analysis unless the recorder is isolated by crash-safe design; multiple front ends cannot share one capture yet.

Enforcement: recorder crash-safe tests, no UI dependencies in the core, API boundary review before Phase 7.

## Alternatives

- Service-first: rejected; IPC and lifecycle cost before the API is stable.
- Library plus service in v1: rejected; two paths to maintain.

## Links

- [`../architecture.md`](../architecture.md)
- [`../specs/trace-format.md`](../specs/trace-format.md)
- [`../delivery-model.md`](../delivery-model.md)
