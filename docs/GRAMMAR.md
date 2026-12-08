# Qumulus Formal Grammar (Phase 1.1)

> **Status:** Phase 2 C++ frontend complete. The authoritative ANTLR grammars are [QumulusLexer.g4](../language/grammar/QumulusLexer.g4) and [QumulusParser.g4](../language/grammar/QumulusParser.g4); CMake generates the C++ lexer and parser from them.

The language design is summarized in [language/grammar/qumulus.ebnf](../language/grammar/qumulus.ebnf); the `.g4` files are the parser-generation source of truth.

## 1. Lexical Tokens Overview

| Token | Definition / Rule |
|---|---|
| `NEWLINE` | Logical line break outside `()`, `[]`, `{}` |
| `INDENT` | Increase in leading space indentation at start of logical line |
| `DEDENT` | Decrease in leading space indentation matching an earlier stack level |
| `IDENT` | `[A-Za-z_][A-Za-z0-9_]*` (excluding keywords) |
| `INT_LIT` | Decimal, `0x` hex, or `0b` binary integer with optional `L`/`U`/`UL` suffix |
| `FLOAT_LIT` | Floating-point literal with decimal point and/or exponent and optional `f`/`d` |
| `STRING_LIT` | `"..."` single-line or `"""..."""` multi-line string |
| `CHAR_LIT` | `'...'` character literal |
| `COLON_ASSIGN` | `:=` |
| `RANGE_EXCL` / `RANGE_INCL` | `..` / `..=` |

## 2. Structural Grammar Summary

```ebnf
compilation_unit
    = { NEWLINE } , unit_header , { import_decl } , { top_level_decl } , EOF ;

unit_header
    = "unit" , qualified_name , NEWLINE ;

import_decl
    = "import" , qualified_name , [ "as" , IDENT ] , NEWLINE ;

top_level_decl
    = { attribute_app } ,
      ( nested_unit_decl
      | type_decl
      | valt_decl
      | enum_decl
      | contract_decl
      | exception_decl
      | attribute_decl
      | global_function_decl ) ;
```

### 2.1 `type` vs. `valt` vs. Global Functions

```ebnf
global_function_decl
    = ( "action" , IDENT , [ generic_params ] , "(" , [ param_list ] , ")" , ":" , block )
    | ( type_ref , IDENT , [ generic_params ] , "(" , [ param_list ] , ")" , ":" , block ) ;

type_decl
    = { type_modifier } , "type" , IDENT , [ generic_params ] ,
      [ "inherits" , type_ref ] ,
      [ "implements" , type_ref_list ] ,
      ":" , NEWLINE , INDENT , { where_clause } , { type_member } , DEDENT ;

valt_decl
    = [ visibility ] , "valt" , IDENT , [ generic_params ] ,
      [ "implements" , type_ref_list ] ,
      ":" , NEWLINE , INDENT , { where_clause } , { valt_member } , DEDENT ;
```

Notice how the grammar enforces:
1. No visibility prefix (`pub` / `priv` / `internal`) on `global_function_decl` — global functions are always implicitly public.
2. Void global functions use `action Name(...):`; value-returning global functions use `<Type> Name(...):`.
3. `type_decl` (class) and `valt_decl` (value type / `typeunit`) have distinct rules (`valt_decl` has no `inherits`, no `abstract`/`static`, and no `destructor`).
4. `runtime` (Qucif `implemented`) and `extern` (Qucif `native`) members terminate their header with `NEWLINE` (bodyless).

For the complete production rules (attributes, properties, constructors, operators, conversions, unsafe/pin/stackalloc, expressions, and operator precedence), see [language/grammar/qumulus.ebnf](../language/grammar/qumulus.ebnf).
