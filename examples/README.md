# Qumulus Examples

> **Status:** Phase 1 Specification Examples — These `.qm` files conform to [docs/LANGUAGE.md](../docs/LANGUAGE.md) and [language/grammar/qumulus.ebnf](../language/grammar/qumulus.ebnf). Automated parsing and compilation will begin in **Phases 2–4**.

- [hello.qm](hello.qm) — Minimal `unit Main` and global `action Main()` entry point.
- [global_functions.qm](global_functions.qm) — Implicitly public, static global functions (`int Add(...)`, `action Main()`).
- [types_and_valtypes.qm](types_and_valtypes.qm) — Reference `type` vs. value `valtype`, constructors, `self`, and `pub action`.
- [control_flow_and_errors.qm](control_flow_and_errors.qm) — `enum`, `contract`, `exception`, `if`/`elif`/`else`, `for`, `try`/`catch`/`finally`, `raise`.
