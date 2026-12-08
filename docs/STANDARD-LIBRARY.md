# Qumulus.Standard — Standard Library Specification

> **Status:** Phase 1 Specification Complete — Defines the public `Qumulus.Standard` library surface using `runtime` and `extern` declarations. Actual runtime binding occurs across the private adapter boundary in Phase 4.

---

## 1. Design Principle

`Qumulus.Standard` is the public standard library contract for Qumulus. It mirrors the core capabilities exposed by the underlying managed runtime without exposing any proprietary runtime headers, native C++ symbols, or internal package namespaces.

- Declarations marked **`runtime`** have no Qumulus body and carry an
  `@Implemented("Qumulus.Standard....")` identifier. This public identifier is
  the stable standard-library method identity; the private compiler adapter
  maps it to the actual runtime implementation.
- Declarations marked **`extern`** (optionally annotated with `@SymbolImport(...)`) bind to native C-ABI symbols.
- Thin convenience wrappers (such as global `Print(...)` / `PrintLine(...)` prelude functions) are implemented directly in Qumulus on top of `runtime` primitives.

---

## 2. Unit Hierarchy

| Unit | Declaration File | Contents |
|---|---|---|
| `Qumulus.Standard.Core` | [Core.qm](../standard/Qumulus.Standard/Core.qm) | `Object`, `ValueType`, `Exception`, `SystemException`, `NullReferenceException`, `Attribute`, `SymbolKind`, `Modifier`, `CanBeUsedOnAttribute`, `RequiresModifierAttribute` |
| `Qumulus.Standard.IO` | [IO.qm](../standard/Qumulus.Standard/IO.qm) | `Console` (`Write`, `WriteLine`), global prelude `Print` and `PrintLine` |
| `Qumulus.Standard.Reflection` | [Reflection.qm](../standard/Qumulus.Standard/Reflection.qm) | `Type`, `MethodInfo`, `ConstructorInfo`, `FieldInfo`, `PropertyInfo` |
| `Qumulus.Standard.Memory` | [Memory.qm](../standard/Qumulus.Standard/Memory.qm) | `NativeMemory` (`Alloc`, `AllocZeroed`, `Realloc`, `Free`, `Copy`, `Clear`) |
| `Qumulus.Standard.Interop` | [Interop.qm](../standard/Qumulus.Standard/Interop.qm) | `LibraryKind`, `CallingConvention`, `SymbolImportAttribute` |

---

## 3. Implicit Prelude Rules

Every Qumulus compilation unit automatically has access to:
1. Primitive keywords (`bool`, `byte`, `sbyte`, `short`, `ushort`, `int`, `uint`, `long`, `ulong`, `float`, `double`, `char`, `string`, `object`).
2. Core base types from `Qumulus.Standard.Core` (`Object`, `ValueType`, `Exception`, `Attribute`).
3. Global console helpers `Print(...)` and `PrintLine(...)` from `Qumulus.Standard.IO`.

Additional sub-units (`Qumulus.Standard.Reflection`, `Qumulus.Standard.Memory`, `Qumulus.Standard.Interop`) are imported explicitly via `import`.

`ImplementedAttribute(string fullMethodName)` is declared in
`Qumulus.Standard.Core`. Its value identifies a public Qumulus standard-library
member, including its parameter types when overloads exist. It must not contain
or expose proprietary runtime symbols.
