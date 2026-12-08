#include <qumulus/Binder.hpp>
#include <qumulus/LanguageVersion.hpp>
#include <CompilerAdapter.hpp>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace
{

void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool HasDiagnostic(
    const std::vector<qumulus::Diagnostic>& diagnostics,
    std::string_view code)
{
    return std::any_of(
        diagnostics.begin(),
        diagnostics.end(),
        [code](const qumulus::Diagnostic& diagnostic)
        {
            return diagnostic.code == code;
        });
}

qumulus::BoundCompilation BindSource(
    std::string path,
    std::string source,
    std::string version = "1.0")
{
    std::vector<qumulus::SyntaxResult> syntaxTrees;
    syntaxTrees.push_back(qumulus::ParseSource(std::move(path), source));
    return qumulus::Bind(syntaxTrees, {std::move(version)});
}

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

void TestVersionAndFeatureRegistry()
{
    qumulus::LanguageVersion version;
    Require(
        qumulus::TryParseLanguageVersion("1.0", version) &&
            version == qumulus::CurrentLanguageVersion,
        "Qumulus 1.0 must be registered and parseable");
    Require(
        qumulus::IsLanguageFeatureAvailable(
            qumulus::LanguageFeature::RuntimeBindings, version),
        "Qumulus 1.0 runtime bindings must be registered");
    Require(
        !qumulus::TryParseLanguageVersion("1.x", version),
        "invalid language-version text must be rejected");

    const auto unsupported = BindSource(
        "version.qm",
        "unit Demo\naction Main():\n    pass\n",
        "2.0");
    Require(
        HasDiagnostic(unsupported.diagnostics, "QM3000"),
        "unsupported versions must produce a language-version diagnostic");
}

void TestDeclarationsAndInstanceContext()
{
    const auto bound = BindSource(
        "valid.qm",
        "unit Demo\n"
        "type Counter:\n"
        "    int value\n"
        "    pub action Increment():\n"
        "        self.value = 1\n"
        "action Main():\n"
        "    count := 1\n"
        "    PrintLine(count)\n");
    if (bound.HasErrors())
        PrintDiagnostics(bound.diagnostics);
    Require(!bound.HasErrors(), "valid declarations and instance access must bind");
    Require(
        bound.FindSymbol("Demo.Counter") != nullptr &&
            bound.FindSymbol("Demo.Counter.Increment") != nullptr &&
            bound.FindSymbol("Demo.Main") != nullptr,
        "the binder must expose qualified type and member symbols");
}

void TestScopeAndInheritanceDiagnostics()
{
    const auto bound = BindSource(
        "invalid.qm",
        "unit Demo\n"
        "type First inherits Second:\n"
        "    pass\n"
        "type Second inherits First:\n"
        "    pass\n"
        "type Broken:\n"
        "    Missing value\n"
        "    pub static action Run():\n"
        "        self.Value()\n"
        "        UnknownCall()\n");
    Require(HasDiagnostic(bound.diagnostics, "QM3002"),
        "unresolved types and names must be diagnosed");
    Require(HasDiagnostic(bound.diagnostics, "QM3003"),
        "inheritance cycles must be diagnosed");
    Require(HasDiagnostic(bound.diagnostics, "QM3011"),
        "self must be rejected in static members");
}

void TestRuntimeBindingContract()
{
    const auto bound = BindSource(
        "runtime.qm",
        "unit Demo\n"
        "type RuntimeType:\n"
        "    @Implemented(\"Qumulus.Standard.Core.Object.ToString()\")\n"
        "    pub runtime string ToString()\n"
        "    pub runtime action MissingBinding():\n"
        "        pass\n");
    Require(HasDiagnostic(bound.diagnostics, "QM3013"),
        "runtime declarations must require an implementation identifier");
    Require(HasDiagnostic(bound.diagnostics, "QM4019"),
        "runtime declarations must not have a source body");
    const auto* method = bound.FindSymbol("Demo.RuntimeType.ToString");
    Require(
        method && method->fullMethodName &&
            *method->fullMethodName ==
                "Qumulus.Standard.Core.Object.ToString()",
        "runtime binding identifiers must be available to the backend");
}

void TestVisibilityAndTypeDiagnostics()
{
    const auto bound = BindSource(
        "access.qm",
        "unit Demo\n"
        "pub type Secret:\n"
        "    priv int value\n"
        "pub type Other:\n"
        "    pub action Change(Secret item):\n"
        "        item.value = 2\n"
        "    pub action InvalidValue():\n"
        "        int count := \"not an integer\"\n"
        "    pub int InvalidReturn():\n"
        "        return \"not an integer\"\n"
        "    pub action InvalidConstant():\n"
        "        const count := 1\n"
        "        count = 2\n");
    Require(HasDiagnostic(bound.diagnostics, "QM3005"),
        "private members must not be accessible from another type");
    Require(HasDiagnostic(bound.diagnostics, "QM4001"),
        "incompatible initializers and return values must be diagnosed");
    Require(HasDiagnostic(bound.diagnostics, "QM4012"),
        "constant locals must not be reassigned");
}

void TestCallAndOperatorDiagnostics()
{
    const auto bound = BindSource(
        "calls.qm",
        "unit Demo\n"
        "action TakesOne(int value):\n"
        "    pass\n"
        "type Number:\n"
        "    pub Number operator +(Number left, Number right):\n"
        "        return left\n"
        "    pub action Run():\n"
        "        TakesOne()\n");
    Require(HasDiagnostic(bound.diagnostics, "QM3017"),
        "operator overloads must be declared static");
    Require(HasDiagnostic(bound.diagnostics, "QM3020"),
        "calls with no matching argument count must be diagnosed");
}

void TestStandardLibraryBindings()
{
    const std::filesystem::path standardLibrary =
        std::filesystem::path(QUMULUS_REPOSITORY_ROOT) /
        "standard" / "Qumulus.Standard";
    std::vector<qumulus::SyntaxResult> syntaxTrees;
    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(standardLibrary))
    {
        if (!entry.is_regular_file() || entry.path().extension() != ".qm")
            continue;
        std::ifstream input(entry.path(), std::ios::binary);
        Require(input.good(), "standard-library source must be readable");
        const std::string source{
            std::istreambuf_iterator<char>(input),
            std::istreambuf_iterator<char>()};
        syntaxTrees.push_back(
            qumulus::ParseSource(entry.path().string(), source));
    }

    const auto bound = qumulus::Bind(syntaxTrees);
    if (bound.HasErrors())
        PrintDiagnostics(bound.diagnostics);
    Require(
        !bound.HasErrors(),
        "the full public standard library must bind with implementation IDs");
}

