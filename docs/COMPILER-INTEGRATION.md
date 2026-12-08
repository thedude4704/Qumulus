# Compiler Integration & Private `.sslang` Boundary

> **Status:** The public binder and adapter contract are implemented. A private, out-of-repository Windows x64 backend currently lowers a limited global-function subset; full language lowering and hosted compilation remain pending.

## 1. Objective

Qumulus compiles to native code through an existing proprietary compilation ecosystem (`.sslang` project workspaces, QLR, QIC, LLVM backend, and Quartzen runtime) without reimplementing those systems or exposing their proprietary specifications in this public repository.

## 2. Environment & Compiler Discovery Summary

### 2.1 Available Entry Points (Private Environment)

| Entry Point | Kind | Availability | Notes |
|---|---|---|---|
| `Qucif.CLI` | Command-line executable | Available in private build outputs | Primary process-level compiler driver (`compile` and `aotcompile` subcommands). |
| Compiler C++ Libraries | Static / shared libraries | Available in private CMake build | Provides internal syntax, binder, QLR, QIC, and LLVM lowering APIs (private). |
| Language Server | Executable | Available in private build outputs | Internal LSP server for the proprietary frontend. |
| Runtime Exposer (`QRT`) | C ABI shared library | Available in private runtime build | Pure-C metadata/object interop surface for runtime type inspection and boxing. |

### 2.2 Discovered CLI Capabilities

1. **`compile`**:
   - Compiles a proprietary `.sslang` project manifest.
   - Supports `--bytec`, `--mode <dynamic|static>`, `--out <dir>`, `--target <name>`, `--target-os <os>`, `--target-architecture <arch>`, `--configuration <Debug|Release>`, `--output-type <Application|Executable|Library>`, `--entry <method>`, `--name <name>`, and `--dependency-metadata <path>`.
2. **`aotcompile`**:
   - Lowers a compiled QIC `.library` artifact into native output (`--out <exec|lib|slib> [path]`).

### 2.3 Required Toolchain & Runtime Dependencies (Private Host)

- **LLVM 17** (internal IR construction and optimization passes)
- **Clang** (lowering emitted LLVM IR to native object files)
- **C++ Compiler & Linker** (e.g., MinGW-w64 `g++` / `ar` on Windows)
- **Quartzen Runtime & GC Libraries** (dynamic or static linkage)

## 3. Private `.sslang` Project Integration Boundary

The `.sslang` project format is **proprietary** and must **never** be documented in detail, parsed, or distributed inside the public Qumulus repository.

Integration works strictly across the Phase 4 private adapter boundary:

1. **Public Input (`compiler/adapter`):**
   - Accepts a public Qumulus compilation request: bound `.qm` units, entry point (`Main`), output name, output kind (`Executable` / `Library`), build mode (`Dynamic` / `Static`), configuration (`Debug` / `Release`), and target OS/architecture.
2. **Private `.sslang` Workspace Synthesis (Closed Source):**
   - The private adapter (hosted outside this public repository) maps the public compilation request into an ephemeral or workspace-managed `.sslang` project on the private compiler host, attaching the proprietary runtime library reference and resolving `Qumulus.Standard` `runtime` symbols to Quartzen runtime metadata.
3. **Compilation & Native Output:**
   - The private adapter invokes the proprietary compiler pipeline (either via the internal C++ QLR/Compiler API or `Qucif.CLI compile` on the private `.sslang` workspace) to emit native executables or libraries.
4. **Isolation Guarantee:**
   - Generated `.sslang` manifests, intermediate source/IR files, QIC `.library` binaries, and internal compiler paths remain inside the private build directory (already excluded by `.gitignore`) and are never exposed in public responses or git commits.

## 4. Lowering Requirements for Phase 4

To support full Qumulus 1.0 compilation, the Phase 4 private adapter must map:

| Qumulus Construct | Private Lowering Responsibility |
|---|---|
| Global functions (`action Main()`, `int Add(...)`) | Lower unit-level global functions into static methods on a synthetic unit container or top-level module scope. |
| `type` & single inheritance (`inherits Base`, `base(...)`, `virtual`/`override`, `abstract`, `static`) | Map directly to class inheritance, base constructor chaining, dynamic dispatch, and abstract/static modifiers. |
| `valt` | Map to value-type (`typeunit`) representation with copy semantics. |
| `Qumulus.Standard` `runtime` declarations | Bind `Core`, `IO`, `Reflection`, and `Memory` `runtime` declarations to Quartzen runtime implementations. |
| `extern` & `@SymbolImport` | Lower to link-time native symbols / external C-ABI declarations. |
| `operator`, `implicit`/`explicit` conversions, `as`/`is` | Lower to operator overloads, user-defined conversions, and checked casts. |
| `unsafe`, `stackalloc`, `pin` | Lower to unsafe scopes, stack allocation, and GC pinning. |
| Diagnostics | Map internal compiler/linker errors back to `QMxxxx` codes and original `.qm` UTF-8 spans without leaking private internals. |

## 5. Remaining Integration Requirements

1. **Broader Lowering:** Extend the private adapter beyond global functions and the verified Windows x64 subset.
2. **`Qumulus.Standard` Symbol Table Mapping:** Map stable `ImplementedAttribute` identifiers to runtime implementations only in the private adapter.
3. **Diagnostic Span Translation:** Preserve `.qm` spans while translating backend diagnostics.
4. **Hosted Service:** Define authenticated HTTP/RPC between a hosted playground and the private compiler host. The checked-in playground API is local-only.

## 6. Public Phase 3/4 API

The public library exposes:

- `qumulus::Bind` and the Qumulus 1.0 language/feature registry.
- A `BoundCompilation` symbol model that retains syntax trees and source spans.
- `qumulus::compiler::Compile`, which parses and binds before invoking a
  `CompilerBackend`.
- Backend-neutral output settings and `QMxxxx` diagnostics.

The public adapter does not generate private project files or contain private
compiler symbols. Runtime method identifiers are stable, public Qumulus paths;
their implementation mapping is maintained only by the private backend.
