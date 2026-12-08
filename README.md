# Qumulus

> **Status:** The public C++ frontend, binder, and compiler adapter are implemented. A private Windows x64 backend is being integrated for the currently supported global-function subset. The local Monaco playground supports Qumulus and basic Qucif syntax highlighting.

**Qumulus** is an approachable, strongly typed, indentation-structured programming language inspired by Qucif, designed for clarity, predictable declarations, AI-assisted programming, and native compilation.

---

## Project Purpose

Qumulus aims to provide an independently documented, open-source language frontend and interactive playground backed by an existing proprietary native compilation ecosystem.

Key design goals:
- Simple, predictable, indentation-based syntax.
- Concise variable and member declarations.
- Strong static typing with clear class (`type`) and value-type (`valt`) semantics.
- First-class static global functions alongside instance `action` members.
- Native compilation via a private compiler and `.sslang` project boundary.
- AI-friendly syntax and diagnostics.

---

## Language Philosophy

Qumulus preserves the core semantics of its underlying language model while offering a cleaner, concise surface syntax:
- **`unit`** establishes the compilation unit at the top of a source file.
- **`type`** declares a class-like reference type.
- **`valt`** declares a value type / struct.
- **Global functions** are implicitly public, static, and have no instance context (`self`).
- **Indentation** defines declaration and statement block structure.

See [docs/LANGUAGE.md](docs/LANGUAGE.md) and [docs/SYNTAX.md](docs/SYNTAX.md) for currently established syntax and open design questions reserved for Phase 1.

---

## Open-Source & Intellectual Property Boundaries

This repository contains **only** the public Qumulus components.

| Component | Ownership & Visibility |
|---|---|
| Qumulus grammar, lexer, parser | **Public (MIT License)** |
| Qumulus AST, Binder, semantic diagnostics | **Public (MIT License)** |
| Qumulus documentation, examples, prompts, tests | **Public (MIT License)** |
| `Qumulus.Standard` public library declarations | **Public (MIT License)** |
| Qumulus playground (frontend & local API adapter) | **Public (MIT License)** |
| `.sslang` project format & QDS | **Proprietary (Closed Source)** |
| QLR (intermediate representation) | **Proprietary (Closed Source)** |
| QIC (bytecode / executable format) | **Proprietary (Closed Source)** |
| LLVM backend integration | **Proprietary (Closed Source)** |
| Qucif frontend | **Proprietary (Closed Source)** |
| Quartzen runtime | **Proprietary (Closed Source)** |
| Internal runtime type system | **Proprietary (Closed Source)** |

**Important Notice:** QLR, QIC, LLVM backend integration, Qucif frontend, and Quartzen runtime are proprietary components and are **not** licensed, included, or distributed through the Qumulus repository. Contributors must never commit proprietary source code, binaries, private headers, credentials, or internal implementation details to this repository.

---

## Repository Structure

```text
Qumulus/
├── language/           # Grammar, lexer, parser, AST, binder, semantic analysis, diagnostics (Phase 1–3)
├── standard/           # Qumulus.Standard public standard library declarations
├── compiler/adapter/   # Public boundary contract to the private compiler service (Phase 4)
├── playground/         # Monaco frontend and local compiler API for Qumulus and Qucif
├── examples/           # Example Qumulus programs (Phase 1+)
├── docs/               # Language specification, standard library, architecture, integration & deployment docs
├── tests/              # Language, binder, and integration test suites (Phase 2+)
├── prompts/            # AI-friendliness evaluation prompts & benchmarks (Phase 6)
└── .github/workflows/  # CI workflow templates
```

---

## Roadmap

- **Phase 0 — Project Setup:** Workspace, public repository, directory structure, initial documentation, licensing boundaries, playground shell, and deployment templates. *(Complete)*
- **Phase 1 — Language Specification:** Finalized formal EBNF grammar ([language/grammar/qumulus.ebnf](language/grammar/qumulus.ebnf), [docs/GRAMMAR.md](docs/GRAMMAR.md)), language spec ([docs/LANGUAGE.md](docs/LANGUAGE.md)), syntax reference ([docs/SYNTAX.md](docs/SYNTAX.md)), compatibility matrix ([docs/COMPATIBILITY.md](docs/COMPATIBILITY.md)), and examples ([examples/](examples/)). *(Complete)*
- **Phase 2 — Public Language Frontend:** Implement the generated lexer/parser, AST, source locations, syntax diagnostics, and tests. *(Complete)*
- **Phase 3 — Binder & Semantic Analysis:** Implement symbol tables, scopes, `type`/`valt`/global-function resolution, inheritance, and semantic checks. *(Implemented)*
- **Phase 4 — Private Compiler Adapter:** Connect the public frontend to the private native compiler ecosystem. *(Windows x64 global-function subset integrated locally; broader lowering remains in progress)*
- **Phase 5 — Playground:** Build the interactive Monaco Editor playground and backend compilation flow. *(Local Qumulus/Qucif workflow in progress; no hosted compiler service)*
- **Phase 6 — AI-Friendliness:** Evaluate AI code generation accuracy, syntax validity, and compilation rates.
- **Phase 7 — Deployment & Release:** Deploy public playground, verify native compilation pipeline, and publish release.

---

## License

The public Qumulus codebase and documentation in this repository are licensed under the [MIT License](LICENSE). Proprietary compilation and runtime components remain closed-source and excluded.
