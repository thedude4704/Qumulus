#include "CompilerAdapter.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

namespace qumulus::compiler
{
namespace
{

void AddDiagnostic(
    std::vector<Diagnostic>& diagnostics,
    std::string code,
    std::string message,
    const SourceSpan& span = {})
{
    diagnostics.push_back(
        {std::move(code), DiagnosticSeverity::Error, std::move(message), span});
}

bool HasErrors(const std::vector<Diagnostic>& diagnostics)
{
    return std::any_of(
        diagnostics.begin(),
        diagnostics.end(),
        [](const Diagnostic& diagnostic)
        {
            return diagnostic.severity == DiagnosticSeverity::Error;
        });
}

} // namespace

CompilationResult Compile(
    const CompilationRequest& request,
    CompilerBackend& backend)
{
    CompilationResult result;
    if (request.sourceFiles.empty())
    {
        AddDiagnostic(
            result.diagnostics,
            "QM5002",
            "A compilation request must contain at least one source file.");
        return result;
    }

    std::vector<SyntaxResult> syntaxTrees;
    syntaxTrees.reserve(request.sourceFiles.size());
    for (const auto& source : request.sourceFiles)
        syntaxTrees.push_back(ParseSource(source.path, source.text));

    auto bound = Bind(syntaxTrees, {request.languageVersion});
    bound.sourceFiles.reserve(request.sourceFiles.size());
    for (const auto& source : request.sourceFiles)
        bound.sourceFiles.push_back({source.path, source.text});
    result.diagnostics = std::move(bound.diagnostics);
    if (HasErrors(result.diagnostics))
        return result;

    auto backendResult = backend.Compile(bound, request.options);
    result.outputPath = std::move(backendResult.outputPath);
    result.output = std::move(backendResult.output);
    result.diagnostics.insert(
        result.diagnostics.end(),
        std::make_move_iterator(backendResult.diagnostics.begin()),
        std::make_move_iterator(backendResult.diagnostics.end()));

    if (!backendResult.succeeded && !HasErrors(result.diagnostics))
    {
        AddDiagnostic(
            result.diagnostics,
            "QM5003",
            "The compiler backend failed to produce the requested output.");
    }
    else if (backendResult.succeeded && result.outputPath.empty())
    {
        AddDiagnostic(
            result.diagnostics,
            "QM5004",
            "The compiler backend reported success without an output path.");
    }

    result.succeeded = backendResult.succeeded &&
                       !result.outputPath.empty() &&
                       !HasErrors(result.diagnostics);
    return result;
}

} // namespace qumulus::compiler
