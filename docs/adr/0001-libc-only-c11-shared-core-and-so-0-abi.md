<!-- SPDX-License-Identifier: MIT -->
# ADR-0001: Libc-Only C11 Shared Core and `libsynapse-core.so.0` ABI

- **Status:** Accepted
- **Date:** 2026-08-29 (baseline established in `v0.1.0-alpha.1`; MIT relicensed in `386ae7c`)

## Context

First-party Synapse applications require common, safety-reviewed low-level
helpers (bounded file reads, atomic writes, JSON string escaping, XDG path
lookup, and text/value parsing). Copying `core.c` into each application
repository causes drift, inconsistent hardening flags, and duplicated bug fixes.
Conversely, pulling third-party utility libraries into the base layer would
expand the dependency graph, license surface, and attack surface for every
Synapse binary.

## Decision

1. Package the reviewed helpers as a standalone C11 library compiled with
   `_POSIX_C_SOURCE 200809L` and depending dynamically on `libc.so.6` alone.
2. Export a minimal, explicitly prefixed `synapse_*` C ABI declared in
   [include/synapse/core.h](../../include/synapse/core.h) with initial SONAME
   `libsynapse-core.so.0` (`ABI_VERSION := 0.1.0`, `SOVERSION := 0`).
3. Ship both the versioned shared object (`libsynapse-core.so.0.1.0` plus
   `.so.0` and `.so` symlinks) and static archive (`libsynapse-core.a`), along
   with [pkgconfig/synapse-core.pc.in](../../pkgconfig/synapse-core.pc.in) as
   the canonical consumer discovery contract (`pkg-config synapse-core`).
4. Enforce baseline portability and hardening defaults in
   [Makefile](../../Makefile): `-std=c11 -Wall -Wextra -Wpedantic -Werror
   -fstack-protector-strong -fPIC -march=x86-64 -mtune=generic`,
   `-D_FORTIFY_SOURCE=3`, and `-Wl,-z,relro,-z,now`.
5. Require first-party applications to consume the library via
   `pkg-config synapse-core` and prohibit vendoring copies of
   [src/core.c](../../src/core.c).

## Consequences

### Positive

- Every Synapse application shares one reviewed implementation and receives
  compatible `so.0` security or bug fixes without recompilation.
- Runtime footprint remains minimal (`DT_NEEDED: [libc.so.6]`, ELF ISA property
  `x86-64-baseline`, Full RELRO with `BIND_NOW`).
- Clear ABI governance: any new public symbol requires tests, ABI review, and an
  explicit version bump per [AGENTS.md](../../AGENTS.md).

### Negative / Trade-offs

- Breaking ABI changes require bumping `SOVERSION` and coordinating rebuilds
  across consumers.
- Default `CFLAGS` hardcode `-march=x86-64 -mtune=generic`; non-x86_64 builds
  (such as AArch64) must explicitly override `CFLAGS` until architecture
  detection is parameterized (tracked in arc42 §11).
