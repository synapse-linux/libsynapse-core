<!-- SPDX-License-Identifier: MIT -->
# ADR-0002: Bounded Streaming File Reads and Crash-Safe Atomic Writes

- **Status:** Accepted
- **Date:** 2026-08-29 (baseline established in `v0.1.0-alpha.1`)

## Context

First-party Synapse tools read host configuration files and Linux pseudo-files
(such as `procfs`/`sysfs` entries whose `stat(2)` `st_size` is reported as `0`)
and persist user/application state files that must not be corrupted by partial
writes or sudden crashes. Unbounded reads risk memory exhaustion, while
in-place `fopen(..., "wb")` writes expose readers to torn or truncated state.

## Decision

1. **`synapse_read_file(const char *path, size_t limit, size_t *size_out)`** in
   [src/core.c](../../src/core.c):
   - Requires an explicit caller-supplied byte `limit`.
   - Opens with `fopen(path, "rb")` and grows a heap buffer geometrically from
     `min(4096, limit)` bytes up to `limit` using `fread()`, never trusting
     `st_size`.
   - Always reserves one extra byte to append a trailing `'\0'`, returns exact
     byte count via `size_out`, and cleans up on allocation or `ferror()`
     failure while preserving `errno` (falling back to `EIO` if unset).
2. **`synapse_atomic_write(const char *path, const void *data, size_t size,
   unsigned mode)`** in [src/core.c](../../src/core.c):
   - Requires a path containing a non-root parent directory (`strrchr(path, '/')`)
     within `SYNAPSE_PATH_MAX` (`4096`) and ensures the parent exists via
     `synapse_mkdir_p(directory, 0700)`.
   - Creates a same-directory temporary file with
     `mkstemp("%s/.tmp-%ld-XXXXXX", directory, (long)getpid())`, applies `mode`
     with `fchmod()`, writes the complete payload in an `EINTR`-resilient loop,
     flushes data via `fsync(fd)` and `close(fd)`, and publishes atomically via
     `rename(temporary, path)`.
   - Performs a best-effort `fsync()` on the parent directory opened with
     `O_RDONLY | O_DIRECTORY | O_CLOEXEC`.
   - On any intermediate error, preserves the triggering `errno`, closes any
     open descriptor, and unlinks the temporary sibling file so the target file
     remains untouched.

## Consequences

### Positive

- Memory usage during file ingestion is strictly bounded by `limit + 1`.
- Virtual files with `st_size == 0` are read accurately without special-casing
  file paths.
- Readers observe either the previous intact file or the complete new file;
  failed writes leave no stray temporary files behind.

### Negative / Trade-offs

- As implemented on `develop` (`386ae7c`), `synapse_read_file` caps input at
  `limit` without distinguishing exact-length reads from truncated reads, and
  uses blocking `fopen` without `O_NONBLOCK` / `fstat` rejection of FIFOs or
  device nodes. Hardening those edge cases is tracked as technical debt in
  arc42 §11.
- `synapse_atomic_write` requires write permission in the target parent
  directory and does not accept relative filenames without a `/` separator
  (returns `-1` with `errno = EINVAL`).
