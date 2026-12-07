# Qumulus AI-Friendliness Plan

> **Status:** Phase 0 (Setup Only) — Evaluation methodology and metrics framework will be executed in **Phase 6**. No benchmarks have been run yet.

## 1. Design Hypothesis

Qumulus is designed to be straightforward for both human developers and AI coding assistants:
- Clean indentation-driven block structure without noisy boilerplate.
- Concise declarations (`unit`, `type`, `valtype`, `pub action`, `:=`, static global functions).
- Explicit distinction between reference types (`type`), value types (`valtype`), and static global functions.
- Clear, structured diagnostics from the public frontend and Binder.

## 2. Planned Evaluation Methodology (Phase 6)

In Phase 6, once the language specification, frontend, Binder, and native compiler adapter are working, we will evaluate Qumulus objectively:
1. Create a curated set of equivalent programming exercises (algorithms, value types, classes, control flow, functions).
2. Generate solutions in Qumulus and Python using standardized prompts (stored in `prompts/`).
3. Measure:
   - First-pass syntax validity rate.
   - Semantic/Binder pass rate.
   - End-to-end native compilation success rate.
   - Number of correction turns required on failure.
4. Publish honest, reproducible results—including failure modes and limitations.
