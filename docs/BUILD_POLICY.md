# Build and packaging policy

The current workflow verifies source versions only. It intentionally does not
compile or package a kernel because no A13VE DTS/config/driver port exists yet.

A later build workflow must:
- use the immutable mainline commit recorded in SOURCE_PROVENANCE.md;
- pin the A13VE reference to a full commit SHA;
- run the compatibility gate before compiling;
- use a documented arm64 toolchain and reproducible build arguments;
- preserve the complete build log, config, DTB list, Image hash and toolchain ID;
- never publish a flashable ZIP unless hardware boot validation and recovery
  checks have passed.

AnyKernel3 packaging is a separate final stage. A successful build must not
automatically trigger packaging or a release.
