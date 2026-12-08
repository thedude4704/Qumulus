# Qumulus Language Specification (Phase 1.1)

> **Status:** Phase 1 language specification; the Phase 2 C++ lexer/parser is generated from the ANTLR grammars. Binding and semantic analysis remain Phase 3 work.
> **File Extension:** `.qm` (UTF-8 encoded source text).

---

## 1. Lexical Structure & Indentation Rules

### 1.1 Encoding & Whitespace
- Source files are UTF-8 text. Line endings may be LF (`\n`) or CRLF (`\r\n`).
- Spaces (`0x20`) are used for indentation. **Tabs (`\t`) are disallowed** in leading indentation (reported as `QM1002`).
- Standard indentation width is **4 spaces** per nesting level. Any consistent positive space increment on `INDENT` is permitted, provided matching `DEDENT` levels align with an active indentation stack entry; mismatched indentation emits `QM1003`.
- Blank lines (lines containing only spaces and/or comments) do not emit `INDENT` or `DEDENT` tokens.

### 1.2 Comments
- Single-line comments begin with `#` and extend to the end of the line.
- Comments are preserved as trivia for tooling/diagnostics and are ignored by the parser.

### 1.3 Line Termination & Implicit Continuation
- Statements and declarations are terminated by `NEWLINE` (no semicolons).
- `NEWLINE` and indentation changes are suppressed inside matching delimiters: `(...)`, `[...]`, and `{...}`.

### 1.4 Blocks & `pass`
- Compound declarations and statements end their header with `:` followed by `NEWLINE`, `INDENT`, one or more body items, and `DEDENT`.
- An intentionally empty body must contain `pass` on an indented line so block structure remains unambiguous.

### 1.5 Identifiers, Naming & Keywords
- Identifiers match `[A-Za-z_][A-Za-z0-9_]*`.
- **Naming convention:** Primitive types are lowercase keywords (`int`, `float`, `bool`, `string`, etc.). User-defined type names (`Bar`, `Point`), enum names/members, contracts, exceptions, attributes, global functions, and methods/actions use **PascalCase** (`Main`, `Add`, `Foo`, `DistanceSquared`); local variables, parameters, and private/instance fields typically use camelCase or lowercase (`x`, `name`, `value`).
- Reserved keywords:
  `unit`, `import`, `as`, `type`, `valt`, `enum`, `hasbase`, `contract`, `exception`, `attr`, `inherits`, `implements`, `where`, `pub`, `priv`, `internal`, `static`, `abstract`, `virtual`, `override`, `runtime`, `extern`, `unsafe`, `action`, `constructor`, `destructor`, `prop`, `get`, `set`, `operator`, `implicit`, `explicit`, `const`, `return`, `if`, `elif`, `else`, `while`, `for`, `in`, `break`, `continue`, `try`, `catch`, `finally`, `raise`, `pin`, `stackalloc`, `pass`, `self`, `base`, `null`, `true`, `false`, `is`, `new`, `typeof`.

### 1.6 Literals
- **Integer literals:** decimal (`42`, `1_000`), hex (`0xFF`), binary (`0b1010`), optional type suffix (`L`, `U`, `UL`).
- **Floating-point literals:** `3.14`, `1e-5`, `2.5f` (`float` with `f`, `double` by default).
- **Boolean literals:** `true`, `false`.
- **Character literals:** `'a'`, `'\n'`, `'\''`.
- **String literals:** `"hello"`, escape sequences (`\n`, `\r`, `\t`, `\"`, `\\`), and triple-quoted multi-line strings `"""..."""`.
- **Null literal:** `null`.

---

## 2. Compilation Units & Imports

### 2.1 Unit Declaration
Every `.qm` source file **must** begin with a `unit` declaration before any imports or declarations:

```text
unit Main
```

Dotted hierarchical unit names are supported:

```text
unit Geometry.Shapes
```

- Multiple source files declaring the same `unit` contribute to the same logical namespace.
- Nested units may be declared inside a file using an indented `unit` block:

