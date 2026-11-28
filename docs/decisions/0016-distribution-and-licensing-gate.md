# ADR-0016: Distribution and licensing gate

> **Status:** Accepted · **Date:** 2026-11-28 · **Supersedes:** none

## Context

The project uses third-party libraries, SDKs and reference code, and may distribute binaries or VPKs later. No license has been selected for the project itself, and some PSP components have copyleft or redistribution constraints.

## Decision

- The repository remains private and **no binaries are distributed** until a project license is chosen.
- Maintain a dependency and license inventory as third-party code is introduced.
- Record licenses and provenance in `third_party/` and a NOTICE file.
- Review licenses before copying reference techniques or code.
- The license choice is a release gate before Phase 6 or the first binary distribution, whichever comes first.
- This ADR closes the question as a policy; the specific license is a later release decision.

## Consequences

Easier: no accidental license violation, clean provenance.

Harder: distribution waits on a deliberate license decision; dependency review is recurring work.

Enforcement: dependency inventory, license checks in review, no binary releases without a license.

## Alternatives

- Choose a license now without business input: rejected; premature.
- Ignore licensing until release: rejected; rework and legal risk.

## Links

- [`../contributing.md`](../contributing.md)
- [`../checkouts.md`](../checkouts.md)
- [`../risks.md`](../risks.md)
