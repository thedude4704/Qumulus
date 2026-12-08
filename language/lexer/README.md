# Qumulus Lexer

The token rules are defined in [QumulusLexer.g4](../grammar/QumulusLexer.g4) and generated with ANTLR for C++.

`language/src/Frontend.cpp` wraps the generated lexer with an indentation-aware token source. It emits logical newline, indent, and dedent tokens, suppresses newlines inside delimiters, and records lexical/indentation diagnostics. Comments remain available as trivia tokens.
