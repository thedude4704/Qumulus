# Qumulus Tests

The C++ frontend tests cover generated ANTLR parsing, AST creation, indentation diagnostics, required unit declarations, and UTF-8 byte-based source offsets.

Requirements: CMake 3.24+, Java 11+, and a C++17 compiler. The first configure downloads the pinned ANTLR tool and C++ runtime.

Run them from the repository root:

```text
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```
