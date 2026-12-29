<!-- SPDX-License-Identifier: MIT -->
# ADR-0003: Pure Helper Boundary and Separate Packaging Ownership

- **Status:** Accepted
- **Date:** 2026-08-29 (baseline established in `v0.1.0-alpha.1`)

## Context

Shared utility libraries frequently accumulate domain policy, shell wrappers,
networking helpers, or distribution packaging scripts over time. Mixing
application policy or distro packaging into the C library repository weakens
auditability, increases transitive dependencies, and couples source release
cadence to downstream package revisions.

## Decision

1. **Strict helper-only scope:** `libsynapse-core` implements only bounded
   low-level helpers (file I/O, JSON string escaping, XDG paths, ASCII-oriented
   text/value helpers). Shell evaluation, network acquisition, GUI toolkits,
   daemons, and application policy are explicitly prohibited by
   [AGENTS.md](../../AGENTS.md).
2. **Separate packaging repository:** Arch/Synapse `PKGBUILD` recipes live in
   the separate `synapse-pkgbuilds/libsynapse-core` repository, not in this
   source repository. Downstream packaging consumes immutable annotated Git
   tags with signed checksums/receipts and stages installations via
   `make DESTDIR="$pkgdir" PREFIX=/usr install`.
3. **Self-contained dynamic test verification:** [tests/test_core.c](../../tests/test_core.c)
   compiles to `build/test-core` linked dynamically against
   `build/libsynapse-core.so.0` with `-Wl,-rpath,'$ORIGIN'`, verifying the
   actual shared-library ABI during `make test` without requiring root
   installation.

## Consequences

### Positive

- Clear separation of concerns between reusable C11 runtime primitives,
  first-party consumers, and distribution packaging.
- `make test` exercises the real shared object (`libsynapse-core.so.0`) in an
  unprivileged workspace.
- Downstream OS composition tracks immutable source releases rather than
  floating working trees.

### Negative / Trade-offs

- Fault-injection tests (e.g., linker `--wrap=fread` / `--wrap=write` /
  `--wrap=rename` error-path tests), sanitizer builds, and automated ELF ISA
  checks are not yet wired as dedicated `Makefile` targets on `develop`
  (`386ae7c`) and must be run manually or added in follow-up work (tracked in
  arc42 §11).
- Packaging updates require a two-repository release handoff (source tag first,
  then `synapse-pkgbuilds/libsynapse-core` update).
