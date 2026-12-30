# atto-source.mlir

> **AI agent instructions (organization-wide):** Before working on code, issues, or pull requests, read and follow the [organization `AGENTS.md`](https://github.com/atto-lang/.github/blob/main/AGENTS.md) and this repository's [`AGENTS.md`](AGENTS.md).

AttoLang MLIR heterogeneous-computing compiler.

## Design role

**Scientific and heterogeneous computing.** Atto-specific MLIR dialects progressively lowered to `linalg`, `affine`, `gpu`, `vector` and `llvm`, so tensors, layouts (AoS/SoA/AoSoA), SIMD and GPU kernels are optimized with ownership and actor semantics still visible.

- **Implementation language:** C++17
- **Toolkit:** **MLIR** and **LLVM** (`find_package(MLIR)`), **TableGen** (ODS) for dialect and op definitions, `mlir-opt`-style pass pipelines. Proposed dialects: `atto.actor`, `atto.ownership`, `atto.async`, `atto.memory`, `atto.tensor`, `atto.layout`, `atto.gpu`, `atto.contract`.
- **Driver binary:** `attoc-mlir`

```text
Atto MIR -> atto.* dialects -> ownership/async lowering -> linalg/affine/vector/gpu -> llvm dialect -> LLVM IR -> native or GPU binaries
```

This compiler is one of several independent `atto-source.*` implementations. Its value is that it is built on a **different toolkit** from the existing Java, Rust, LLVM, .NET, Cranelift, WASM and Forge compilers, so disagreements between implementations expose specification gaps and compiler bugs. See [`docs/architecture.md`](docs/architecture.md).

## Shared contracts (non-negotiable)

- **One language.** [atto-spec](https://github.com/atto-lang/atto-spec) defines observable semantics. Selecting this compiler must not change ownership, actor isolation, effects, suspension, failure or numeric behaviour. Unsupported constructs are **rejected with a diagnostic** (`ATTO-E-CAPABILITY-UNSUPPORTED` / `ATTO-E-BACKEND-*`), never emulated with weaker semantics.
- **Full AOT, zero guest GC.** The implementation language of this compiler may have its own runtime or GC; that runs only at compile time. Compiled guests link no tracing GC, interpreter or JIT in sealed AOT profiles.
- **Actors and continuations.** Actor-native execution, isolated actor heaps, stackless continuations, single-threaded and multithreaded parity, and the common native C ABI with the OresVM runtime root are required before any guest-execution claim.
- **Portable sources.** Core, alloc and std APIs come from [atto-common-source](https://github.com/atto-lang/atto-common-source); target constraints from [atto-target-profiles](https://github.com/atto-lang/atto-target-profiles). Do not fork them here.
- **Evidence.** Positive and negative guest results go to [atto-platform-conformance](https://github.com/atto-lang/atto-platform-conformance) and [atto-compilers-parity-testing](https://github.com/atto-lang/atto-compilers-parity-testing) as `passed`, `failed`, `unsupported` or `not executed`, with exact head, toolchain, target and nonzero executed steps. Host-only, parser-only and zero-step CI are NOT_EXECUTED.
- **Tooling.** Diagnostics follow [portable compiler diagnostics](https://github.com/atto-lang/atto-spec/blob/main/language/compiler-diagnostics-v1.md) and the structured `--diagnostics-v1/v2` transport. Editor support goes through the semantic provider interface proposed in [atto-spec#1062](https://github.com/atto-lang/atto-spec/pull/1062), not a second parser.
- **Naming.** Callables are `snake_case`, types `UpperCamelCase`. Source files use `.atto`.

## Current status

**Default build.** The `attoc-mlir` stub prints its version and **refuses every compilation request** with exit code 2 and an `ATTO-E-CAPABILITY-UNSUPPORTED` message on stderr, so nothing can mistake it for a working compiler. Built and smoke-tested locally on macOS on 2026-12-25 with Apple clang 21 + CMake (without MLIR); CI runs the same build and smoke test on Ubuntu (`.github/workflows/ci.yml`).

Capability state lives in [`atto-capabilities.json`](atto-capabilities.json): every feature is `not_executed`, certification `NOT_CERTIFIED`.

## Hosted archive session preview

An explicit Linux x86-64 build accepts only the straight-line archive-session-v1
profile. The checker from a trusted atto-source.llvm checkout validates source,
handle ownership and grant arguments at compile time. There is no general
Atto frontend here. Keep the checker, launcher and host grants out of tenant
VMs. Use a fresh build tree and absolute paths for LLVM and SOURCE.

```sh
set -e
OBJ="$PWD/session.o"
c++ -std=c++17 -DATTO_SESSION_LIBRARY -I"$LLVM/src/main/cpp" \
  -c "$LLVM/native-deps/session-check.cpp" -o "$OBJ"
cmake -S . -B host-build -DATTO_SESSION_OBJECT="$OBJ"
cmake --build host-build
ln -s host-build/attoc-mlir driver
./driver --native-session-v1 regular archive_store session_blocking "$HASH" "$SOURCE" > guest.mlir
mlir-translate --mlir-to-llvmir guest.mlir -o guest.ll
llc -filetype=obj -relocation-model=pic guest.ll -o guest.o
cc guest.o "$LLVM/native-deps/launch.c" -o guest
```

HASH is the host-approved SHA-256 of the installed archive_store image.
Use the shared atto-platform-conformance/native-session-v1 harness for the
worker setup, denial checks and actual SQLite round trips. The compiler
object is a host tool. The guest links only the C launcher.

## Build and smoke test

```sh
cmake -S . -B build && cmake --build build && ./tests/smoke.sh build/attoc-mlir
```

## Roadmap (intent, not feature support)

- M0 scaffold and fail-closed stub (this PR); builds without MLIR, links MLIR when `-DATTO_WITH_MLIR=ON`.
- M1 `atto.ownership` and `atto.memory` dialects in ODS with verifier tests (`lit`/FileCheck).
- M2 scalar MIR import and lowering to `llvm`; differential test with atto-source.llvm.
- M3 `atto.tensor` + `atto.layout` lowering to `linalg`; shape errors as diagnostics.
- M4 `atto.gpu` lowering with typed memory spaces and barriers; reconcile with spec PRs #1019, #1020, #1055.
