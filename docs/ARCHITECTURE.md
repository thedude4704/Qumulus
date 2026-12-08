# Qumulus Architecture

> **Status:** Phase 2 Public Frontend Complete — Architectural, project-manifest, and compilation boundaries are defined. Binding, semantics, and compiler integration remain future phases.

## 1. Architectural Overview

Qumulus separates its **open-source frontend, standard library declarations, and tooling** from the **proprietary native compilation, `.sslang` project system, and runtime ecosystem**:

```text
+-------------------------------------------------------------------+
|                     PUBLIC QUMULUS REPOSITORY                     |
|                                                                   |
|  Qumulus Source (.qm) + Qumulus.Standard Declarations             |
|       |                                                           |
|       v                                                           |
|  [ Lexer & Parser ]  --->  [ Qumulus AST ]                        |
|                                  |                                |
|                                  v                                |
|                           [ Qumulus Binder ]                      |
|         (Units, type/valt, Inheritance, runtime/extern)           |
|                                  |                                |
|                                  v                                |
|                      [ Public Adapter Contract ]                  |
+----------------------------------|--------------------------------+
                                   |
                         (Private Boundary)
                                   |
                                   v
+-------------------------------------------------------------------+
|                PROPRIETARY COMPILATION ECOSYSTEM                  |
|                                                                   |
|  [ Private Compiler & .sslang Project Adapter ]                   |
|       |                                                           |
|       v                                                           |
|  [ .sslang Workspace ] -> [ QLR ] -> [ QIC / LLVM Backend ]       |
|                                              |                    |
|                                              v                    |
|                                    [ Native Binary +              |
|                                      Quartzen Runtime ]           |
+-------------------------------------------------------------------+
```

## 2. Public Components (This Repository)

1. **Grammar & Lexer/Parser (`language/grammar`, `language/lexer`, `language/parser`):**
   - The ANTLR `.g4` grammars generate the C++ lexer and parser during CMake builds; a C++ token-source adapter adds indentation tokens.
   - Produces a Qumulus syntax tree with UTF-8 byte-based source spans and mapped syntax diagnostics.
2. **Syntax Tree (`language/ast`):**
   - The Phase 2 syntax tree retains grammar-node distinctions for compilation units, `type`, `valt`, enums, contracts, exceptions, attributes, global functions, methods, operators, statements, and expressions.
   - Phase 3 binding will add resolved symbols and typed semantic structures without exposing ANTLR types through the public API.
3. **Binder & Semantic Analysis (`language/binder`, `language/semantic`, `language/diagnostics`):**
   - Symbol tables, unit/type/function scopes, visibility checks (`pub` / `priv` / `internal`), inheritance validation (cycle checks, `base(...)` constructor chaining, `virtual`/`override`/`abstract` checks), `valt` non-inheritance enforcement, `Qumulus.Standard` prelude resolution, and strict separation between static global functions (no `self`) and instance actions.
   - Emits `QMxxxx` diagnostics without exposing internal compiler symbols.
4. **Public Standard Library (`standard/Qumulus.Standard/`):**
   - Open-source `.qm` API declarations (`Object`, `ValueType`, `Exception`, `Attribute`, `Console`, `Print`/`PrintLine`, `Type`, `NativeMemory`, `SymbolImportAttribute`) backed by `runtime` and `extern` bindings.
5. **Public Adapter Interface (`compiler/adapter`):**
   - Defines an implementation-agnostic contract for submitting validated Qumulus compilation units and public build options across the private boundary and receiving structured diagnostics and native build/run results.
6. **Playground (`playground/frontend`, `playground/backend`):**
   - Browser-based editor shell (React + TypeScript + Vite + Monaco Editor) and public API backend forwarding compile/run requests across a secure boundary to the private compiler service.

## 3. Private Boundary (Strictly Excluded from Repository)

The following components remain proprietary and closed-source:
- **`.sslang` project format and QDS serialization engine**
- **QLR** (internal intermediate representation)
- **QIC** (bytecode/metadata container)
- **LLVM backend integration** (AOT IR lowering, object emission, linking)
- **Qucif frontend**
- **Quartzen runtime** and internal runtime type system

Public interfaces must never expose `.sslang` format details, private headers, private binaries, or internal compiler/runtime layouts.

## 4. Target Native Compilation Flow (Phase 4)

1. The public Qumulus frontend lexes, parses, and binds `.qm` sources alongside `Qumulus.Standard`, validating syntax, inheritance, `valt` vs. `type` semantics, and type safety.
2. The public adapter packages the bound compilation graph and public build configuration (`OutputName`, `OutputType`, `Configuration`, `TargetOS`, `TargetArch`) into a boundary-safe payload.
3. Inside the private host, the private adapter binds the payload into a proprietary `.sslang` workspace/project context and maps `Qumulus.Standard` `runtime` symbols to the Quartzen runtime.
4. The private compiler lowers the program through QLR and the LLVM backend (plus native linker) to produce a native executable or library, returning either mapped Qumulus diagnostics or execution/build output.
