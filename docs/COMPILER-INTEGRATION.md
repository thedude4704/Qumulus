# Compiler Integration Discovery & Boundary Specification

> **Status:** Phase 0 (Discovery Only) — Documents publicly safe findings from inspecting the private compilation environment. **No adapter has been implemented.**

## 1. Objective

Qumulus compiles to native code through an existing proprietary compilation ecosystem (QLR, QIC, LLVM backend, and Quartzen runtime) without reimplementing those systems or exposing their internals in this public repository.

## 2. Environment & Compiler Discovery Summary

### 2.1 Available Entry Points (Private Environment)

| Entry Point | Kind | Availability | Notes |
|---|---|---|---|
| `Qucif.CLI` | Command-line executable | Available in private build outputs | Primary process-level compiler driver (`compile` and `aotcompile` subcommands). |
| Compiler C++ Libraries | Static / shared libraries | Available in private CMake build | Provides internal syntax, binder, QLR, QIC, and LLVM lowering APIs (private). |
| Language Server | Executable | Available in private build outputs | Internal LSP server for the proprietary frontend. |
| Runtime Exposer (`QRT`) | C ABI shared library | Available in private runtime build | Pure-C metadata/object interop surface for runtime type inspection and boxing. |

### 2.2 Discovered CLI Capabilities

Inspection of the private CLI driver indicates two primary commands:

1. **`compile`**:
   - Compiles a `.sslang` project manifest.
   - Supports flags including `--bytec`, `--mode <dynamic|static>`, `--out <dir>`, `--target <name>`, `--target-os <os>`, `--target-architecture <arch>`, `--configuration <Debug|Release>`, `--output-type <Application|Executable|Library>`, `--entry <method>`, `--name <name>`, and `--dependency-metadata <path>`.
2. **`aotcompile`**:
   - Lowers a compiled QIC `.library` artifact into native output.
   - Supports `--out <exec|lib|slib> [path]`, `--mode <static|dynamic>`, `--target-os`, `--target-architecture`, `--configuration`, `--entry`, and `--name`.

### 2.3 Required Toolchain & Runtime Dependencies (Private Host)

To execute native compilation on the private compiler host, the environment requires:
- **LLVM 17** (bundled for internal IR construction and optimization passes)
- **Clang** (used for lowering emitted LLVM IR to native object files)
- **C++ Compiler & Linker** (e.g., MinGW-w64 `g++` / `ar` on Windows)
- **Quartzen Runtime & GC Libraries** (linked into compiled executables/libraries, dynamically or statically depending on `--mode`)
- **Java 8+ & ANTLR 4.13.2** (required only when building the proprietary frontend from source)

### 2.4 Target Configuration & Supported Environments

- **Primary active host/target:** Windows (`x86_64-w64-windows-gnu` via MinGW/Clang + Ninja).
- **Configured build presets:** Windows desktop (static & dynamic runtime modes) and Android emulator (`x86_64`, NDK).
- **Planned extensibility:** The CLI architecture targets Windows initially with planned Linux and macOS support.

## 3. Integration Options for Phase 4

Two architectural options exist for connecting the public Qumulus frontend/Binder to the private compiler (to be decided and implemented in **Phase 4**):

1. **Option A — Private C++ Adapter Linking Internal Compiler APIs (Recommended for Performance & Clean Separation):**
   - A private adapter binary/service accepts a boundary-safe Qumulus IR/AST payload from the public frontend and directly constructs internal compiler structures (QLR/QIC) before invoking LLVM lowering and linking.
   - Avoids source-level text transpile fragility and keeps Qumulus diagnostics cleanly mapped.
2. **Option B — CLI Subprocess Invocation (`Qucif.CLI`):**
   - The private adapter invokes `Qucif.CLI` as a subprocess in an isolated workspace.
   - Requires either emitting a compatible intermediate project/artifact or adding a dedicated input flag to the private CLI.

## 4. Missing Integration Requirements & Open Gaps

The following gaps were identified during Phase 0 discovery and must be resolved before Phase 4 implementation:

1. **No Direct Qumulus Input Format:** Neither `Qucif.CLI` nor the private compiler currently accepts Qumulus source files, Qumulus AST JSON, or a public Qumulus IR format.
2. **Undefined Public-to-Private Interchange Contract:** The schema passed from the public Qumulus Binder (`language/binder`) to `compiler/adapter` does not yet exist.
3. **Diagnostic Mapping Specification:** Private compiler errors reference internal constructs and byte spans; a mapping layer is required to translate failures back into Qumulus source locations without leaking internal error details.
4. **Runtime Entry-Point & `print` / Stdlib Bridge:** Standard library primitives (such as `print(...)` and basic I/O) need an explicit mapping to Quartzen runtime services.
5. **Hosted Compilation Service Protocol:** For the online Playground (Phase 5/7), an authenticated, sandboxed HTTP/gRPC compilation endpoint with resource limits and timeouts must be specified.
6. **Non-Windows Host Validation:** Linux container deployment of the private compiler service has not yet been verified against the Windows MinGW build configuration.