```text
unit App

unit Models:
    pub type User:
        pub string name
```

### 2.2 Imports (`import`) & Prelude
Units import symbols from other units using `import`:

```text
unit Main

import Qumulus.Standard.IO
import Geometry.Shapes as Shapes
```

- Imports are **direct (non-transitive)**: importing `A` does not implicitly re-export units imported by `A`.
- Qualified access uses dot notation (`Shapes.Circle`).
- `Qumulus.Standard` core primitives and prelude helpers (`Print`, `PrintLine`, `Object`, `ValueType`, `Exception`, `Type`, `Attribute`) are available by default; sub-units such as `Qumulus.Standard.Memory` or `Qumulus.Standard.Interop` are imported explicitly.
- Duplicate `import` directives or unresolved unit targets emit Binder diagnostics (`QM3006`, `QM3007`).

---

## 3. Types, Inheritance & Declarations

### 3.1 Class-Like Types (`type`) & Inheritance
`type` declares a **reference type** (heap-allocated class semantics, implicitly inheriting `Qumulus.Standard.Object`):

```text
pub abstract type Animal:
    pub string name

    pub constructor(string name):
        self.name = name

    pub virtual action Speak():
        PrintLine("...")

pub type Dog inherits Animal:
    pub string breed

    pub constructor(string name, string breed):
        base(name)
        self.breed = breed

    pub override action Speak():
        PrintLine("Woof!")
```

Inheritance rules:
- Single class inheritance via `inherits BaseType`. Inheritance cycles emit `QM3003`.
- A subclass constructor calls `base(args)` as its first statement when invoking a parameterized base constructor; if omitted, the base type's parameterless constructor is invoked implicitly (if one exists, else `QM4015`).
- Inside an overriding method, `base.Method(args)` invokes the base class implementation directly.
- `virtual` marks an instance method/action as dynamically dispatchable (`override` supplies an implementation matching exact name, return type, and parameter types; mismatch emits `QM4016`).
- `abstract` on a `type` forbids direct instantiation (`QM4017`); `abstract` members omit a body (`pub abstract action Render()`) and must be overridden by concrete subclasses.
- `static` on a `type` marks a non-instantiable utility class whose members are static (`QM4018`).
- Interface/contract implementation uses `implements ContractA, ContractB`.
- Generic type parameters: `type Box<T>:` with optional constraints inside the body header (`where T : Printable & Comparable`).

### 3.2 Value Types (`valt` — Qucif `typeunit` Equivalent)
`valt` declares a **value type / struct** with copy-by-value semantics (implicitly backed by `Qumulus.Standard.ValueType`):

```text
pub valt Point:
    pub float x = 0.0f
    pub float y = 0.0f

    pub constructor(float x, float y):
        self.x = x
        self.y = y
```

Rules:
- `valt` is a distinct construct from `type` at AST, Binder, and semantic levels.
- Assigning or passing a `valt` copies its value rather than aliasing a heap reference.
- A `valt` **cannot** inherit from another `type` or `valt`, though it may implement `contract`s via `implements`.
- `null` cannot be assigned directly to a `valt`.
- `valt` cannot declare a `destructor()`.

### 3.3 Enumerations (`enum`)
`enum` declares a strongly typed set of named integral constants (equivalent to Qucif `facet`):

```text
pub enum Color:
    Red = 0
    Green
    Blue
```

- Optional underlying integral type: `pub enum ByteMask hasbase byte:`.

### 3.4 Contracts (`contract`)
`contract` declares an interface signature contract without method bodies:

```text
pub contract Printable:
    action Print()
    string Format()
```

### 3.5 Exceptions (`exception`)
`exception` declares a throwable exception type (implicitly inheriting `Qumulus.Standard.Exception` unless `inherits BaseException` is specified):

```text
pub exception InvalidInputException:
    pub string reason

    pub constructor(string reason):
        self.reason = reason
```

