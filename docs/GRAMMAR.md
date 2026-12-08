# Qumulus Formal Grammar (Phase 1)

> **Status:** Phase 1 Specification — EBNF reference for the Phase 2 indentation-aware lexer and recursive-descent/parser implementation.

The full machine-readable grammar is maintained in [language/grammar/qumulus.ebnf](../language/grammar/qumulus.ebnf).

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
    = nested_unit_decl
    | type_decl
    | valtype_decl
    | enum_decl
    | contract_decl
    | exception_decl
    | global_function_decl ;

nested_unit_decl
    = "unit" , IDENT , ":" , NEWLINE , INDENT , { import_decl } , { top_level_decl } , DEDENT ;
```

### 2.1 Global Functions vs. Type Members

```ebnf
global_function_decl
    = ( "action" , IDENT , [ generic_params ] , "(" , [ param_list ] , ")" , ":" , block )
    | ( type_ref , IDENT , [ generic_params ] , "(" , [ param_list ] , ")" , ":" , block ) ;

type_decl
    = { type_modifier } , "type" , IDENT , [ generic_params ] ,
      [ "inherits" , type_ref ] ,
      [ "implements" , type_ref_list ] ,
      { where_clause } ,
      ":" , NEWLINE , INDENT , { type_member } , DEDENT ;

valtype_decl
    = [ visibility ] , "valtype" , IDENT , [ generic_params ] ,
      [ "implements" , type_ref_list ] ,
      { where_clause } ,
      ":" , NEWLINE , INDENT , { valtype_member } , DEDENT ;
```

Notice how `global_function_decl` enforces:
1. No visibility prefix (`pub` / `priv` / `internal`) — global functions are always implicitly public.
2. Void global functions use `action Name(...):`; value-returning global functions use `<Type> Name(...):`.
3. `type_decl` and `valtype_decl` have distinct rules (`valtype_decl` has no `inherits`, no `abstract`/`static`, and no `destructor`).

### 2.2 Blocks & Statements

```ebnf
block
    = NEWLINE , INDENT , { statement } , DEDENT ;

statement
    = pass_stmt
    | var_decl_stmt
    | return_stmt
    | if_stmt
    | while_stmt
    | for_stmt
    | break_stmt
    | continue_stmt
    | try_stmt
    | raise_stmt
    | expr_stmt ;
```

For the complete production rules (properties, constructors, operators, expressions, operator precedence, generics, and type references), see [language/grammar/qumulus.ebnf](../language/grammar/qumulus.ebnf).
