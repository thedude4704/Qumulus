# Qumulus Grammar

- [QumulusLexer.g4](QumulusLexer.g4) and [QumulusParser.g4](QumulusParser.g4) are the ANTLR source grammars used to generate the C++ lexer and parser.
- [qumulus.ebnf](qumulus.ebnf) remains the readable language-design reference.
- [docs/GRAMMAR.md](../../docs/GRAMMAR.md) and [docs/LANGUAGE.md](../../docs/LANGUAGE.md) describe the public syntax.

The root CMake project generates ANTLR C++ sources under the build directory; generated files are not maintained by hand or committed.
