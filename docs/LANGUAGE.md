# Qumulus Language Specification (Phase 1)

> **Status:** Phase 1 Complete (Specification Ratified; Lexer/Parser/Binder implementation begins in Phases 2–3).  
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
- **Naming convention:** Primitive types are lowercase keywords (`int`, `float`, `bool`, `string`, etc.). User-defined type names (`Bar`, `Point`), enum names/members, contracts, exceptions, global functions, and methods/actions use **PascalCase** (`Main`, `Add`, `Foo`, `DistanceSquared`); local variables, parameters, and private/instance fields typically use camelCase or lowercase (`x`, `name`, `value`).
- Reserved keywords:
  `unit`, `import`, `as`, `type`, `valtype`, `enum`, `contract`, `exception`, `inherits`, `implements`, `where`, `pub`, `priv`, `internal`, `static`, `abstract`, `virtual`, `override`, `action`, `constructor`, `destructor`, `prop`, `get`, `set`, `const`, `return`, `if`, `elif`, `else`, `while`, `for`, `in`, `break`, `continue`, `try`, `catch`, `finally`, `raise`, `pass`, `self`, `null`, `true`, `false`, `is`, `as`, `new`, `typeof`, `and`, `or`, `not`, `bool`, `byte`, `sbyte`, `short`, `ushort`, `int`, `uint`, `long`, `ulong`, `float`, `double`, `char`, `string`, `object`.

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

### 2.2 Imports (`import`)
Units import symbols from other units using `import`:

```text
unit Main

import Std.IO
import Geometry.Shapes as Shapes
```

- Imports are **direct (non-transitive)**: importing `A` does not implicitly re-export units imported by `A`.
- Qualified access uses dot notation (`Shapes.Circle`).
- Duplicate `import` directives or unresolved unit targets emit Binder diagnostics (`QM3006`, `QM3007`).

---

## 3. Types & Declarations

### 3.1 Class-Like Types (`type`)
`type` declares a **reference type** (heap-allocated class semantics):

```text
pub type Animal:
    pub string name

    pub constructor(string name):
        self.name = name

    pub virtual action Speak():
        print("...")

pub type Dog inherits Animal:
    pub override action Speak():
        print("Woof!")
```

Rules:
- Single class inheritance via `inherits BaseType`.
- Interface/contract implementation via `implements ContractA, ContractB`.
- Modifiers: `pub | priv | internal` (default `internal` at unit scope, `priv` when nested), `static` (non-instantiable static type), `abstract` (cannot be instantiated directly).
- Generic type parameters: `type Box<T>:`.

### 3.2 Value Types (`valtype`)
`valtype` declares a **value type / struct** with copy-by-value semantics:

```text
pub valtype Point:
    pub float x = 0.0f
    pub float y = 0.0f

    pub constructor(float x, float y):
        self.x = x
        self.y = y
```

Rules:
- `valtype` is a distinct construct from `type` at both AST and Binder levels.
- Assigning or passing a `valtype` copies its value rather than aliasing a heap reference.
- A `valtype` **cannot** inherit from another `type` or `valtype` (emits `QM4005`), though it may implement `contract`s via `implements`.
- `null` cannot be assigned directly to a `valtype`.

### 3.3 Enumerations (`enum`)
`enum` declares a strongly typed set of named numeric constants:

```text
pub enum Color:
    Red = 0
    Green
    Blue
```

- Optional underlying integral type: `pub enum ByteMask : byte:`.

### 3.4 Contracts (`contract`)
`contract` declares an interface signature contract without method bodies:

```text
pub contract Printable:
    action Print()
    string Format()
```

### 3.5 Exceptions (`exception`)
`exception` declares a throwable exception type (implicitly inheriting the runtime base `Exception` unless another exception base is specified):

```text
pub exception InvalidInputException:
    pub string reason

    pub constructor(string reason):
        self.reason = reason
```

---

## 4. Functions, Actions, and Members

### 4.1 Global Functions (Unit Scope)
Global functions are declared directly inside a `unit` outside any `type` or `valtype`:

- **No return value (void):** uses **`action`** (never `func`):

```text
action Main():
    print(Add(10, 20))
```

- **Value-returning:** places the return type before the function name:

```text
int Add(int a, int b):
    return a + b
```

Rules for global functions:
1. **Implicitly `pub`:** global functions are always public and do not require `pub` (specifying `priv` or `internal` on a global function is a syntax/semantic error `QM3010`).
2. **Always static:** global functions have **no instance context**; using `self` inside a global function is a Binder error (`QM3011`).
3. Callable directly by name within the unit or via unit qualification from importing units without constructing any object.

### 4.2 Instance Actions & Methods
Inside a `type` or `valtype`:
- **Void instance action:** `[visibility] [virtual|override|abstract] action Name(params):`
- **Value-returning instance method:** `[visibility] [virtual|override|abstract] ReturnType Name(params):`
- **Static type member:** `[visibility] static action Name(params):` or `[visibility] static ReturnType Name(params):`
- Instance actions and methods receive `self` referring to the enclosing instance; `static` members do **not** have `self`.

### 4.3 Constructors & Destructors
- Constructors: `[visibility] constructor(params):`
- Destructors (on `type` only): `destructor():`

