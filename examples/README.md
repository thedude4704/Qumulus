# Qumulus Examples

> **Status:** Phase 1 Specification Examples — These `.qm` files conform to [docs/LANGUAGE.md](../docs/LANGUAGE.md) and [language/grammar/qumulus.ebnf](../language/grammar/qumulus.ebnf). Automated parsing and compilation will begin in **Phases 2–4**.

- [hello.qm](hello.qm) — Minimal `unit Main` and global `action Main()` entry point.
- [global_functions.qm](global_functions.qm) — Implicitly public, static global functions (`int Add(...)`, `action Main()`).
- [types_and_valts.qm](types_and_valts.qm) — Reference `type` inheritance (`inherits`, `base(...)`, `virtual`/`override`, `abstract`), `valt` value types, and operator overloading.
- [control_flow_and_errors.qm](control_flow_and_errors.qm) — `enum`, `contract`, `exception`, `if`/`elif`/`else`, `for`, `try`/`catch`/`finally`, `raise`.
- [standard_and_runtime.qm](standard_and_runtime.qm) — `Qumulus.Standard` imports, `extern`, attributes, and `unsafe`/`stackalloc`.
