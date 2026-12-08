# Qumulus Syntax Tree

Phase 2 exposes a compiler-owned `SyntaxNode` tree from the generated ANTLR parse tree. Nodes identify their grammar rule, retain terminal values, and carry file, line, column, and UTF-8 byte-offset spans.

The tree is independent of ANTLR types at the public API boundary. Phase 3 can build resolved symbols and typed semantic structures without changing the generated parser interface.