### 3.6 Attributes (`attr` & `@Attr(...)`)
`attr` declares custom metadata attached to declarations with `@Name(...)` (implicitly inheriting `Qumulus.Standard.Attribute`):

```text
@CanBeUsedOn(SymbolKind.Type | SymbolKind.Method)
@RequiresModifier(Modifier.Public | Modifier.Static)
pub attr UsageAttribute(string name)
```

---

## 4. Functions, Actions, `runtime` / `extern`, Operators & Members

### 4.1 Global Functions (Unit Scope)
Global functions are declared directly inside a `unit` outside any `type` or `valt`:

- **No return value (void):** uses **`action`** (never `func`):

```text
action Main():
    PrintLine(Add(10, 20))
```

- **Value-returning:** places the return type before the function name:

```text
int Add(int a, int b):
    return a + b
```

Rules for global functions:
1. **Implicitly `pub`:** global functions are always public and do not require `pub` (specifying `priv` or `internal` on a global function is an error `QM3010`).
2. **Always static:** global functions have **no instance context**; using `self` or `base` inside a global function is a Binder error (`QM3011`).
3. Callable directly by name within the unit or via unit qualification from importing units without constructing any object.

### 4.2 Instance Actions & Methods
Inside a `type` or `valt`:
- **Void instance action:** `[visibility] [static|virtual|override|abstract|runtime|extern|unsafe] action Name(params):`
- **Value-returning instance method:** `[visibility] [static|virtual|override|abstract|runtime|extern|unsafe] ReturnType Name(params):`
- Instance actions and methods receive `self` (and `base` in derived `type`s); `static` members do **not** have `self` or `base`.

### 4.3 Runtime & Native Implementation Boundaries (`runtime` & `extern`)
Qumulus provides clean equivalents for Qucif's `implemented` and `native` modifiers:

- **`runtime`** *(equivalent to Qucif `implemented`)*: Declares a bodyless constructor, destructor, method, action, property, or operator whose implementation is provided by the underlying runtime metadata/execution layer (used heavily in `Qumulus.Standard`):
  ```text
  pub runtime string ToString()
  pub runtime static action LogLine(string value)
  ```
- **`extern`** *(equivalent to Qucif `native`)*: Declares a bodyless C-ABI symbol resolved at link time or via `@SymbolImport`:
  ```text
  @SymbolImport(LibraryKind.SystemLibraries, "libc", "puts")
  pub extern static int Puts(string text)
  ```
- A `runtime` or `extern` member must **not** supply an indented body (`QM4019`).

### 4.4 Operators & User-Defined Conversions
Types and `valt` structs may declare static operator overloads and implicit/explicit conversions:

```text
pub static Vector2 operator +(Vector2 a, Vector2 b):
    return Vector2(a.x + b.x, a.y + b.y)

pub static implicit operator double(Vector2 v):
    return v.Length()
```

### 4.5 Constructors & Destructors
- Constructors: `[visibility] [runtime] constructor(params):` (or bodyless when `runtime`).
- Destructors (on `type` only): `[runtime] destructor():`.

### 4.6 Fields & Properties
- **Field declaration:** `[visibility] [static] [const] Type name [= expr]`
  - Default member visibility is `priv` when omitted.
  - `const` instance fields must be assigned inline or in every constructor.
- **Property declaration:**
  ```text
  pub prop int Count:
      get:
          return self._count
      priv set(int value):
          self._count = value
  ```
  Or auto-accessor / `runtime prop`:
  ```text
  pub prop int Count:
      get
      priv set
  ```

### 4.7 Parameters & Return Statements
- Parameters are comma-separated `[@Attr] Type name` pairs: `(int a, string label)`.
- `return expr` returns a value from a value-returning function/method and is required on all reachable paths.
- `return` (without an expression) exits early from an `action`, `constructor`, or `destructor`. Returning a value from an `action` is an error (`QM4008`).

---

## 5. Visibility Rules

