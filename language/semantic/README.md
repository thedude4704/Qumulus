# Qumulus Semantic Analysis

Semantic analysis is part of the public C++ binder in `language/src/Binder.cpp`.
Its language-version and feature registry is exposed by
`qumulus/LanguageVersion.hpp`; Qumulus 1.0 is the only supported version and
the registry assigns every currently specified feature to that version.

The binder reports actionable source diagnostics for declaration and type
resolution, static/instance context, inheritance, runtime binding metadata,
operator declarations, and supported control-flow rules. It does not expose
private compiler details through diagnostics.

Semantic checks are extended alongside the language specification and focused
tests; the binder does not silently treat an unresolved name as a valid
runtime operation.