class RecordingBackend final : public qumulus::compiler::CompilerBackend
{
public:
    bool called = false;
    std::string receivedVersion;
    std::size_t receivedSourceCount = 0;
    std::string receivedSourcePath;
    std::string receivedSourceText;
    qumulus::compiler::BackendResult response{
        true, "program.bin", "program output", {}};

    qumulus::compiler::BackendResult Compile(
        const qumulus::BoundCompilation& compilation,
        const qumulus::compiler::CompileOptions&) override
    {
        called = true;
        receivedVersion = compilation.languageVersion;
        receivedSourceCount = compilation.sourceFiles.size();
        if (!compilation.sourceFiles.empty())
        {
            receivedSourcePath = compilation.sourceFiles.front().path;
            receivedSourceText = compilation.sourceFiles.front().text;
        }
        return response;
    }
};

void TestAdapterStopsOnDiagnostics()
{
    RecordingBackend backend;
    qumulus::compiler::CompilationRequest invalid;
    invalid.sourceFiles.push_back(
        {"invalid.qm", "unit Demo\naction Main():\n    MissingCall()\n"});
    const auto failed = qumulus::compiler::Compile(invalid, backend);
    Require(!failed.succeeded && !backend.called,
        "the backend must not run when binding reports errors");

    qumulus::compiler::CompilationRequest valid;
    valid.sourceFiles.push_back(
        {"valid.qm", "unit Demo\naction Main():\n    pass\n"});
    const auto compiled = qumulus::compiler::Compile(valid, backend);
    Require(
        compiled.succeeded && backend.called &&
            backend.receivedVersion == "1.0" &&
            backend.receivedSourceCount == 1 &&
            backend.receivedSourcePath == "valid.qm" &&
            backend.receivedSourceText ==
                "unit Demo\naction Main():\n    pass\n" &&
            compiled.outputPath == "program.bin" &&
            compiled.output == "program output",
        "the adapter must pass a bound Qumulus 1.0 model to its backend");

    backend.response = {false, {}, {}, {}};
    const auto backendFailed = qumulus::compiler::Compile(valid, backend);
    Require(
        !backendFailed.succeeded &&
            HasDiagnostic(backendFailed.diagnostics, "QM5003"),
        "backend failures without diagnostics must produce a clear diagnostic");

    backend.response = {true, {}, {}, {}};
    const auto missingOutput = qumulus::compiler::Compile(valid, backend);
    Require(
        !missingOutput.succeeded &&
            HasDiagnostic(missingOutput.diagnostics, "QM5004"),
        "backend success without an output path must be rejected");
}

} // namespace

int main()
{
    TestVersionAndFeatureRegistry();
    TestDeclarationsAndInstanceContext();
    TestScopeAndInheritanceDiagnostics();
    TestRuntimeBindingContract();
    TestVisibilityAndTypeDiagnostics();
    TestCallAndOperatorDiagnostics();
    TestStandardLibraryBindings();
    TestAdapterStopsOnDiagnostics();
    return EXIT_SUCCESS;
}
