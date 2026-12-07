# Qumulus Architecture

> **Status:** Phase 0 (Setup Only) — Architectural boundaries defined. No frontend, binder, or adapter code is implemented yet.

## 1. Architectural Overview

Qumulus separates its **open-source frontend and tooling** from the **proprietary native compilation and runtime ecosystem**:

```text
+---------------------------------------------------------------+
|                    PUBLIC QUMULUS REPOSITORY                  |
|                                                               |
|  Qumulus Source (.qm / text)                                  |
|       |                                                       |
|       v                                                       |
|  [ Lexer & Parser ]  --->  [ Qumulus AST ]                    |
|                                  |                            |
|                                  v                            |
|                           [ Qumulus Binder ]                  |
|                     (Symbols, Scopes, Semantics)              |
|                                  |                            |
|                                  v                            |
|                      [ Public Adapter Contract ]              |
+----------------------------------|----------------------------+
                                   |
                         (Private Boundary)
                                   |
                                   v
+---------------------------------------------------------------+
|               PROPRIETARY COMPILATION ECOSYSTEM               |
|                                                               |
|  [ Private Compiler Adapter ]                                 |
|       |                                                       |
|       v                                                       |
|  [ QLR ] ---> [ QIC / Metadata ] ---> [ LLVM Backend ]        |
|                                              |                |
|                                              v                |
|                                    [ Native Binary +          |
|                                      Quartzen Runtime ]       |
+---------------------------------------------------------------+
```

## 2. Public Components (This Repository)

1. **Grammar & Lexer/Parser (`language/grammar`, `language/lexer`, `language/parser`):**
   - Indentation-aware tokenization and parsing of Qumulus source code.
   - Produces a clean, lossless or diagnostic-friendly Qumulus AST with accurate source spans.
2. **AST (`language/ast`):**
   - Distinct representations for compilation units (`unit`), classes (`type`), value types (`valtype`), global functions, instance actions (`action`), statements, and expressions.
3. **Binder & Semantic Analysis (`language/binder`, `language/semantic`, `language/diagnostics`):**
   - Symbol tables, unit/type/function scopes, visibility checks (`pub` vs non-public), type-reference resolution, and strict separation between static global functions (no instance context) and instance actions.
   - Emits user-facing Qumulus diagnostics without exposing internal compiler symbols.
4. **Public Adapter Interface (`compiler/adapter`):**
   - Defines a clean, implementation-agnostic contract for submitting validated compilation units/options to a compiler backend and receiving structured diagnostics and execution/build results.
5. **Playground (`playground/frontend`, `playground/backend`):**
   - Browser-based editor shell (React + TypeScript + Vite + Monaco Editor) and public API backend that forwards compile/run requests across a secure boundary to the private compiler service.

## 3. Private Compiler Boundary (Excluded from Repository)

The following components remain proprietary and closed-source:
- **QLR** (internal intermediate representation)
- **QIC** (executable bytecode/metadata container)
- **LLVM backend integration** (AOT IR lowering, object emission, linking)
- **Qucif frontend**
- **Quartzen runtime** and internal runtime type system

Public interfaces must never depend directly on private headers, private binaries, or internal compiler/runtime type layouts.

## 4. Target Native Compilation Flow (Planned for Phase 4+)

1. User writes Qumulus source code (locally or in the Playground).
2. The public Qumulus frontend lexes, parses, and binds the program, catching syntax and semantic errors early with Qumulus-native diagnostics.
3. The public adapter packages the validated frontend output into a documented, boundary-safe interchange payload.
4. The private compiler adapter (outside this public repo) translates that payload into internal compiler structures, runs native lowering/linking, and returns either mapped diagnostics or execution/artifact output.
