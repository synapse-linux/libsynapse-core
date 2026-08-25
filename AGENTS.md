# libsynapse-core agent contract

- This repository owns only the versioned C support library; applications and
  PKGBUILDs have separate repositories.
- Keep the public ABI small, documented and prefixed `synapse_`.
- New public API requires tests, an ABI review and an appropriate version bump.
- Build as C11 with strict GCC/Clang warnings, PIE-compatible PIC, baseline
  x86-64 flags, RELRO, ASan/UBSan and analyzer gates.
- Bounded inputs, direct data handling and atomic writes are mandatory. Never
  add shell evaluation, network acquisition, GUI behavior or application policy.
- Packaging lives in `synapse-pkgbuilds/libsynapse-core`; do not add a PKGBUILD
  here.
- Releases use immutable annotated tags and signed checksums/receipts before OS
  composition may consume them.
