# atto-source.mlir architecture

Status: **scaffold** (2026-12-25). Nothing here is implemented beyond the fail-closed stub.

## Pipeline

```text
Atto MIR -> atto.* dialects -> ownership/async lowering -> linalg/affine/vector/gpu -> llvm dialect -> LLVM IR -> native or GPU binaries
```

## What is shared, what is unique

| Layer | Source |
|---|---|
| Grammar and semantics | atto-spec (normative) |
| Portable core/alloc/std `.atto` | atto-common-source |
| Target profiles and capability limits | atto-target-profiles |
| Runtime root, scheduler, actor heaps (C ABI) | OresVM / ores-scheduler, consumed through the common native C ABI |
| Intermediate representation | A versioned Atto MIR interchange; until one is ratified, consume the typed linked IR contract (`atto-spec/language/typed-linked-ir-v1.md`) and record the exact schema version |
| **Unique to this repository** | **MLIR** and **LLVM** (`find_package(MLIR)`), **TableGen** (ODS) for dialect and op definitions, `mlir-opt`-style pass pipelines. Proposed dialects: `atto.actor`, `atto.ownership`, `atto.async`, `atto.memory`, `atto.tensor`, `atto.layout`, `atto.gpu`, `atto.contract`. |

The long-term goal is that frontends and backends combine through the MIR interchange (for example an OCaml frontend with a GCC backend), so this repository should keep its frontend and backend halves separable.

## Milestones

0. M0 scaffold and fail-closed stub (this PR); builds without MLIR, links MLIR when `-DATTO_WITH_MLIR=ON`.
1. M1 `atto.ownership` and `atto.memory` dialects in ODS with verifier tests (`lit`/FileCheck).
2. M2 scalar MIR import and lowering to `llvm`; differential test with atto-source.llvm.
3. M3 `atto.tensor` + `atto.layout` lowering to `linalg`; shape errors as diagnostics.
4. M4 `atto.gpu` lowering with typed memory spaces and barriers; reconcile with spec PRs #1019, #1020, #1055.

## Risks and constraints

- Track one pinned LLVM/MLIR release; MLIR C++ APIs change between releases.
- GPU lowering must not bypass ownership: device buffers are owned resources with explicit transfer and reclamation.

## Evidence rules

Each milestone is complete only with executed positive and negative fixtures recorded in atto-platform-conformance (exact head, toolchain, target, executed steps). Golden-file or host-only tests are useful but are not guest-execution evidence.