| Construct | Explicit Modifiers | Default when Omitted |
|---|---|---|
| Global function (`action` / `<Type> Name`) | *(implicitly `pub`)* | `pub` |
| Top-level `type`, `valt`, `enum`, `contract`, `exception`, `attr` | `pub`, `priv`, `internal` | `internal` |
| Nested types & type members (fields, props, constructors, actions, methods) | `pub`, `priv`, `internal` | `priv` |

- At most one visibility modifier may appear on a declaration; duplicates or conflicts emit `QM3004`.

---

## 6. Variables & Assignment Rules

- **Inferred local declaration:** `x := 3`
- **Explicitly typed local declaration:** `int x := 3`
- **Constant local declaration:** `const x := 3` or `const int x := 3` (cannot be reassigned afterward; emits `QM4012`).
- **Assignment / mutation:** `x = 5` (requires `x` to already be declared in scope; `=` cannot declare a new variable).
- **Compound assignments:** `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `|=`, `^=`, `<<=`, `>>=`.

---

## 7. Type System, Arrays & Unsafe Operations

### 7.1 Primitive Types (Lowercase Keywords)
| Qumulus Type | Semantics |
|---|---|
| `bool` | Boolean (`true` / `false`) |
| `byte` / `sbyte` | 8-bit unsigned / signed integer |
| `short` / `ushort` | 16-bit signed / unsigned integer |
| `int` / `uint` | 32-bit signed / unsigned integer |
| `long` / `ulong` | 64-bit signed / unsigned integer |
| `float` / `double` | 32-bit / 64-bit IEEE-754 floating-point |
| `char` | UTF-16/Unicode character |
| `string` | Immutable reference string |
| `object` | Root reference base type (`Qumulus.Standard.Object`) |

### 7.2 Arrays, Generics & Runtime Type Queries
- **Array type:** `T[]` (one-dimensional zero-indexed array).
- **Array allocation / literal:** `new int[10]` or `[1, 2, 3]`.
- **Array indexing:** `arr[index]`.
- **Object construction:** `Bar()` or `new Bar(args)`.
- **Type inspection & casts:** `typeof(T)`, `expr is Type` (returns `bool`), `expr as Type` (checked conversion / cast, invoking implicit/explicit user conversions or checked runtime casts).

### 7.3 Unsafe, Stack Allocation & Pinning
For systems/interop work (matching Qucif's `unsafe`, `localalloc`, `fixed`, and `T*` capabilities):
- `unsafe:` block or `unsafe action` / method modifier permits pointer types `T*`, address-of `&x`, and dereference `*p`.
- `stackalloc T[count]` allocates transient stack storage inside an `unsafe` context.
- `pin (p := expr):` pins a GC-managed object/array across an indented block (`QM4020` if pointer/pin used outside `unsafe`).

---

## 8. Expressions & Operator Precedence

From **highest** to **lowest** precedence:

| Precedence | Category | Operators | Associativity |
|---|---|---|---|
| 1 | Primary | literals, identifiers, `self`, `base`, `(expr)`, `typeof(T)`, `new`, `stackalloc`, `[...]` | — |
| 2 | Postfix | `expr.member`, `expr(args)`, `expr[idx]`, `expr++`, `expr--` | Left-to-right |
| 3 | Type ops | `expr as Type`, `expr is Type` | Left-to-right |
| 4 | Unary | `+x`, `-x`, `!x`, `~x`, `&x`, `*x`, `++x`, `--x` | Right-to-left |
| 5 | Multiplicative | `*`, `/`, `%` | Left-to-right |
| 6 | Additive | `+`, `-` | Left-to-right |
| 7 | Shift | `<<`, `>>`, `>>>` | Left-to-right |
| 8 | Range | `a..b`, `a..=b` | Non-associative |
| 9 | Relational | `<`, `<=`, `>`, `>=` | Left-to-right |
| 10 | Equality | `==`, `!=` | Left-to-right |
| 11 | Bitwise AND | `&` | Left-to-right |
| 12 | Bitwise XOR | `^` | Left-to-right |
| 13 | Bitwise OR | `|` | Left-to-right |
| 14 | Logical AND | `&&` | Left-to-right (short-circuit) |
| 15 | Logical OR | `||` | Left-to-right (short-circuit) |
| 16 | Null-coalescing | `??` | Right-to-left |
| 17 | Conditional | `cond ? a : b` | Right-to-left |
| 18 | Assignment | `=`, `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `|=`, `^=`, `<<=`, `>>=` | Right-to-left |

