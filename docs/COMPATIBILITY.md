# Qumulus Feature Compatibility Matrix (Phase 1)

> **Status:** Phase 1 Approved Specification Matrix — Maps Qumulus language features to the underlying compilation model and records implementation targets across Phases 2–5.

---

## 1. Core Language Mapping

| Qumulus Feature | Qumulus Syntax | Underlying Semantic Equivalent | Frontend / Binder (Phases 2–3) | Backend / Adapter (Phase 4) | Notes |
|---|---|---|---|---|---|
| Compilation unit | `unit Name` / `unit A.B` | Unit / namespace scope | Phase 2–3 | Phase 4 | Nested `unit Name:` blocks supported |
| Imports | `import Unit.Sub` | Direct unit requirement | Phase 2–3 | Phase 4 | Non-transitive; mapped at adapter boundary |
| Class type | `type Foo:` | Reference class | Phase 2–3 | Phase 4 | Distinct AST/Binder node from `valtype` |
| Value type | `valtype Point:` | Value type / struct | Phase 2–3 | Phase 4 | Copy semantics; no class inheritance |
| Inheritance | `type Dog inherits Animal:` | Single class inheritance | Phase 2–3 | Phase 4 | Cycle detection enforced in Binder |
| Static / Abstract types | `static type` / `abstract type` | Non-instantiable / abstract class | Phase 2–3 | Phase 4 | Cannot be instantiated directly |
| Global void function | `action Main():` | Implicitly public static void method | Phase 2–3 | Phase 4 | **No `self`**; lowered into synthetic unit container if backend requires enclosing type |
| Global typed function | `int Add(int a, int b):` | Implicitly public static typed method | Phase 2–3 | Phase 4 | **No `self`**; directly callable without object |
| Instance void action | `pub action Foo():` | Instance void method | Phase 2–3 | Phase 4 | Receives `self` |
| Instance typed method | `pub int Get():` | Instance typed method | Phase 2–3 | Phase 4 | Receives `self` |
| Static type member | `pub static action Create():` | Static class method | Phase 2–3 | Phase 4 | No `self` |
| Virtual / Override | `virtual` / `override` | Dynamically dispatched / override method | Phase 2–3 | Phase 4 | Signature compatibility checked in Binder |
| Constructors / Destructors | `constructor(...)` / `destructor()` | Type constructor / destructor | Phase 2–3 | Phase 4 | `destructor()` restricted to `type` |
| Fields & Constants | `pub int x = 0`, `const int k = 1` | Instance/static/const fields | Phase 2–3 | Phase 4 | `const` fields initialized inline or in all constructors |
| Properties | `prop int Value:` (`get` / `set`) | Property with getter/setter accessors | Phase 2–3 | Phase 4 | Auto-accessors and explicit blocks |
| Enumerations | `enum Color:` | Integral enum / facet | Phase 2–3 | Phase 4 | Optional underlying integral type |
| Contracts | `contract Printable:` | Interface / structural contract | Phase 2–3 | Phase 4 (verify backend contract support) | Implemented via `implements` |
| Exceptions | `exception Err:`, `try`/`catch`/`finally`, `raise` | Exception type & structured handling | Phase 2–3 | Phase 4 | Runtime exception model integration |

---

## 2. Types, Expressions & Control Flow

| Qumulus Feature | Qumulus Syntax | Underlying Semantic Equivalent | Phases 2–3 | Phase 4 | Notes |
|---|---|---|---|---|---|
| Primitives | `bool`, `byte`, `sbyte`, `short`, `ushort`, `int`, `uint`, `long`, `ulong`, `float`, `double`, `char`, `string`, `object` | Runtime primitive & object aliases | Phase 2–3 | Phase 4 | Lowercase keywords mapped cleanly to backend runtime types |
| Local variables | `x := 3`, `int x := 3`, `const x := 3` | Typed/inferred/const locals | Phase 2–3 | Phase 4 | `:=` declares; `=` reassigns |
| Instance receiver | `self` | Instance receiver | Phase 2–3 | Phase 4 | Forbidden in global functions & `static` members |
| Null literal | `null` | Null reference literal | Phase 2–3 | Phase 4 | Disallowed for `valtype` targets |
| Object construction | `Bar()` / `new Bar()` | Object / value allocation + constructor | Phase 2–3 | Phase 4 | Binder disambiguates constructor vs function call |
| Arrays | `T[]`, `new T[n]`, `[a, b]`, `arr[i]` | One-dimensional zero-based arrays | Phase 2–3 | Phase 4 | Fixed 1D semantics initially |
| Generics | `type Box<T>:`, `where T : C` | Generic type/method definitions & constraints | Phase 2–3 | Phase 4 | Verify full backend generic instantiation readiness in Phase 4 |
| Conditionals | `if` / `elif` / `else` | Branching conditionals | Phase 2–3 | Phase 4 | Indentation-delimited |
| Loops | `while`, `for x in xs`, `0..n`, `break`, `continue` | Iterative & range loops | Phase 2–3 | Phase 4 | Ranges lower to counted loops |
| Casts & type queries | `expr as T`, `expr is T`, `typeof(T)` | Checked conversion, type test, type metadata | Phase 2–3 | Phase 4 | Widening implicit; narrowing explicit via `as` |
| Built-in `print` | `print(expr)` | Runtime console/shell output bridge | Phase 2–3 | Phase 4 | Bound as core prelude/runtime intrinsic |

---

## 3. Deferred / Out-of-Scope for Qumulus 1.0

The following are intentionally **deferred** past Qumulus 1.0 unless explicitly approved later:
- Closures / anonymous lambda functions.
- Async / await coroutines.
- Operator overloading declarations (`operator +`).
- Unsafe pointer arithmetic and raw memory pinning.
- Multi-dimensional rectangular arrays (`T[,]`).
- Pattern matching (`match`).
