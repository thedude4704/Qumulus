# Problem Statement --- Qumulus Programming Language & Ecosystem

**Project:** Qumulus\
**Initiative:** Open-source programming language

## 1. Problem Definition

Modern programming languages often require developers to make trade-offs
between simplicity, expressiveness, execution performance, and
accessibility.

Languages such as Python offer approachable syntax and rapid
development, but commonly rely on interpreted execution or additional
compilation infrastructure to achieve native performance. Conversely,
languages designed primarily around low-level performance can introduce
substantial complexity, making them harder to learn, write, and
maintain.

AI-assisted software development introduces another challenge. Although
AI coding tools can generate code rapidly, complicated syntax,
inconsistent conventions, and excessive boilerplate can make code
generation, understanding, and maintenance more difficult.

There is an opportunity to develop a language that combines the
simplicity of high-level programming with the capabilities of a
sophisticated native compiler.

**Qumulus aims to address this gap by providing an open-source,
Python-like programming language experience with concise syntax,
expressive language constructs, and native compilation capabilities,
powered by the underlying Qucif compiler ecosystem.**

## 2. Core Problems to Solve

1.  **Syntax complexity:** Reduce unnecessary syntactic complexity and
    boilerplate while retaining expressive programming capabilities.
2.  **Performance limitations:** Provide access to native compilation
    rather than relying exclusively on conventional interpreted
    execution.
3.  **AI compatibility:** Establish predictable, consistent, and concise
    syntax that is easier for AI coding assistants to generate,
    understand, and maintain.
4.  **Developer accessibility:** Make programming approachable without
    sacrificing advanced language capabilities.
5.  **Language expressiveness:** Support modern programming constructs,
    including types, structures, functions, visibility controls, and
    modular organization.
6.  **Compiler infrastructure:** Provide sophisticated compilation
    capabilities through the Qucif compiler ecosystem, including QLR,
    QIC, and suitable compilation backends, without requiring developers
    to understand those internals.
7.  **Open-source accessibility:** Make the language frontend,
    documentation, examples, and developer-facing ecosystem publicly
    accessible.
8.  **Interactive development:** Provide an accessible online playground
    where developers can experiment with Qumulus, write programs, and
    explore its syntax.
9.  **Extensibility:** Establish a language foundation capable of
    evolving with additional language features, compiler improvements,
    and ecosystem tooling.

## 3. Proposed Technical Direction

Qumulus separates its publicly accessible language experience from the
underlying compiler implementation.

``` text
                 Qumulus Source Code
            Simple, concise, Python-like syntax
                          |
                          v
                Public Qumulus Frontend
          Syntax · Language Definitions · Binder
                          |
                          v
             Qucif Compiler Infrastructure
                    QLR · QIC · IR
                          |
                          v
              Compilation Backend & Runtime
             LLVM / Native Code Generation / JIT
                          |
                          v
                Native Program Execution
```

The public Qumulus frontend defines the language experience and
translates Qumulus constructs into the representations expected by the
Qucif infrastructure. Qucif handles the deeper compiler
responsibilities, including intermediate representation processing and
backend integration.

The exact backend and execution path may vary by target platform and
deployment model.

### Language design example

Qumulus aims to keep everyday programming concise and readable.

``` python
unit Main

pub action main():
    x := 3
    print(x)
```

Illustrative language constructs:

  Construct      Intended purpose
  -------------- -------------------------------------
  `unit`         Defines a compilation unit
  `type`         Defines a class or reference type
  `valtype`      Defines a value type or structure
  `pub action`   Declares a public function
  `:=`           Declares and initializes a variable
  `print()`      Provides output functionality

Global functions are intended to be implicitly public and static,
without an implicit `this` reference.

## 4. Ecosystem & Developer Experience

Qumulus is intended to provide a complete developer-facing ecosystem
rather than just a language specification.

Its proposed ecosystem includes:

-   **Qumulus Language:** Publicly accessible language syntax and
    specification.
-   **Qumulus Frontend:** Public language-facing frontend and Binder.
-   **Documentation:** Comprehensive language documentation and
    tutorials.
-   **Examples:** Practical programs demonstrating language features.
-   **Online Playground:** Browser-based coding and experimentation
    environment.
-   **Language Tooling:** Developer-oriented language services and code
    intelligence.
-   **Compiler Integration:** Connection to the underlying Qucif
    compilation infrastructure.

### Online Playground

The playground is intended to provide an accessible entry point for
developers to experiment with Qumulus without requiring a complete local
development environment.

The planned frontend may use React, TypeScript, and Monaco Editor, with
Vercel hosting the public playground. The proprietary compiler
infrastructure should remain server-side and should not be exposed in
the public GitHub repository or browser.

## 5. Primary Objective

The ultimate objective is to establish Qumulus as an open-source,
developer-friendly programming language that bridges the gap between
high-level language simplicity and native compilation capabilities.

Qumulus aims to deliver:

-   Python-like readability and accessibility.
-   Concise and consistent language syntax.
-   AI-friendly programming conventions.
-   Native compilation capabilities.
-   Modern type-system and language features.
-   A publicly accessible language ecosystem.
-   An interactive online development experience.
-   A sophisticated compiler foundation powered by Qucif.

## 6. Expected Outcome

A complete Qumulus ecosystem consisting of:

-   **Qumulus Language:** A simple, expressive, modern programming
    language.
-   **Qumulus Frontend:** Public language definitions, syntax, and
    Binder.
-   **Compiler Integration:** Connection to Qucif's compiler
    infrastructure.
-   **Documentation:** Official language documentation and learning
    resources.
-   **Playground:** An online interactive programming environment.
-   **Examples:** Open-source demonstration projects.
-   **Community:** An accessible open-source project that developers can
    explore, contribute to, and extend.

## 7. Central Problem Statement

Qumulus seeks to address the divide between high-level programming
simplicity and native execution performance by introducing an
accessible, Python-like, AI-friendly programming language backed by a
sophisticated native compiler infrastructure.

By separating the public language experience from the complexities of
its underlying compiler, Qumulus aims to make powerful compilation
technology accessible to developers through intuitive syntax,
comprehensive tooling, open-source resources, and an interactive
programming environment.

**The goal is not simply to create another Python alternative, but to
make native programming more approachable, expressive, and accessible to
both human developers and AI-assisted development systems.**

## Relationship Between Qucif and Qumulus

-   **Qucif:** The underlying compiler technology and infrastructure.
-   **Qumulus:** The developer-facing programming language built upon
    that infrastructure.

**Qucif provides the machinery; Qumulus provides the programming
experience.**
