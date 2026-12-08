# Qumulus Syntax Reference (Phase 1.1)

> **Status:** Phase 1 Specification Complete — Authoritative syntax reference for Qumulus 1.0 before Phase 2 parser implementation.

---

## 1. Hello World & Global Functions

Global functions live directly under `unit` scope. They are **implicitly public**, **always static**, and have **no `self` context**. Void global functions use `action`; value-returning global functions specify the return type before the function name. Primitive types are lowercase keywords (`int`, `float`, `bool`, `string`, etc.), while user-defined types and function/method identifiers use **PascalCase**.

```text
unit Main

int Add(int a, int b):
    return a + b

action Main():
    sum := Add(10, 20)
    PrintLine(sum)
```

---

## 2. Compilation Units & Imports

Every `.qm` file begins with a `unit` declaration. Direct dependencies are declared with `import`:

```text
unit App.Core

import Qumulus.Standard.IO
import Geometry.Shapes as Shapes

unit InternalHelpers:
    int Double(int x):
        return x * 2
```

---

## 3. Reference Types (`type`) & Inheritance

`type` declares a class-like reference type. Members default to `priv`; use `pub` to export them.

```text
unit Geometry

pub abstract type Shape:
    pub string label

    pub constructor(string label):
        self.label = label

    pub virtual action Describe():
        PrintLine(self.label)

    pub abstract float Area()

pub type Circle inherits Shape:
    pub float radius

    pub constructor(string label, float radius):
        base(label)
        self.radius = radius

    pub override action Describe():
        base.Describe()
        PrintLine(self.radius)

    pub override float Area():
        return 3.14159f * self.radius * self.radius
```

### Properties & Static Members

```text
pub type Counter:
    priv int _value = 0

    pub prop int Value:
        get:
            return self._value
        priv set(int v):
            self._value = v

    pub action Increment():
        self._value += 1

    pub static Counter Zero():
        return Counter()
```

---

## 4. Value Types (`valt`)

`valt` declares a value type / struct with copy-by-value semantics (equivalent to Qucif `typeunit`). A `valt` cannot inherit from another type.

```text
unit Math

pub valt Vec2:
    pub float x = 0.0f
    pub float y = 0.0f

    pub constructor(float x, float y):
        self.x = x
        self.y = y

    pub float LengthSquared():
        return (self.x * self.x) + (self.y * self.y)

    pub static Vec2 operator +(Vec2 a, Vec2 b):
        return Vec2(a.x + b.x, a.y + b.y)
```

---

## 5. Runtime (`runtime`) & Native (`extern`) Declarations

- **`runtime`** declares a member implemented by the runtime (equivalent to Qucif `implemented`).
- **`extern`** declares a link-time C-ABI symbol (equivalent to Qucif `native`).

```text
unit HostBindings

import Qumulus.Standard.Interop

pub static type HostConsole:
    pub runtime static action WriteLine(string text)

    #SymbolImport(LibraryKind.SystemLibraries, "c", "puts")
    pub extern static int NativePuts(string text)
```

---

## 6. Enums, Contracts, Attributes & Exceptions

```text
unit Domain

pub enum Status:
    Pending = 0
    Active = 1
    Closed = 2

pub contract Serializable:
    string Serialize()

#CanBeUsedOn(SymbolKind.Type | SymbolKind.Method)
pub attribute TagAttribute(string label)

pub exception ValidationError:
    pub string field

    pub constructor(string field):
        self.field = field
```

---

## 7. Variables, Constants, and Operators

- **Declaration (`:=`):** introduces a new local variable (inferred or explicitly typed).
- **Assignment (`=`):** mutates an existing variable or field.

```text
unit Variables

action Demo():
    x := 3                # Inferred int
    int y := 10           # Explicitly typed int
    const pi := 3.14159   # Immutable constant

    x = x + y
    x += 2

    flag := (x > 10) && (y != 0)
    fallback := (null as string) ?? "default"
    label := flag ? "ok" : fallback
    PrintLine(label)
```

---

## 8. Arrays, Generics & Constraints

```text
unit Collections

pub type Box<T>:
    where T : Object
    pub T item

    pub constructor(T item):
        self.item = item

action Demo():
    nums := [10, 20, 30]
    buf := new int[4]
    buf[0] = nums[0]

    box := new Box<string>("Qumulus")
    PrintLine(box.item)
```

---

## 9. Control Flow, Error Handling & Unsafe Blocks

```text
unit Flow

int ClampPositive(int n):
    if n < 0:
        raise ValidationError("n")
    elif n == 0:
        return 0
    else:
        return n

action Loops():
    i := 0
    while i < 3:
        PrintLine(i)
        i++

    for k in 0..5:
        if k == 2:
            continue
        if k == 4:
            break
        PrintLine(k)

action SafeRun():
    try:
        res := ClampPositive(-1)
        PrintLine(res)
    catch (ValidationError err):
        PrintLine(err.field)
    finally:
        PrintLine("done")

unsafe action LowLevelDemo():
    buf := stackalloc int[4]
    buf[0] = 99
    PrintLine(buf[0])
```

---

## 10. Indentation & Empty Blocks

- Use **4 spaces** per indentation level; tabs are disallowed.
- Headers ending in `:` open an indented block.
- Use `pass` for an empty block:

```text
unit Markers

pub type EmptyMarker:
    pass

action NoOp():
    pass
```
