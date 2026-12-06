# Sprint 31 — Phase 8 gate

> **Status:** Done · **Phase:** 8 · **Dates:** 2026-12-06
> **Previous:** [Sprint 30 — final pin and catalog](sprint-30-final-pin-and-catalog.md) · **Next:** Phase 9 — Vita target backend

## Goal

Close Phase 8 with a gate that states what was adopted, what was delivered
upstream, and what remains a deviation — with evidence, not assertions.

## Scope

This sprint is the gate review itself. Its deliverable is
[`../measurements/2026-12-06-phase-8-gate.md`](../measurements/2026-12-06-phase-8-gate.md),
which evaluates every Phase 8 exit criterion against the tree:

- Studio instrumentation package (Sprint 28) — measured on both consoles.
- raylib-psp optimisation work — delivered upstream at `57192548`, verified here.
- Game features — dropped with the reason (delivered upstream in Phase 14).
- Catalog and pin guard — in the tree and in local CI.
- CI regression — recorded as a deviation: no device regression on every push.

## Definition of Done

- [x] Gate document written and linked from the phase page.
- [x] Catalog, pin and measurement files linked as evidence.
- [x] `scripts/ci-local.sh` green; `mkdocs build --strict` passes.
