#include <qumulus/LanguageVersion.hpp>

#include <charconv>
#include <iterator>

namespace qumulus
{
namespace
{

constexpr LanguageFeatureDescriptor Features[] = {
    {LanguageFeature::CompilationUnits, "compilation-units", {1, 0}},
    {LanguageFeature::Imports, "imports", {1, 0}},
    {LanguageFeature::ClassTypes, "class-types", {1, 0}},
    {LanguageFeature::ValueTypes, "value-types", {1, 0}},
    {LanguageFeature::Enumerations, "enumerations", {1, 0}},
    {LanguageFeature::Contracts, "contracts", {1, 0}},
    {LanguageFeature::Exceptions, "exceptions", {1, 0}},
    {LanguageFeature::Attributes, "attributes", {1, 0}},
    {LanguageFeature::GlobalFunctions, "global-functions", {1, 0}},
    {LanguageFeature::InstanceMembers, "instance-members", {1, 0}},
    {LanguageFeature::StaticMembers, "static-members", {1, 0}},
    {LanguageFeature::Generics, "generics", {1, 0}},
    {LanguageFeature::Arrays, "arrays", {1, 0}},
    {LanguageFeature::OperatorOverloads, "operator-overloads", {1, 0}},
    {LanguageFeature::RuntimeBindings, "runtime-bindings", {1, 0}},
    {LanguageFeature::ExternalBindings, "external-bindings", {1, 0}},
    {LanguageFeature::UnsafeOperations, "unsafe-operations", {1, 0}},
    {LanguageFeature::ControlFlow, "control-flow", {1, 0}},
};

} // namespace

std::string LanguageVersion::ToString() const
{
    return std::to_string(major) + "." + std::to_string(minor);
}

const std::vector<LanguageVersion>& GetSupportedLanguageVersions()
{
    static const std::vector<LanguageVersion> versions = {
        CurrentLanguageVersion};
    return versions;
}

const std::vector<LanguageFeatureDescriptor>& GetLanguageFeatures()
{
    static const std::vector<LanguageFeatureDescriptor> features(
        std::begin(Features),
        std::end(Features));
    return features;
}

bool IsSupportedLanguageVersion(LanguageVersion version) noexcept
{
    for (const auto& supported : GetSupportedLanguageVersions())
    {
        if (supported == version)
            return true;
    }
    return false;
}

bool IsLanguageFeatureAvailable(
    LanguageFeature feature,
    LanguageVersion version) noexcept
{
    if (!IsSupportedLanguageVersion(version))
        return false;
    for (const auto& descriptor : Features)
    {
        if (descriptor.feature == feature)
            return descriptor.introducedIn.major < version.major ||
                   (descriptor.introducedIn.major == version.major &&
                    descriptor.introducedIn.minor <= version.minor);
    }
    return false;
}

bool IsLanguageFeatureAvailable(
    std::string_view featureName,
    LanguageVersion version) noexcept
{
    for (const auto& descriptor : Features)
    {
        if (descriptor.name == featureName)
            return IsLanguageFeatureAvailable(descriptor.feature, version);
    }
    return false;
}

bool TryParseLanguageVersion(
    std::string_view text,
    LanguageVersion& version) noexcept
{
    const auto separator = text.find('.');
    if (separator == std::string_view::npos ||
        separator == 0 || separator + 1 == text.size() ||
        text.find('.', separator + 1) != std::string_view::npos)
        return false;

    unsigned major = 0;
    unsigned minor = 0;
    const auto majorResult =
        std::from_chars(text.data(), text.data() + separator, major);
    const auto minorResult = std::from_chars(
        text.data() + separator + 1,
        text.data() + text.size(),
        minor);
    if (majorResult.ec != std::errc{} ||
        majorResult.ptr != text.data() + separator ||
        minorResult.ec != std::errc{} ||
        minorResult.ptr != text.data() + text.size())
        return false;

    version = {major, minor};
    return true;
}

} // namespace qumulus
