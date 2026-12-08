# Qumulus Parser

The parser rules are defined in [QumulusParser.g4](../grammar/QumulusParser.g4), using the token vocabulary from `QumulusLexer.g4`. CMake generates the C++ parser and visitor interfaces from both grammars.

The frontend exposes a grammar-shaped syntax tree with source spans and maps ANTLR syntax errors to the public `QM2xxx` diagnostic range. Binding and semantic analysis remain Phase 3 work.
