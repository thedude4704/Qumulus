# Qumulus Syntax Notes

> **Status:** Phase 0 (Setup Only) — Contains established syntax examples and unresolved grammar questions for **Phase 1**. No lexer or parser has been implemented.

## 1. Established Syntax Examples

### 1.1 Compilation Unit

```text
unit Main
```

### 1.2 Class Declaration with Public Instance Action

```text
unit Main

type Bar:
    pub action Foo():
        x := 3
        print(x)
```

### 1.3 Value Type Declaration

```text
unit Main

valtype X:
    ...
```

### 1.4 Conceptual Global Function Example

> **Note:** The exact global function syntax (`func` vs leading return type) is illustrative and awaits Phase 1 ratification.

```text
unit Main

Int Add(Int a, Int b):
    return a + b

func main():
    print(Add(10, 20))
```

## 2. Indentation Conventions

- Blocks and declaration bodies are introduced by a colon (`:`) followed by an indented block.
- Indentation establishes nesting structure (Python-style `INDENT` / `DEDENT` lexical tokens are anticipated, to be formalized in Phase 1).
- Standard indentation width (e.g., 4 spaces, tab policy, mixed-whitespace rejection) will be specified in Phase 1.

## 3. Declaration Conventions

- `unit <Name>` appears at the start of a compilation unit.
- `type <Name>:` declares a class-like type.
- `valtype <Name>:` declares a value type.
- `pub` precedes member declarations to grant public visibility.
- `action <Name>(...):` declares an instance member function inside a `type` (or `valtype`, pending Phase 1).
- `:=` represents the demonstrated local variable declaration and initialization syntax.

## 4. Unresolved Grammar Questions (Phase 1 Scope)

1. **Global function syntax:** Should all global functions use `func Name(params) -> ReturnType:` or `<ReturnType> Name(params):` or support both (e.g., `func` for void)?
2. **Fields & properties:** How are fields declared inside `type` and `valtype`? Is `pub x: Int` or `Int x` or `x := 0` used?
3. **Assignment vs declaration:** How is reassignment (`x = 5`) distinguished from declaration (`x := 5`)? How are constants declared?
4. **Type annotations on variables:** What is the explicit type annotation syntax (e.g., `x: Int = 5` vs `Int x := 5`)?
5. **Comments & docstrings:** Single-line (`#` or `//`) and multi-line comment tokens.
6. **Expressions & operators:** Full operator list, logical operators (`&&`/`||` vs `and`/`or`), casting, and object allocation (`alloc` vs constructor call syntax).
7. **Semicolons & line continuations:** Whether single-line statements ever allow semicolons, and how multi-line expressions work with indentation rules.
8. **Built-in I/O & core library:** Whether `print(...)` is a built-in function, standard library global function, or intrinsic.
