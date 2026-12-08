#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace qumulus
{

struct SourcePosition
{
    std::size_t line = 1;
    std::size_t column = 1;
    std::size_t offset = 0;
};

struct SourceSpan
{
    std::string file;
    SourcePosition start;
    SourcePosition end;
};

enum class DiagnosticSeverity
{
    Error,
    Warning,
    Info
};

struct Diagnostic
{
    std::string code;
    DiagnosticSeverity severity = DiagnosticSeverity::Error;
    std::string message;
    SourceSpan span;
};

enum class TokenKind
{
    Identifier,
    Keyword,
    IntegerLiteral,
    FloatLiteral,
    StringLiteral,
    CharacterLiteral,
    Comment,
    Symbol,
    Newline,
    Indent,
    Dedent,
    EndOfFile,
    Invalid
};

struct Token
{
    TokenKind kind = TokenKind::EndOfFile;
    std::string text;
    SourceSpan span;
};

struct LexResult
{
    std::vector<Token> tokens;
    std::vector<Diagnostic> diagnostics;
};

struct SyntaxNode
{
    std::string kind;
    std::string value;
    SourceSpan span;
    std::vector<SyntaxNode> children;
};

struct CompilationUnit
{
    SyntaxNode root;
};

struct SyntaxResult
{
    CompilationUnit unit;
    std::vector<Token> tokens;
    std::vector<Diagnostic> diagnostics;

    [[nodiscard]] bool HasErrors() const noexcept;
};

[[nodiscard]] LexResult Lex(
    std::string file,
    std::string_view source);

[[nodiscard]] SyntaxResult ParseSource(
    std::string file,
    std::string_view source);

} // namespace qumulus
