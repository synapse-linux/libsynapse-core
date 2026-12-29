<!-- SPDX-License-Identifier: MIT -->
# libsynapse-core

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Standard: C11](https://img.shields.io/badge/Standard-C11-informational.svg)](Makefile)
[![SONAME: libsynapse-core.so.0](https://img.shields.io/badge/SONAME-libsynapse--core.so.0-brightgreen.svg)](Makefile)

Small, libc-only C11 support library for Synapse first-party applications. It
provides 10 reviewed, bounded `synapse_*` helpers for JSON string escaping,
capped file reads, recursive directory creation, crash-safe atomic writes, XDG
Base Directory resolution, ASCII-oriented matching, and declarative text
parsing.

Current release baseline: `0.1.0-alpha.1` (`libsynapse-core.so.0` ABI).
Applications consume the library through `pkg-config synapse-core` and must not
vendor copies of `src/core.c`.

## Features

- **Bounded streaming file reads (`synapse_read_file`)** — dynamically grows a
  NUL-terminated buffer up to a caller-supplied byte limit without relying on
  `st_size`, supporting both regular files and zero-size virtual files.
- **Crash-safe atomic writes (`synapse_atomic_write`)** — ensures the parent
  directory exists, writes to a PID-scoped temporary file via `mkstemp`,
  applies file permissions, calls `fsync`, atomically publishes with `rename`,
  and best-effort syncs the parent directory.
- **Recursive directory creation (`synapse_mkdir_p`)** — creates nested
  directory hierarchies within `SYNAPSE_PATH_MAX` (`4096`) bytes.
- **JSON string emission (`synapse_json_string`)** — writes RFC-escaped JSON
  string literals directly to a `FILE *` stream, escaping quotes, backslashes,
  standard whitespace escapes, and control bytes below `0x20`.
- **XDG Base Directory helpers (`synapse_xdg_config_home`,
  `synapse_xdg_state_home`)** — honors absolute `XDG_CONFIG_HOME` /
  `XDG_STATE_HOME` overrides and falls back cleanly to `$HOME/.config` and
  `$HOME/.local/state`.
- **Matching & parsing utilities (`synapse_ascii_casecmp`,
  `synapse_fuzzy_score`, `synapse_trim`, `synapse_parse_bool`)** — lightweight
  case-insensitive comparison, prefix/substring/subsequence fuzzy scoring,
  in-place whitespace trimming, and boolean value parsing (`true`, `1`, `yes`).
- **Hardened baseline binary** — built as C11 with `-march=x86-64`,
  `-D_FORTIFY_SOURCE=3`, `-fstack-protector-strong`, `-fPIC`, and Full RELRO
  (`-Wl,-z,relro,-z,now`), depending dynamically on `libc.so.6` alone.

## Quick Start

### Prerequisites

- C11 compiler (`gcc` or `clang`) and `ar`
- POSIX.1-2008 / Linux libc (`libc.so.6`)
- `make` and `pkg-config` (for downstream consumers)

### Build, Test, and Stage

```sh
make clean all test
make DESTDIR=build/stage PREFIX=/usr install
```

### Consume with `pkg-config`

```sh
cc -std=c11 app.c $(pkg-config --cflags --libs synapse-core) -o app
```

Production Arch/Synapse packages are maintained separately under
`synapse-pkgbuilds/libsynapse-core` and build from immutable annotated release
tags.

## Documentation

- **[Developer & Integration Manual](docs/usermanual/index.adoc)** — build
  options, `DESTDIR` staging, `pkg-config` integration, runnable C11 examples
  for every public API family, verification commands, and troubleshooting.
- **[Architecture Documentation (arc42)](docs/arc42/arc42-template.adoc)** —
  12-section system architecture, C4 views, Architecture Decision Records
  (`docs/adr/`), quality scenarios, risks/technical debt, and Appendices.

## Contributing

Follow the repository engineering contract in [AGENTS.md](AGENTS.md). New
public symbols require `synapse_` naming, unit tests, ABI review, and an
appropriate version bump. Source work follows Git Flow (`feature/*` off
`develop`).

## License

First-party source and documentation are licensed under the MIT License. See
[LICENSE](LICENSE).
