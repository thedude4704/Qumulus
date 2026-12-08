#pragma once

#include <qumulus/Binder.hpp>

#include <string>
#include <vector>

namespace qumulus::compiler
{

struct SourceFile
{
    std::string path;
    std::string text;
};

enum class OutputKind
{
    Executable,
    SharedLibrary,
    StaticLibrary
};

enum class BuildMode
{
    Static,
    Dynamic
};

enum class Configuration
{
    Debug,
    Release
};

struct CompileOptions
{
    std::string entryPoint = "Main";
    std::string outputName = "QumulusProgram";
    std::string targetOperatingSystem;
    std::string targetArchitecture;
    std::string targetTriple;
    std::string outputDirectory;
    OutputKind outputKind = OutputKind::Executable;
    BuildMode buildMode = BuildMode::Static;
    Configuration configuration = Configuration::Release;
    bool emitBytecode = false;
};

struct CompilationRequest
{
    std::string languageVersion = "1.0";
    std::vector<SourceFile> sourceFiles;
    CompileOptions options;
};

struct BackendResult
{
    bool succeeded = false;
    std::string outputPath;
    std::string output;
    std::vector<Diagnostic> diagnostics;
};

class CompilerBackend
{
public:
    virtual ~CompilerBackend() = default;

    [[nodiscard]] virtual BackendResult Compile(
        const BoundCompilation& compilation,
        const CompileOptions& options) = 0;
};

struct CompilationResult
{
    bool succeeded = false;
    std::string outputPath;
    std::string output;
    std::vector<Diagnostic> diagnostics;
};

[[nodiscard]] CompilationResult Compile(
    const CompilationRequest& request,
    CompilerBackend& backend);

} // namespace qumulus::compiler
