# Qumulus Syntax Reference (Phase 1)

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
    print(sum)
```

---

## 2. Compilation Units & Imports

Every `.qm` file begins with a `unit` declaration. Direct dependencies are declared with `import`:

```text
unit App.Core

import Std.IO
import Geometry.Shapes as Shapes

unit InternalHelpers:
    int Double(int x):
        return x * 2
```

---

## 3. Reference Types (`type`)

`type` declares a class-like reference type. Members default to `priv`; use `pub` to export them.

```text
unit Geometry

pub type Shape:
    pub string label

    pub constructor(string label):
        self.label = label

    pub virtual action Describe():
        print(self.label)

pub type Circle inherits Shape:
    pub float radius

    pub constructor(string label, float radius):
        self.label = label
        self.radius = radius

    pub override action Describe():
        print(self.label)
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

## 4. Value Types (`valtype`)

`valtype` declares a value type / struct with copy-by-value semantics. A `valtype` cannot inherit from another type.

```text
unit Math

pub valtype Vec2:
    pub float x = 0.0f
    pub float y = 0.0f

    pub constructor(float x, float y):
        self.x = x
        self.y = y

    pub float LengthSquared():
        return (self.x * self.x) + (self.y * self.y)
```

---

## 5. Enums, Contracts, and Exceptions

```text
unit Domain

pub enum Status:
    Pending = 0
    Active = 1
    Closed = 2

pub contract Serializable:
    string Serialize()

pub exception ValidationError:
    pub string field

    pub constructor(string field):
        self.field = field
```

---

## 6. Variables, Constants, and Operators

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
    print(label)
```

---

## 7. Arrays & Generics

```text
unit Collections

pub type Box<T>:
    pub T item

    pub constructor(T item):
        self.item = item

action Demo():
    nums := [10, 20, 30]
    buf := new int[4]
    buf[0] = nums[0]

    box := new Box<int>(42)
    print(box.item)
```

---

## 8. Control Flow & Error Handling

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
        print(i)
        i++

    for k in 0..5:
        if k == 2:
            continue
        if k == 4:
            break
        print(k)

action SafeRun():
    try:
        res := ClampPositive(-1)
        print(res)
    catch (ValidationError err):
        print(err.field)
    finally:
        print("done")
```

---

## 9. Indentation & Empty Blocks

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