### 4.4 Fields & Properties
- **Field declaration:** `[visibility] [const|static] Type name [= expr]`
  - Default member visibility is `priv` when omitted.
  - `const` fields must be assigned inline or in every constructor.
- **Property declaration:**
  ```text
  pub prop int Count:
      get:
          return self._count
      priv set(int value):
          self._count = value
  ```
  Or concise auto-accessor form:
  ```text
  pub prop int Count:
      get
      priv set
  ```

### 4.5 Parameters & Return Statements
- Parameters are comma-separated `Type name` pairs: `(int a, string label)`.
- `return expr` returns a value from a value-returning function/method and is required on all reachable paths.
- `return` (without an expression) exits early from an `action`, `constructor`, or `destructor`. Returning a value from an `action` is an error (`QM4008`).

---

## 5. Visibility Rules

| Construct | Explicit Modifiers | Default when Omitted |
|---|---|---|
| Global function (`action` / `<Type> Name`) | *(implicitly `pub`)* | `pub` |
| Top-level `type`, `valtype`, `enum`, `contract`, `exception` | `pub`, `priv`, `internal` | `internal` |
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

## 7. Type System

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
| `object` | Root reference base type |

### 7.2 Arrays, Generics & Runtime Type Queries
- **Array type:** `T[]` (one-dimensional zero-indexed array).
- **Array allocation / literal:** `new int[10]` or `[1, 2, 3]`.
- **Array indexing:** `arr[index]`.
- **Object construction:** `Bar()` or `new Bar(args)` (calls matching constructor; `Bar()` is idiomatic shorthand, `new` is optional/explicit).
- **Type inspection & casts:** `typeof(T)`, `expr is Type` (returns `bool`), `expr as Type` (checked cast).

---

## 8. Expressions & Operator Precedence

From **highest** to **lowest** precedence:

| Precedence | Category | Operators | Associativity |
|---|---|---|---|
| 1 | Primary | literals, identifiers, `self`, `(expr)`, `typeof(T)`, `[...]` | — |
| 2 | Postfix | `expr.member`, `expr(args)`, `expr[idx]`, `expr++`, `expr--` | Left-to-right |
| 3 | Type ops | `expr as Type`, `expr is Type` | Left-to-right |
| 4 | Unary | `+x`, `-x`, `!x`, `~x`, `++x`, `--x` | Right-to-left |
| 5 | Multiplicative | `*`, `/`, `%` | Left-to-right |
| 6 | Additive | `+`, `-` | Left-to-right |
| 7 | Shift | `<<`, `>>`, `>>>` | Left-to-right |
| 8 | Relational | `<`, `<=`, `>`, `>=` | Left-to-right |
| 9 | Equality | `==`, `!=` | Left-to-right |
| 10 | Bitwise AND | `&` | Left-to-right |
| 11 | Bitwise XOR | `^` | Left-to-right |
| 12 | Bitwise OR | `|` | Left-to-right |
| 13 | Logical AND | `&&` | Left-to-right (short-circuit) |
| 14 | Logical OR | `||` | Left-to-right (short-circuit) |
| 15 | Null-coalescing | `??` | Right-to-left |
| 16 | Conditional | `cond ? a : b` | Right-to-left |
| 17 | Assignment | `=`, `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `|=`, `^=`, `<<=`, `>>=` | Right-to-left |

---

## 9. Control-Flow Syntax

### 9.1 Conditionals
```text
if x > 0:
    print("positive")
elif x == 0:
    print("zero")
else:
    print("negative")
```

### 9.2 Loops
```text
while count > 0:
    count -= 1

for item in items:
    print(item)

for i in 0..10:
    if i == 5:
        continue
    if i == 8:
        break
    print(i)
```

- `0..10` produces an exclusive upper-bound range `[0, 10)`. (`0..=10` may be used for inclusive `[0, 10]`.)

### 9.3 Exceptions
```text
try:
    RunTask()
catch (InvalidInputException err):
    print(err.reason)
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
| `QM3000–QM3999` | Binder & Scope | `QM3001` Duplicate declaration, `QM3002` Unresolved symbol/type, `QM3003` Circular inheritance, `QM3004` Conflicting visibility modifiers, `QM3005` Inaccessible member, `QM3010` Visibility modifier on global function, `QM3011` `self` used outside instance context |
| `QM4000–QM4999` | Type & Semantic | `QM4001` Type mismatch, `QM4002` Missing return value, `QM4005` `valtype` cannot inherit, `QM4008` `action` cannot return a value, `QM4012` Reassignment to `const` |
| `QM5000–QM5999` | Adapter / Boundary | `QM5001` Unsupported feature at backend boundary |

Each diagnostic carries:
- `code`: stable `QMxxxx` identifier
- `severity`: `Error` | `Warning` | `Info`
- `span`: `{ file, startLine, startColumn, endLine, endColumn, startOffset, endOffset }` (1-based line/column for presentation, UTF-8 byte offsets internally)
- `message`: user-facing Qumulus explanation (never exposing internal QLR/QIC/Qucif symbols)
- `relatedLocations`: optional secondary spans (e.g., prior declaration site)