---

## 9. Control-Flow Syntax

### 9.1 Conditionals
```text
if x > 0:
    PrintLine("positive")
elif x == 0:
    PrintLine("zero")
else:
    PrintLine("negative")
```

### 9.2 Loops
```text
while count > 0:
    count -= 1

for item in items:
    PrintLine(item)

for i in 0..10:
    if i == 5:
        continue
    if i == 8:
        break
    PrintLine(i)
```

- `0..10` produces an exclusive upper-bound range `[0, 10)`. `0..=10` produces an inclusive range `[0, 10]`.

### 9.3 Exceptions
```text
try:
    RunTask()
catch (InvalidInputException err):
    PrintLine(err.reason)
finally:
    Cleanup()
```

- Raising an exception: `raise InvalidInputException("bad value")`.

---

## 10. Error-Reporting & Diagnostic Conventions

Every syntax, binding, and semantic error uses a stable Qumulus diagnostic descriptor:

| Code Range | Phase | Examples |
|---|---|---|
| `QM1000–QM1999` | Lexical & Indentation | `QM1001` Invalid character, `QM1002` Tab in indentation, `QM1003` Inconsistent dedent, `QM1004` Unterminated string |
| `QM2000–QM2999` | Parser / Syntax | `QM2001` Unexpected token, `QM2002` Missing `:` before block, `QM2003` Expected indented block, `QM2004` Missing `unit` declaration |
| `QM3000–QM3999` | Binder & Scope | `QM3000` Unsupported language version, `QM3001` Duplicate declaration, `QM3002` Unresolved symbol/type, `QM3003` Circular inheritance, `QM3004` Conflicting visibility modifiers, `QM3006` Duplicate import, `QM3007` Unresolved imported unit, `QM3011` Invalid `self`/`base` or static-context access, `QM3012` Invalid implementation attribute, `QM3013` Missing/misapplied `ImplementedAttribute`, `QM3014` Duplicate runtime identifier, `QM3015` Conflicting runtime and external modifiers |
| `QM4000–QM4999` | Type & Semantic | `QM4002` Missing return value, `QM4003` `break`/`continue` outside a loop, `QM4005` `valt` cannot inherit, `QM4008` `action` cannot return a value, `QM4016` Invalid `override` signature, `QM4018` Invalid static-type member, `QM4019` `runtime`/`extern` member cannot have a body |
| `QM5000–QM5999` | Adapter / Boundary | `QM5002` Empty compilation request |

Each diagnostic carries:
- `code`: stable `QMxxxx` identifier
- `severity`: `Error` | `Warning` | `Info`
- `span`: `{ file, startLine, startColumn, endLine, endColumn, startOffset, endOffset }` (1-based line/column for presentation, UTF-8 byte offsets internally)
- `message`: user-facing Qumulus explanation (never exposing internal QLR/QIC/Qucif symbols or proprietary `.sslang` internals)

The current public diagnostic API carries a single primary source span. Codes
reserved by this specification are not considered implemented until emitted
and covered by tests.

## 11. Language Version and Feature Registry

The compiler API defaults to Qumulus `1.0`. The public registry currently
accepts only `1.0`; unsupported or malformed version strings produce `QM3000`.
Each `LanguageFeatureDescriptor` records the feature name and the first version
that supports it. All features specified for Qumulus 1.0 are registered as
introduced in version `1.0`.
