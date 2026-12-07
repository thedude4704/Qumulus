# Qumulus Feature Compatibility Matrix

> **Status:** Phase 0 (Setup Only) — Tracks alignment between Qumulus language features and the underlying compilation model. Detailed entries will be finalized and approved in **Phase 1**.

## 1. Conceptual Mapping (Established Constructs)

| Qumulus Construct | Conceptual Semantics | Qumulus Spec Status | Frontend Status | Backend Integration Status |
|---|---|---|---|---|
| `unit <Name>` | Compilation unit / module scope | Initial concept established (Phase 1 to finalize) | Not started | Not started |
| `type <Name>:` | Class-like reference type | Established | Not started | Not started |
| `valtype <Name>:` | Value type / struct | Established | Not started | Not started |
| `pub action <Name>(...):` | Public instance member function | Established | Not started | Not started |
| Global functions | Implicitly public, static, no `this` | Concept established (Phase 1 to finalize syntax) | Not started | Not started |
| `:=` | Variable declaration & initialization | Demonstrated (Phase 1 to finalize rules) | Not started | Not started |

## 2. Features Pending Phase 1 Specification

The following categories are scheduled for specification and compatibility mapping in **Phase 1**:
- Primitive types (`Int`, `Float`, `Bool`, `String`, etc.)
- Constants and mutability
- Expressions and operator precedence
- Conditions and loops
- Parameters and return values
- Visibility modifiers
- Imports and unit dependencies
- Generics
- Contracts / interfaces
- Exceptions
- Type inference and conversions
- Object and value semantics
