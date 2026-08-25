# libsynapse-core

Small C11 support library for Synapse first-party applications. It provides the
reviewed bounded helpers for JSON string output, capped file reads, atomic
writes, XDG paths, ASCII matching and declarative value parsing.

The ABI starts at `libsynapse-core.so.0`. Applications consume it through
`pkg-config synapse-core`; they must not copy `core.c` into their own source
repositories.

```bash
make clean all test
make DESTDIR="$pkgdir" PREFIX=/usr install
```

Production packages are maintained separately under
`synapse-pkgbuilds/libsynapse-core` and fetch an immutable source release.
