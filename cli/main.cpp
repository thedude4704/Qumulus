#include <CompilerAdapter.hpp>
#include <NativeBackend.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace
{

void PrintDiagnostics(const std::vector<qumulus::Diagnostic>& diagnostics)
{
    for (const auto& diagnostic : diagnostics)
    {
        std::cerr << diagnostic.code << " at "
                  << diagnostic.span.start.line << ':'
                  << diagnostic.span.start.column << ": "
                  << diagnostic.message << '\n';
    }
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        std::cerr << "Usage: Qumulus.CLI <run|compile> <source.qm> [--out directory]\n";
        return 2;
    }

    const std::string command = argv[1];
    if (command != "run" && command != "compile")
    {
        std::cerr << "Expected 'run' or 'compile'.\n";
        return 2;
    }

    const std::filesystem::path sourcePath =
        std::filesystem::absolute(argv[2]);
    std::filesystem::path outputDirectory =
        std::filesystem::current_path() / "qumulus-output";
    for (int index = 3; index < argc; ++index)
    {
        if (std::string_view(argv[index]) == "--out" && index + 1 < argc)
        {
            outputDirectory = std::filesystem::absolute(argv[++index]);
        }
        else
        {
            std::cerr << "Unknown or incomplete option: " << argv[index] << '\n';
            return 2;
        }
    }

    std::ifstream input(sourcePath, std::ios::binary);
    if (!input)
    {
        std::cerr << "Could not open source file: " << sourcePath.string() << '\n';
        return 2;
    }

    qumulus::compiler::CompilationRequest request;
    request.sourceFiles.push_back({
        sourcePath.string(),
        std::string(
            std::istreambuf_iterator<char>(input),
            std::istreambuf_iterator<char>())});
    request.options.outputName = sourcePath.stem().string();
    request.options.outputDirectory = outputDirectory.string();
    request.options.targetOperatingSystem = "Windows";
    request.options.targetArchitecture = "x64";
    request.options.targetTriple = "x86_64-w64-windows-gnu";
    request.options.emitBytecode = command == "run";

    auto backend = qumulus::compiler::CreateNativeBackend();
    const auto result = qumulus::compiler::Compile(request, *backend);
    PrintDiagnostics(result.diagnostics);
    if (!result.succeeded)
    {
        return 1;
    }

    if (command == "run")
    {
        std::cout << result.output;
    }
    else
    {
        std::cout << "Qumulus native output: " << result.outputPath << '\n';
    }
    return 0;
}
