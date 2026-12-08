# Qumulus Binder

The public C++ binder consumes the generated frontend's syntax trees and builds a
qualified symbol model for Qumulus 1.0.

## Current semantic checks

- Language-version and feature-registry validation.
- Unit imports, declaration uniqueness, parameter uniqueness, and type lookup.
- Type, value-type, enum, contract, exception, attribute, member, and global
  function symbols.
- Instance versus static context checks for `self` and `base`.
- Inheritance-cycle, `override`, static-type, operator-arity, and basic
  return/control-flow checks.
- Validation and extraction of `ImplementedAttribute` identifiers on
  runtime-backed declarations.

Use `qumulus::Bind` from `qumulus/Binder.hpp`. Diagnostics use stable `QMxxxx`
codes and carry the original UTF-8 source spans.

The binder deliberately returns a semantic model without exposing any backend
or runtime implementation types. Backend lowering belongs behind
`compiler/adapter/CompilerAdapter.hpp`.
