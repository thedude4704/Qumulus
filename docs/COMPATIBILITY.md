# Qumulus Feature Compatibility Matrix (Phase 3 / Phase 4)

> **Status:** The Phase 3 binder API and public Phase 4 backend contract are implemented. Binder coverage is still being expanded, and actual private backend lowering/native compilation is not yet verified.

---

## 1. Core Types, Inheritance & Declarations

| Qumulus Feature | Qumulus Syntax | Qucif Equivalent | Frontend / Binder (Phases 2–3) | Backend / Adapter (Phase 4) | Notes |
|---|---|---|---|---|---|
| Compilation unit | `unit Name` / `unit A.B` | `unit Name` | Phase 2–3 | Phase 4 | Nested `unit Name:` blocks supported |
| Imports | `import Unit.Sub` | `Require Unit:::Sub;` | Phase 2–3 | Phase 4 | Direct, non-transitive |
| Class type | `type Foo:` | `class Foo` | Phase 2–3 | Phase 4 | Reference semantics; distinct AST/Binder node |
| Value type | `valt Point:` | `typeunit Point` | Phase 2–3 | Phase 4 | Copy semantics; no class inheritance |
| Inheritance | `type Dog inherits Animal:` | `class Dog inherits Animal` | Phase 2–3 | Phase 4 | Single inheritance + cycle check |
| Base constructor / calls | `base(args)` / `base.M()` | Base constructor / call | Phase 2–3 | Phase 4 | `base(args)` first in derived constructor |
| `static` / `abstract` types | `static type` / `abstract type` | `invariant class` / `unshaped class` | Phase 2–3 | Phase 4 | Non-instantiable |
| Global void function | `action Main():` | `public invariant action Main()` | Phase 2–3 | Phase 4 | Implicitly `pub`, static, **no `self`** |
| Global typed function | `int Add(int a, int b):` | `public invariant int Add(...)` | Phase 2–3 | Phase 4 | Implicitly `pub`, static, **no `self`** |
| Instance void action | `pub action Foo():` | `public action Foo()` | Phase 2–3 | Phase 4 | Receives `self` |
| Instance typed method | `pub int Get():` | `public int Get()` | Phase 2–3 | Phase 4 | Receives `self` |
| Static type member | `pub static action Create():` | `public invariant action Create()` | Phase 2–3 | Phase 4 | No `self` |
| Virtual / Override | `virtual` / `override` | `renewable` / `overlapped` | Phase 2–3 | Phase 4 | Dynamic dispatch + signature check |
| Runtime-backed member | `pub runtime string ToString()` | `public implemented string ToString()` | Phase 2–3 | Phase 4 | Bodyless; bound to runtime metadata |
| Native C-ABI member | `pub extern static int Puts(...)` | `public native static int Puts(...)` | Phase 2–3 | Phase 4 | Bodyless; link-time / `@SymbolImport` |
| Constructors / Destructors | `constructor(...)` / `destructor()` | `constructor(...)` / `destructor()` | Phase 2–3 | Phase 4 | `destructor()` restricted to `type` |
| Fields & Constants | `pub int x = 0`, `const int k = 1` | `public int: x = 0;`, `const` | Phase 2–3 | Phase 4 | `const` fields initialized inline or in every constructor |
| Properties | `prop int Value:` (`get` / `set`) | `property int Value` (`recieve` / `set`) | Phase 2–3 | Phase 4 | Auto-accessors and explicit bodies |
| Enumerations | `enum Color:` / `enum Color hasbase int:` | `facet Color` / `facet Color : int` | Phase 2–3 | Phase 4 | Optional underlying integral type via `hasbase` |
| Contracts | `contract Printable:` | Interface contract | Phase 2–3 | Phase 4 | Implemented via `implements` |
| Exceptions | `exception Err:`, `try`/`catch`/`finally`, `raise` | `exception`, `try`/`handle`/`cleanup`, `raise` | Phase 2–3 | Phase 4 | Runtime exception model integration |
| Attributes | `attr Foo(string s)`, `@Foo("x")` | `attribute Foo(string s)`, `#Foo("x")` | Phase 2–3 | Phase 4 | `@CanBeUsedOn`, `@RequiresModifier`, `@SymbolImport` |
| Operators & Conversions | `operator +`, `implicit`/`explicit operator` | `operator +`, `implicit`/`explicit operator` | Phase 2–3 | Phase 4 | Checked by arity and containing-type rules |

---

## 2. Types, Expressions, Control Flow & Low-Level Features

| Qumulus Feature | Qumulus Syntax | Qucif Equivalent | Phases 2–3 | Phase 4 | Notes |
|---|---|---|---|---|---|
| Primitives | `bool`, `byte`, `sbyte`, `short`, `ushort`, `int`, `uint`, `long`, `ulong`, `float`, `double`, `char`, `string`, `object` | `bool` .. `object` | Phase 2–3 | Phase 4 | Lowercase keywords mapped to runtime types |
| Local variables | `x := 3`, `int x := 3`, `const x := 3` | `let x be 3;`, `let int x be 3;`, `const let` | Phase 2–3 | Phase 4 | `:=` declares; `=` reassigns |
| Instance receiver | `self` | `self` | Phase 2–3 | Phase 4 | Forbidden in global functions & `static` members |
| Null literal | `null` | `nul` | Phase 2–3 | Phase 4 | Disallowed for `valt` targets |
| Object construction | `Bar()` / `new Bar()` | `alloc Bar()` | Phase 2–3 | Phase 4 | Binder disambiguates constructor vs call |
| Arrays | `T[]`, `new T[n]`, `[a, b]`, `arr[i]` | `T{}`, `alloc T{n}`, `arr{i}` | Phase 2–3 | Phase 4 | One-dimensional zero-based arrays |
| Generics & Constraints | `type Box<T>:`, `where T : A & B` | `class Box<T>`, `where T mustbe A and B` | Phase 2–3 | Phase 4 | Supports `&` and `|` constraint combinations |
| Conditionals | `if` / `elif` / `else` | `if` / `else if` / `else` | Phase 2–3 | Phase 4 | Indentation-delimited |
| Loops | `while`, `for x in xs`, `0..n`, `break`, `continue` | `for`, `for each` | Phase 2–3 | Phase 4 | Ranges lower to counted loops |
| Casts & type queries | `expr as T`, `expr is T`, `typeof(T)` | `expr to T`, `typeof(T)` | Phase 2–3 | Phase 4 | Widening implicit; narrowing explicit via `as` |
| Unsafe / Stack / Pinning | `unsafe`, `stackalloc T[n]`, `pin (p := x):`, `T*`, `&x`, `*p` | `unsafe`, `localalloc T{n}`, `fixed (...)`, `T*` | Phase 2–3 | Phase 4 | Pointer ops & `pin` gated inside `unsafe` |
| Standard Library | `Qumulus.Standard` (`Core`, `IO`, `Reflection`, `Memory`, `Interop`) | `QucifRuntime` (`Quartzen:::...`) | Phase 2–3 | Phase 4 | `runtime`/`extern` declarations mapped in private adapter |
| Project System | Public Qumulus units | Proprietary `.sslang` (QDS) | Phase 2–3 | Phase 4 | `.sslang` stays strictly proprietary behind adapter |

---

## 3. Deferred / Out-of-Scope for Qumulus 1.0

The following remain **deferred** past Qumulus 1.0 unless explicitly approved later:
- Closures / anonymous lambda functions.
- Async / await coroutines.
- Multi-dimensional rectangular arrays (`T[,]`).
- Pattern matching (`match`).
