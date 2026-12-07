# Contributing to Qumulus

Thank you for your interest in contributing to **Qumulus**!

## Project Status

Qumulus is currently in **Phase 0 (Project Setup Only)**. Language specification (Phase 1) and frontend implementation (Phase 2+) have not yet begun. Before proposing syntax or implementation changes, please review:

- [docs/LANGUAGE.md](docs/LANGUAGE.md)
- [docs/SYNTAX.md](docs/SYNTAX.md)
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)

## Intellectual Property & Security Rules

Qumulus has a strict boundary between public frontend components and private compilation/runtime infrastructure:

1. **Never submit proprietary files or details:** Do not commit or reference proprietary source code, binaries, private headers, internal compiler/runtime symbols, credentials, API keys, or internal machine paths belonging to Quartzen, Qucif, QLR, QIC, or the private LLVM backend.
2. **Explicit exclusion:** QLR, QIC, LLVM backend integration, Qucif frontend, and Quartzen runtime are proprietary components and are **not** licensed or distributed through the Qumulus repository.
3. **Keep public interfaces clean:** Public AST, Binder, and adapter contracts must remain independent and must not expose proprietary internals.

## Development Guidelines

- Follow the phased roadmap; do not skip specification or implement unapproved syntax silently.
- Document new syntax decisions in `docs/SYNTAX.md` and `docs/LANGUAGE.md` before writing parser code.
- Ensure no secrets (`.env`, tokens, keys) or build binaries are staged before opening a pull request.

## License

By contributing to this repository, you agree that your public contributions will be licensed under the [MIT License](LICENSE).
