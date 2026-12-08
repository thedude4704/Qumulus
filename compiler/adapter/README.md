# Compiler Adapter Contract

`CompilerAdapter.hpp` defines the public Phase 4 boundary. It accepts source
files and public compile options, invokes parsing and binding, then passes a
successful `BoundCompilation` to a `CompilerBackend` implementation.

The backend receives only Qumulus-owned semantic types. It returns an output
path and Qumulus diagnostics. A backend is never invoked when parsing or
binding reports errors.

Runtime declarations expose a stable Qumulus identifier through
`ImplementedAttribute(string fullMethodName)`. Identifiers name public Qumulus
standard-library declarations, for example
`Qumulus.Standard.Core.Object.ToString()`. The private backend owns the mapping
from those identifiers to runtime implementations.

This directory must not contain proprietary compiler headers, binaries,
project-manifest formats, QLR/QIC internals, native runtime symbol names, or
LLVM lowering code.

The public contract is implemented; the private production backend and
end-to-end native compilation remain separate Phase 4 integration work.
The adapter also rejects backend results that report failure without an error
diagnostic or success without an output path.
