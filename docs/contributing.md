# Contributing to the Documentation

> **Status:** Living · **Last updated:** 2026-11-24

The repository has a headless CMake build and a doctest suite. Measurement features are still in design. This document covers how the written memory is maintained; C++ formatting is configured in `.clang-format`, and `./scripts/ci-local.sh` is the check to run before a push.

## 1. Before you write

- Read [`memory-map.md`](memory-map.md) to find the document that owns your topic.
- Check [`decisions/`](decisions/README.md) and [`specs/`](specs/README.md) before proposing something that may already be decided.
- Check [`open-questions.md`](open-questions.md) before reopening a question.

## 2. Document status

Every document starts with:

```markdown
> **Status:** Proposed · **Last updated:** YYYY-MM-DD
```

Use the status vocabulary from [`memory-map.md`](memory-map.md). Do not mark a document **Accepted** unless a decision was actually made.

## 3. Where content goes

| Content | Destination |
|---|---|
| A choice between alternatives | New ADR in `decisions/` |
| A wire format or schema | Spec in `specs/` |
| A metric definition or method | `specs/measurement-methods.md` |
| A phase or exit criterion | `phases.md` |
| A repository or directory layout change | `repository-structure.md`, plus `architecture.md` and `AGENTS.md` |
| A raylib-psp commitment or acceptance criterion | `raylib-psp.md` |
| How program, phases and sprints relate | `delivery-model.md` |
| The current phase, active sprint or blocker | `status.md` |
| An unresolved choice | `open-questions.md` |
| A failure mode or dependency | `risks.md` |
| A term | `glossary.md` |
| An external source or hardware fact | `references.md`, with the owning spec updated |
| A verified code checkout | `checkouts.md` |
| A technique observed in a reference implementation | `analysis/`, using the template in `analysis/README.md` |
| A sprint plan, task list or retrospective | `sprints/`, from `sprints/template.md` |
| A protocol or trace review outcome | `specs/protocol-trace-v0-review.md`, with the draft edited to match |
| How the host reaches the consoles, and its quirks | `transport-audit.md` |
| A measured baseline or measurement report | `measurements/` |
| Repository layout or commands | `AGENTS.md` and `memory-map.md` |

## 4. Writing rules

- Write in English.
- Use lowercase kebab-case file names.
- Prefer short sections and concrete statements.
- Say **proposed** when it is proposed, **accepted** only after a decision, **implemented** only after verification in the tree.
- Label all synthetic, simulated or replayed data.
- Link to the owning document instead of duplicating a rule.
- Use `host`, not a specific OS, when describing portable behaviour.
- Keep the original memo as history; do not rewrite it to match a new decision. Write an ADR and update the maintained docs.

## 5. ADR workflow

1. Copy the template from [`decisions/README.md`](decisions/README.md).
2. Assign the next number; never reuse one.
3. State the context, the decision, the consequences and the alternatives.
4. Add it to the ADR index and to [`memory-map.md`](memory-map.md).
5. If it supersedes an ADR, mark the old one **Superseded** and link forward.
6. If it changes a spec or phase, update them in the same change.

## 6. Spec workflow

- A spec starts as **Draft**.
- It becomes **Accepted** when the relevant phase depends on it and the team has reviewed it.
- Normative language (`must`, `must not`, `should`) is intentional.
- Every limit and version has a reason; if it is chosen arbitrarily, say so and mark it for validation.

## 7. Claims and evidence

- A claim about hardware or performance needs a measurement, a test or a citation.
- A claim about implementation needs verification in the tree.
- When uncertain, say so and record the uncertainty in [`open-questions.md`](open-questions.md) or [`risks.md`](risks.md).
- Do not present a design intention as a delivered feature.

## 8. Review checklist

- [ ] The document has a status and date.
- [ ] It lives where the memory map says it should.
- [ ] Links resolve.
- [ ] Proposed, accepted and implemented are not conflated.
- [ ] Synthetic data is labelled.
- [ ] Numbers are marked measured, estimated or provisional.
- [ ] New decisions and questions are recorded in the right place.
- [ ] `status.md` is updated if the current phase, sprint or blockers changed.
- [ ] `delivery-model.md` remains consistent if the planning structure changed.
- [ ] `memory-map.md` and, if needed, `AGENTS.md` are updated.

## 9. Local preview

The documentation is a MkDocs Material site defined by `mkdocs.yml` at the repository root.

```bash
pip install -r requirements-docs.txt
./scripts/serve-docs.sh         # always 0.0.0.0:9001, restarts on exit
mkdocs build --strict           # validate before committing
```

For a local-only preview, `mkdocs serve` defaults to `127.0.0.1:8000`. A strict build must pass before a documentation change is considered complete.

## 10. Repository hygiene

- Do not commit `ai-memory.db*`; it is local MCP server state.
- Treat traces, symbol files and application memory as potentially sensitive developer artifacts.
- Do not add authentication, networking or credential handling without an explicit requirement.
- Keep build outputs and generated traces out of the source tree unless a test explicitly needs a small sanitized fixture.
