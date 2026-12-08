#pragma once

#include <qumulus/Frontend.hpp>
#include <qumulus/LanguageVersion.hpp>

#include <optional>
#include <string>
#include <vector>

namespace qumulus
{

enum class BoundSymbolKind
{
    Type,
    ValueType,
    Enumeration,
    Contract,
    Exception,
    Attribute,
    EnumMember,
    Field,
    Property,
    Constructor,
    Destructor,
    Method,
    Operator,
    Conversion,
    GlobalFunction,
    Parameter
};

enum class Accessibility
{
    Private,
    Internal,
    Public
};

struct BoundAttribute
{
    std::string name;
    std::vector<std::string> arguments;
    SourceSpan span;
};

struct BoundParameter
{
    std::string name;
    std::string typeName;
    SourceSpan span;
};

struct BoundSymbol
{
    BoundSymbolKind kind = BoundSymbolKind::Type;
    Accessibility accessibility = Accessibility::Internal;
    std::string name;
    std::string qualifiedName;
    std::string unitName;
    std::string sourceFile;
    std::string containingType;
    std::string typeName;
    std::string returnTypeName;
    std::string baseTypeName;
    std::vector<std::string> implementedTypes;
    std::vector<std::string> genericParameters;
    std::vector<BoundParameter> parameters;
    std::vector<BoundAttribute> attributes;
    std::optional<std::string> fullMethodName;
    bool isStatic = false;
    bool isAbstract = false;
    bool isVirtual = false;
    bool isOverride = false;
    bool isRuntime = false;
    bool isExtern = false;
    bool isConst = false;
    bool isUnsafe = false;
    bool hasBody = false;
    SourceSpan span;
};

struct BoundImport
{
    std::string unitName;
    std::string alias;
    SourceSpan span;
};

struct BoundUnit
{
    std::string name;
    std::string sourceFile;
    std::vector<BoundImport> imports;
    SourceSpan span;
};

struct BoundSourceFile
{
    std::string path;
    std::string text;
};

struct BinderOptions
{
    std::string languageVersion = "1.0";
};

struct BoundCompilation
{
    std::string languageVersion;
    std::vector<BoundUnit> units;
    std::vector<BoundSymbol> symbols;
    std::vector<BoundSourceFile> sourceFiles;
    std::vector<SyntaxResult> syntaxTrees;
    std::vector<Diagnostic> diagnostics;

    [[nodiscard]] bool HasErrors() const noexcept;
    [[nodiscard]] const BoundSymbol* FindSymbol(
        std::string_view qualifiedName) const noexcept;
};

[[nodiscard]] BoundCompilation Bind(
    const std::vector<SyntaxResult>& syntaxTrees,
    const BinderOptions& options = {});

} // namespace qumulus
