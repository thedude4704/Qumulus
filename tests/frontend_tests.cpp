#include <qumulus/Frontend.hpp>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{

bool HasDiagnostic(const std::vector<qumulus::Diagnostic>& diagnostics, const std::string& code)
{
    return std::any_of(
        diagnostics.begin(),
        diagnostics.end(),
        [&code](const qumulus::Diagnostic& diagnostic)
        {
            return diagnostic.code == code;
        });
}

void PrintDiagnostics(const std::vector<qumulus::Diagnostic>& diagnostics)
{
    for (const auto& diagnostic : diagnostics)
    {
        std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
    }
}

void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void TestGeneratedParserAndAst()
{
    const std::string source =
        "unit Demo\n"
        "@Sample(3)\n"
        "pub type Number:\n"
        "    pub int value\n"
        "    pub constructor(int value):\n"
        "        self.value = value\n"
        "    pub static Number operator +(Number left, Number right):\n"
        "        return Number(left.value + right.value)\n"
        "pub type Box<T>:\n"
        "    pass\n"
        "pub type Nested:\n"
        "    Box<Box<int>> value\n"
        "action Compare(int left, int right):\n"
        "    equal := left == right\n"
        "    different := left != right\n"
        "    ordered := left <= right && right >= left\n"
        "action Multiline():\n"
        "    value := (\n"
        "        1 +\n"
        "        2\n"
        "    )\n";
    const auto result = qumulus::ParseSource("valid.qm", source);
    Require(!result.HasErrors(), "valid declarations and operator syntax must parse");
    Require(result.unit.root.kind == "compilationUnit", "parse result must contain an AST root");
    Require(
        std::any_of(
            result.tokens.begin(),
            result.tokens.end(),
            [](const qumulus::Token& token)
            {
                return token.kind == qumulus::TokenKind::Indent;
            }),
        "indentation must be represented by generated-parser input tokens");
}

void TestDiagnosticsAndUtf8Offsets()
{
    const auto missingUnit = qumulus::ParseSource("missing.qm", "type Broken:\n    pass\n");
    Require(HasDiagnostic(missingUnit.diagnostics, "QM2004"), "missing unit must use QM2004");

    const auto tab = qumulus::Lex("tab.qm", "unit Demo\n\ttype Broken:\n");
    Require(HasDiagnostic(tab.diagnostics, "QM1002"), "leading tabs must use QM1002");

    const std::string source =
        "unit Demo\n"
        "# comment é\n"
        "action Main():\n"
        "    Print(\"é\")\n";
    const auto result = qumulus::ParseSource("utf8.qm", source);
    Require(!result.HasErrors(), "UTF-8 string literal must parse");
    const auto literal = std::find_if(
        result.tokens.begin(),
        result.tokens.end(),
        [](const qumulus::Token& token)
        {
            return token.kind == qumulus::TokenKind::StringLiteral;
        });
    Require(literal != result.tokens.end(), "string token must be exposed");
    const auto expectedOffset = source.find("\"é\"");
    Require(literal->span.start.offset == expectedOffset, "token start offset must be UTF-8 byte-based");
    Require(literal->span.end.offset == expectedOffset + 4, "token end offset must be UTF-8 byte-based");
    Require(
        std::any_of(
            result.tokens.begin(),
            result.tokens.end(),
            [](const qumulus::Token& token)
            {
                return token.kind == qumulus::TokenKind::Comment;
            }),
        "comments must be retained as trivia tokens");

    const auto invalidEscape = qumulus::Lex(
        "escape.qm",
        "unit Demo\naction Main():\n    Print(\"bad\\q\")\n");
    Require(
        HasDiagnostic(invalidEscape.diagnostics, "QM1001"),
        "invalid escape sequences must use QM1001");

    const auto unterminated = qumulus::Lex(
        "unterminated.qm",
        "unit Demo\naction Main():\n    Print(\"unfinished\n");
    Require(
        HasDiagnostic(unterminated.diagnostics, "QM1004"),
        "unterminated strings must use QM1004");
}

void TestInconsistentDedent()
{
    const auto result = qumulus::Lex(
        "indent.qm",
        "unit Demo\n"
        "type First:\n"
        "    pass\n"
        "  type Second:\n");
    Require(
        HasDiagnostic(result.diagnostics, "QM1003"),
        "inconsistent dedentation must use QM1003");
}

void TestParserDiagnostics()
{
    const auto missingColon = qumulus::ParseSource(
        "colon.qm",
        "unit Demo\naction Main()\n    pass\n");
    if (!HasDiagnostic(missingColon.diagnostics, "QM2002"))
        PrintDiagnostics(missingColon.diagnostics);
    Require(
        HasDiagnostic(missingColon.diagnostics, "QM2002"),
        "missing block colons must use QM2002");

    const auto missingIndent = qumulus::ParseSource(
        "block.qm",
        "unit Demo\naction Main():\npass\n");
    if (!HasDiagnostic(missingIndent.diagnostics, "QM2003"))
        PrintDiagnostics(missingIndent.diagnostics);
    Require(
        HasDiagnostic(missingIndent.diagnostics, "QM2003"),
        "missing indented blocks must use QM2003");
}

void TestRepositoryExamples()
{
    const auto repositoryRoot = std::filesystem::path(QUMULUS_REPOSITORY_ROOT);
    const std::filesystem::path sourceDirectories[] = {
        repositoryRoot / "examples",
        repositoryRoot / "standard" / "Qumulus.Standard"};
    for (const auto& directory : sourceDirectories)
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(directory))
        {
            if (!entry.is_regular_file() || entry.path().extension() != ".qm")
                continue;

            std::ifstream input(entry.path(), std::ios::binary);
            Require(input.good(), "repository source file must be readable");
            const std::string source{
                std::istreambuf_iterator<char>(input),
                std::istreambuf_iterator<char>()};
            const auto result = qumulus::ParseSource(entry.path().string(), source);
            if (result.HasErrors())
            {
                std::cerr << "Failed to parse " << entry.path().filename().string() << '\n';
                for (const auto& diagnostic : result.diagnostics)
                {
                    std::cerr << diagnostic.code << " at "
                              << diagnostic.span.start.line << ':'
                              << diagnostic.span.start.column << ": "
                              << diagnostic.message << '\n';
                }
                std::exit(EXIT_FAILURE);
            }
        }
    }
}

} // namespace

int main()
{
    TestGeneratedParserAndAst();
    TestDiagnosticsAndUtf8Offsets();
    TestInconsistentDedent();
    TestParserDiagnostics();
    TestRepositoryExamples();
    return EXIT_SUCCESS;
}
