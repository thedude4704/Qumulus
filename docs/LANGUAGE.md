# Qumulus Language Overview

> **Status:** Phase 0 (Setup Only) — Initial language concepts documented. Formal grammar and full semantics will be finalized in **Phase 1**.

## 1. Established Language Concepts

Qumulus is a strongly typed, indentation-structured programming language inspired by Qucif. It preserves Qucif's underlying semantic model while providing concise, readable syntax.

### 1.1 Compilation Unit (`unit`)

Every Qumulus source file begins with a `unit` declaration:

```text
unit Main
```

- A `unit` defines the logical compilation unit / namespace scope for the declarations in the file.
- Exact unit naming rules, nested units, multi-file unit merging, and import/requirement directives are **pending Phase 1 specification**.

### 1.2 Class-Like Types (`type`)

The `type` keyword declares a **class-like reference type** (corresponding to a class in Qucif):

```text
unit Main

type Bar:
    pub action Foo():
        x := 3
        print(x)
```

Key rules:
- `type` always represents a class-like type. It must **not** be reinterpreted as a type alias or namespace.
- `pub` explicitly marks public visibility.
- `action` declares an instance member function.
- Instance `action` members have access to their instance context where supported by the language semantics.

### 1.3 Value Types (`valtype`)

The `valtype` keyword declares a **value type / struct**:

```text
unit Main

valtype Point:
    ...
```

Key distinction:

| Keyword | Semantics |
|---|---|
| `type` | Class-like reference type |
| `valtype` | Value type / struct |

- `type` and `valtype` have distinct type-system semantics and must remain distinct constructs in the AST, Binder, and semantic analyzer.

### 1.4 Global Functions

Qumulus introduces top-level global functions at unit scope:

- Implicitly public (do not require `pub`).
- Always static (no instance context, no `this` / `self`).
- Callable directly without instantiating a `type`.
- Declare a return type (or void/unit equivalent), name, and parameter list.

Illustrative example (pending Phase 1 syntax confirmation):

```text
unit Main

Int Add(Int a, Int b):
    return a + b

func main():
    print(Add(10, 20))
```

## 2. Pending Syntax & Semantic Decisions (Reserved for Phase 1)

The following areas are **not yet finalized** and must be specified and approved in Phase 1 before parser implementation:

- Unit naming conventions, nested units, and import/dependency directives (`Require` / `import` syntax).
- Final global function declaration form (e.g., explicit return-type placement vs `func` keyword for void/inferred functions).
- Instance context identifier (`this` vs `self`) and constructor/destructor syntax.
- Primitive type names and casing conventions (`Int`, `Float`, `Bool`, `String`, etc.).
- Default visibility when `pub` is omitted (`private` vs `internal`).
- Immutable vs mutable variable declarations (`:=` vs `let` / `const`).
- Control-flow statements (`if`/`elif`/`else`, `for`, `while`, `match`/switch).
- Generics, contracts/interfaces, properties, attributes, and exception handling (`raise`/`try`/`catch`).
- Exact operator precedence and type conversion syntax.
